![RedLine FPV — free bando practice](docs/images/redline.jpg)

# RedLine FPV

Practice FPV drone flying inside abandoned industrial spaces. Pick a launch point, thread a gap, rewind a missed turn and try it again. No race gates, scores or time limits.

**[Download 2.1 for Windows x64](https://github.com/Insidecylinder9/redline-fpv/releases/download/v2.1.0/RedLine-FPV-2.1.0-Windows-x64.zip)** · [Offline browser edition](https://github.com/Insidecylinder9/redline-fpv/releases/download/v1.0.0/RedLine-FPV-1.0.0-Offline-Web.zip) · [USB setup](docs/PLAY.md) · [All releases](https://github.com/Insidecylinder9/redline-fpv/releases)

## Fly in three steps

1. **Extract the entire ZIP** into a new folder. Read the [Windows player terms](docs/PLAYER-TERMS.txt). Keep the Engine and RedLineFPV folders beside **RedLineFPV.exe**. Windows needs a DirectX 12 GPU and the [Microsoft Visual C++ x64 runtime](https://aka.ms/vc14/vc_redist.x64.exe). You can play without the Unreal editor or an Epic account.
2. **Connect your transmitter** with a data cable. Choose USB Joystick on the radio and run **RedLineFPV.exe**. Check the live controls. Press **C** to calibrate or **J** to switch inputs. No radio handy? Start with keyboard assist.
3. **Lower the throttle and press Enter.** The five-inch Bando Thrasher starts in God mode. In 2.1, Esc pauses or resumes. To leave, press **Esc → X → Enter**.

The Windows downloads are community builds without a publisher signature on the game executable. Use the SHA256SUMS file on the release page to verify the ZIP. [First flight, controls and troubleshooting](docs/PLAY.md)

## Choose your version

| Free download | What you can fly | Radio setup |
| --- | --- | --- |
| [2.1 · Windows](https://github.com/Insidecylinder9/redline-fpv/releases/tag/v2.1.0) | La Rotonde with rebuilt track, weathered steel, revised lighting and a new pause menu | Live meters, tested RadioMaster Pocket preset and manual calibration |
| [2.0 · Windows](https://github.com/Insidecylinder9/redline-fpv/releases/tag/v2.0.0) | Original La Rotonde roundhouse | Manual calibration |
| [1.0 · Windows or offline web](https://github.com/Insidecylinder9/redline-fpv/releases/tag/v1.0.0) | Packard Plant, Motor Works, Sambre Stack, Mar Azul and Sierra Works | Manual setup in both editions |

For the web edition, extract the ZIP, open **index.html** in desktop Edge or Chrome with WebGL 2, move a stick and select **Radio setup**. The browser version has separate controls and its own [quick start](docs/PLAY.txt).

## Inside La Rotonde

![Same simulated flight in the original and refined La Rotonde levels](docs/images/compare.jpg)

The turntable, cab and pit are adapted from [David SEVE’s Grigny scan](https://sketchfab.com/3d-models/photogrammetry-sncf-trains-roundhouse-grigny-bae49f85e82445e0b839da9124b5438b) under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). The workshop around them is a reconstruction. The 24 m pit diameter is an estimate. [Credits and changes](native/v2.1/CREDITS.txt)

The project started with a question about how a five-inch quad should respond to real stick inputs. We used ChatGPT and Codex to develop the simulator, inspect geometry, compare repeatable flight paths and test the controls. The flight model runs at 480 Hz. The latest comparison replays one simulated camera trace across both versions. It does not establish a real-world accuracy benchmark.

## Read the code

- [Flight dynamics](native/v2.1/Source/RedLineFPV/FlightCore.h) · [USB radio mapping](native/v2.1/Source/RedLineFPV/RotorRadio.cpp) · [Collision detection](native/v2.1/Source/RedLineFPV/ScanCollision.inl)
- [Level generation](refine/README.md) · [Browser simulator](sim) · [Tests](tests)
- [Build Windows and browser editions](docs/BUILD.md) · [Development notes](docs/HISTORY.md) · [Recreate the closing flight](docs/FILM.md) · [Recreate the closing flight](docs/FILM.md)

To play, download a **Windows-x64** or **Offline-Web** ZIP from Releases. GitHub’s **Source code** download contains the project code. Native developers also need the matching **Unreal-Content** ZIP.

## Help improve the next build

[Report a bug or suggest a change](https://github.com/Insidecylinder9/redline-fpv/issues/new/choose). Include the version, level, launch point, transmitter, rates, graphics preset and what you expected the quad to do. A short reproduction is especially useful. Please remove private details and only share recordings you have permission to post.

Original RedLine FPV code is [MIT licensed](LICENSE). Unreal Engine, scans, textures and other dependencies keep their own terms. [Rights and third-party notices](RIGHTS.md)
