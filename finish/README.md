# Rebuild La Rotonde

The optional native map generators use the web project's geometry kit. The **finish** directory contains the 2.2 apron, lens-ready UVs, booth supports, roof dressing and skyline. The **reality** folder holds V2.0. **refine** holds the V2.1 repair pass, including the new bridge and grounded equipment. The web game builds independently of this scan.

## Obtain the scan

Use [David SEVE (hbvr), Photogrammetry – SNCF trains roundhouse, Grigny](https://sketchfab.com/3d-models/photogrammetry-sncf-trains-roundhouse-grigny-bae49f85e82445e0b839da9124b5438b), licensed under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). Download the [exact archived GLB](https://huggingface.co/datasets/allenai/objaverse/resolve/main/glbs/000-035/bae49f85e82445e0b839da9124b5438b.glb) and save it as `grigny.glb` one directory above the repository. The exporter checks this SHA-256 because the mask depends on triangle order.

```text
bda199513da8b222ca2dfd797050c770a1d24fd3aab53e66df6fe6e8e0dbbd37
```

Keep the author, source, licence and changes with any shared output. All versions level, align and scale the turntable to an estimated 24 m pit diameter and add reconstructed surroundings. V2.1 also removes detached geometry and blends the outer apron into the new floor. The scan and generated map files are separate from the code licence.

## Generate the files

Use Node.js 22 or newer, Python 3.10 or newer with NumPy, and a local Microsoft Edge installation. For Chrome, set the environment variable `BROWSER` to `chrome`. Run the commands below at the repository root. They replace the generated files for the indicated project. Keep your own edits elsewhere.

```sh
npm ci
python -m pip install numpy
node reality/export.mjs ../grigny.glb native/v2.0
python tools/grigny-collision.py native/v2.0
python refine/clean.py native/v2.0/Content/FlightData/grigny.tri ../scan.mask
node finish/export.mjs ../grigny.glb native/v2.2 ../scan.mask
python tools/grigny-collision.py native/v2.2
```

The 2.2 exporter retains the 817,114 supported survey triangles, shifts the UV origin independently on each atlas and beds the perimeter into fitted concrete. The generator adds plates and lining behind incomplete scan edges. This reconstruction does not recover missing photographs.

The 2.2 level produces 469 mesh sections and 1,564,986 solid collision triangles. The editor applies a detail material to the survey using the same CC0 floor texture set. If changing the order of generated materials, check the grain textures in `build_spots.py` and the steel instance numbers in `steel.py`. Continue with the [editor import](../docs/BUILD.md).
