# RedLine FPV

**[Download V3 for Windows x64](https://github.com/Insidecylinder9/redline-fpv/releases/download/v3.0.0/RedLine-FPV-3.0.0-Windows-x64.zip)** · [Install and set up a radio](docs/PLAY.md) · [All releases](https://github.com/Insidecylinder9/redline-fpv/releases)

RedLine FPV is a free, untimed drone practice simulator for abandoned industrial spaces. Fly with a USB radio or keyboard. Pick a line through the buildings, mark your approach and rewind a missed turn. There are no race gates or points.

![The transfer bridge and the open doorway into La Rotonde, captured in the Windows game](docs/images/bridge30.jpg)

## Your first flight

1. **Extract the entire Windows ZIP.** Read the [player terms](docs/PLAYER-TERMS.txt). Keep the `Engine` and `RedLineFPV` folders beside `RedLineFPV.exe`. You need Windows x64, DirectX 12 graphics and the [Microsoft Visual C++ x64 runtime](https://aka.ms/vc14/vc_redist.x64.exe). The game runs without an Epic account or the Unreal editor.
2. **Connect your radio** with a USB data cable and choose **USB Joystick** on the transmitter. Keep any real aircraft powered off. Run `RedLineFPV.exe`. For a new radio, hold each of the ten requested stick positions and press **Enter** to record it. Check the live bars. You can also choose keyboard assist.
3. **Press Tab** in the menu until you see **East bridge**. Lower the throttle, center the other sticks and press **Enter**. Fly beneath the bridge toward the roundhouse doorway. Tap **B** before a turn and **F** to try it again. Press **Esc** to pause or **Esc → X → Enter** to quit from flight.

The Windows game is unsigned. Check your ZIP against `SHA256SUMS.txt` on the [V3 release page](https://github.com/Insidecylinder9/redline-fpv/releases/tag/v3.0.0). [Verification and troubleshooting](docs/PLAY.md)

## Explore La Rotonde

![The dome, rail sidings and workshops in the expanded V3 yard](docs/images/yard30.jpg)

Eight launch points take you from the turntable to the factories outside. Climb above **North shaft**, dive through three floors and catch the descent before the south door. At **Boiler house**, thread the twin brick stacks. **West gantry** gives you a long approach back to the dome. The yard extends 101 m beyond the roundhouse wall, with a 400 ft ceiling above the yard.

Start with the 750 g five-inch Bando Thrasher and God mode on. In the pause menu, **Q** changes aircraft, **P** changes rates, **K** changes the drag model and **M** changes motion blur. [Practice routes and flight settings](docs/PRACTICE.md)

We ran **54 routes at two rate settings** with God mode off. All 108 simulated passes cleared the collision mesh. These runs used simulated stick inputs. We checked calibration separately using recorded RadioMaster Pocket values. [Results by route](docs/Flight-checks.csv)

The turntable, cab and apron use [David SEVE’s Grigny scan](https://sketchfab.com/3d-models/photogrammetry-sncf-trains-roundhouse-grigny-bae49f85e82445e0b839da9124b5438b), adapted and relit under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). The surrounding hall is a reconstruction. The exterior workshops, bridge, graffiti and practice lines are fictional. [Credits and changes](native/v3.0/CREDITS.txt)

## Other free versions

| Download | What you can fly | Radio setup |
| --- | --- | --- |
| [2.1 · Windows](https://github.com/Insidecylinder9/redline-fpv/releases/tag/v2.1.0) | La Rotonde with rebuilt track, weathered steel and the pause menu | Pocket preset or manual calibration |
| [2.0 · Windows](https://github.com/Insidecylinder9/redline-fpv/releases/tag/v2.0.0) | Original La Rotonde roundhouse | Manual calibration |
| [1.0 · Windows or offline web](https://github.com/Insidecylinder9/redline-fpv/releases/tag/v1.0.0) | Packard Plant, Motor Works, Sambre Stack, Mar Azul and Sierra Works | Manual setup in both editions |

For the [offline browser edition](https://github.com/Insidecylinder9/redline-fpv/releases/download/v1.0.0/RedLine-FPV-1.0.0-Offline-Web.zip), extract the ZIP, open `index.html` in desktop Edge or Chrome with WebGL 2, move a stick and select **Radio setup**. [Browser quick start](docs/PLAY.txt)

## Build and contribute

This project started with a question about how a five-inch quad should respond to real stick inputs. We used ChatGPT and Codex to develop the simulator, inspect geometry, compare repeatable flight paths and test the controls.

- [Flight dynamics](native/v3.0/Source/RedLineFPV/FlightCore.h) · [USB radio mapping](native/v3.0/Source/RedLineFPV/RotorRadio.cpp) · [Collision detection](native/v3.0/Source/RedLineFPV/ScanCollision.inl)
- [Level generation](flight30/README.md) · [Browser simulator](sim) · [Native tests](native/v3.0/Tests)
- [Build instructions](docs/BUILD.md) · [Development notes](docs/HISTORY.md) · [Recreate the V2.1 closing flight](docs/FILM.md)

To develop V3, pair the [v3.0.0 source](https://github.com/Insidecylinder9/redline-fpv/tree/v3.0.0) with its [Unreal content ZIP](https://github.com/Insidecylinder9/redline-fpv/releases/download/v3.0.0/RedLine-FPV-3.0.0-Unreal-Content.zip). Players only need the Windows ZIP.

[Report a bug or suggest a change](https://github.com/Insidecylinder9/redline-fpv/issues/new/choose). Include the version, launch point, transmitter, rates, graphics preset and what you expected the quad to do. Please remove private details and share only recordings you have permission to post.

Original RedLine FPV code is [MIT licensed](LICENSE). Unreal Engine, scans, textures and other dependencies keep their own terms. [Rights and third-party notices](RIGHTS.md)
