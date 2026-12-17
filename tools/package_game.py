"""Package only the playable offline game, help and attribution."""
from pathlib import Path
from hashlib import sha256
from zipfile import ZipFile, ZipInfo, ZIP_DEFLATED
import json
import os

root = Path(__file__).resolve().parents[1]
stage = Path(os.environ.get('REDLINE_STAGE') or root).resolve()
version = json.loads((root / 'package.json').read_text(encoding='utf-8-sig'))['version']
out = stage / 'release'
out.mkdir(exist_ok=True)
name = out / f'RedLine-FPV-v{version}-Packard.zip'
files = {'index.html': stage / 'RedLine.html', 'PLAY.txt': root / 'docs/PLAY.txt',
         'THIRD-PARTY.txt': stage / 'docs/THIRD-PARTY.txt'}
player = files['index.html']
compiled = player.read_text(encoding='utf-8')
assert 'RedLine FPV' in compiled, 'Expected a RedLine FPV build'
assert 'Bando Practice 1.0' in compiled and 'data:image/webp;base64,' in compiled
assert 'data-mode=' not in compiled and 'id="timer"' not in compiled and '<script src' not in compiled
for spot in ('works', 'detroit', 'tower', 'hotel', 'packard'):
    assert f'data-spot="{spot}"' in compiled
assert 'USGS' in compiled and '3DEP' in compiled and 'Packard Plant' in compiled
notices = files['THIRD-PARTY.txt'].read_text(encoding='utf-8')
assert 'U.S. Geological Survey' in notices and 'lidar-point-cloud-usgs-national-map-3dep' in notices
for item in ('five','micro','heavy'):
    assert f'data-frame="{item}"' in compiled
inputs = [*root.glob('sim/*'), root/'tools/build.mjs', root/'tools/export-paths.mjs', root/'package.json']
assert player.stat().st_mtime >= max(p.stat().st_mtime for p in inputs), 'Rebuild with npm run build'
with ZipFile(name, 'w') as z:
    for path, local in files.items():
        entry = ZipInfo(path, (2026,12,15,0,0,0))
        entry.external_attr = 0o100644 << 16
        z.writestr(entry,local.read_bytes(),compress_type=ZIP_DEFLATED,compresslevel=9)
with ZipFile(name) as z:
    assert z.testzip() is None and z.namelist() == list(files)
    for path, local in files.items():
        assert z.read(path) == local.read_bytes()
digest = sha256(name.read_bytes()).hexdigest()
name.with_suffix('.zip.sha256').write_text(digest+'  '+name.name+'\n',encoding='ascii')
print(name.name, name.stat().st_size, digest)
