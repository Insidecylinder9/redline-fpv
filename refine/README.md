# Rebuild La Rotonde

The optional native map generators use the web project's geometry kit. The **reality** folder holds V2.0. **refine** holds the V2.1 repair pass, including the new bridge and grounded equipment. The web game builds independently of this scan.

## Obtain the scan

Use [David SEVE (hbvr), Photogrammetry – SNCF trains roundhouse, Grigny](https://sketchfab.com/3d-models/photogrammetry-sncf-trains-roundhouse-grigny-bae49f85e82445e0b839da9124b5438b), licensed under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). Download the [exact archived GLB](https://huggingface.co/datasets/allenai/objaverse/resolve/main/glbs/000-035/bae49f85e82445e0b839da9124b5438b.glb) and save it as `grigny.glb` one directory above the repository. The exporter checks this SHA-256 because the mask depends on triangle order.

```text
bda199513da8b222ca2dfd797050c770a1d24fd3aab53e66df6fe6e8e0dbbd37
```

Keep the author, source, licence and changes with any shared output. Both versions level, align and scale the turntable to an estimated 24 m pit diameter and add reconstructed surroundings. V2.1 also removes detached geometry and blends the outer apron into the new floor. The scan and generated map files are separate from the code licence.

## Generate the files

Use Node.js 22 or newer, Python 3.10 or newer with NumPy, and a local Microsoft Edge installation. For Chrome, set the environment variable `BROWSER` to `chrome`. Run the commands below at the repository root. They replace the generated files for the indicated project. Keep your own edits elsewhere.

```sh
npm ci
python -m pip install numpy
node reality/export.mjs ../grigny.glb native/v2.0
python tools/grigny-collision.py native/v2.0
python refine/clean.py native/v2.0/Content/FlightData/grigny.tri ../scan.mask
node refine/export.mjs ../grigny.glb native/v2.1 ../scan.mask
python tools/grigny-collision.py native/v2.1
```

If you already have the original V2.0 `grigny.tri`, skip the first export and collision commands and give its path to `clean.py` instead. The repair tests check for contact across texture seams and keep 817,114 of the original 824,310 scanned triangles.

| Output in each native project | Purpose |
| --- | --- |
| `Exchange/grigny.glb`, `Exchange/grigny.json`, `Exchange/sky.jpg` | Static geometry, checked manifest and sky for the editor import |
| `Content/FlightData/grigny.tri` | Opaque collision surfaces, nine little-endian float32 values per triangle, metres with Y up |
| `Content/FlightData/grigny.json` | Launch points, deck heights and source digest |

Expected collision counts are 1,338,647 for V2.0 and 1,503,802 for V2.1. Browser canvas encoding can change the GLB digest. Keep each generated GLB and its own JSON together. The native project's editor scripts handle the remaining import, lighting and materials. For V2.0 make sure to run the supplied scene polish step so the legacy landscape does not cover the pit.
