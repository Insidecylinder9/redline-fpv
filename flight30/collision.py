"""Build launch metadata and collision geometry for either La Rotonde release."""
import argparse
import hashlib
import json
import math
from pathlib import Path
import struct
import tempfile

import numpy as np


def build(output):
    source = output / 'Exchange/grigny.glb'
    manifest = json.loads(source.with_suffix('.json').read_text(encoding='utf-8'))
    raw = source.read_bytes()
    if hashlib.sha256(raw).hexdigest() != manifest['sha256']:
        raise ValueError('Scene and manifest do not match. Re-run the exporter.')
    magic, version, size, length, kind = struct.unpack_from('<4sIII4s', raw)
    if (magic, version, size, kind) != (b'glTF', 2, len(raw), b'JSON'):
        raise ValueError('Invalid GLB header')
    doc = json.loads(raw[20:20+length])
    binary = 28 + length

    def read(i):
        a = doc['accessors'][i]
        view = doc['bufferViews'][a['bufferView']]
        if 'byteStride' in view:
            raise ValueError('Expected a packed geometry buffer')
        width = {'VEC3': 3, 'SCALAR': 1}[a['type']]
        dtype = {5126: '<f4', 5123: '<u2', 5125: '<u4'}[a['componentType']]
        offset = binary + view.get('byteOffset', 0) + a.get('byteOffset', 0)
        return np.frombuffer(raw, dtype, count=a['count'] * width, offset=offset).reshape(-1, width)

    dest = output / 'Content' / 'FlightData'
    dest.mkdir(parents=True, exist_ok=True)
    total = scanned = 0
    with tempfile.TemporaryDirectory(dir=dest) as scratch:
        tri = Path(scratch) / 'grigny.tri'
        with tri.open('wb') as stream:
            for mesh, section in zip(doc['meshes'], manifest['meshes'], strict=True):
                prim, = mesh['primitives']
                if mesh['name'] != section['name']:
                    raise ValueError('Section order differs from manifest')
                # V2's legacy landscape intersects the pit. Ignore that backdrop.
                if section['area']=='Horizon' or section['min'][0] < -760:
                    continue
                if doc['materials'][prim['material']]['alphaMode'] != 'OPAQUE':
                    continue
                xyz = read(prim['attributes']['POSITION'])
                faces = xyz[read(prim['indices']).ravel()].reshape(-1, 3, 3)
                if not np.isfinite(faces).all():
                    raise ValueError('Non-finite triangle coordinates')
                if section['area'] == 'Scan':
                    scanned += len(faces)
                total += len(faces)
                faces.astype('<f4', copy=False).tofile(stream)
        if scanned not in (824310, 817114):
            raise ValueError(f'Unexpected number of surveyed faces: {scanned}')
        # Existing deck heights in metres, accounting for the V2.1 floor repair.
        west, apron = (-.040, -.040) if scanned == 817114 else (-.042, -.044)
        pads = [
            {'name': name, 'point': [x, y, z], 'deck': deck, 'yaw': yaw}
            for name, x, y, z, deck, yaw in (
                ('Traverse', -8, 1.62, 0, -.168, -math.pi / 2),
                ('West bay', -29, 1.45, 0, west, -math.pi / 2),
                ('Apron', 0, 1.6, -23, apron, math.pi),
                ('Cab side', 14, 1.9, 0, .006, math.pi / 2),
                ('East bridge', 103, 1.68, 0, .0155, math.pi / 2),
                ('North shaft', 2, 1.55, -64, .0155, 0.),
                ('West gantry', -124, 1.58, 0, .0155, -math.pi / 2),
                ('Boiler house', 116*math.cos(7*math.pi/24), 1.57, 116*math.sin(7*math.pi/24), -.04, 5*math.pi/24),
            )
        ]
        data = dict(launches=pads, solids=[], triangles=total, scanned=scanned, source=manifest['sha256'])
        meta = tri.with_suffix('.json')
        meta.write_text(json.dumps(data, indent=2), encoding='utf-8')
        tri.replace(dest / tri.name)
        meta.replace(dest / meta.name)
    print(f'Wrote {total:,} triangles ({scanned:,} scanned) and {len(pads)} launches to {dest}')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('output', type=Path, help='output directory passed to export.mjs')
    build(parser.parse_args().output)
