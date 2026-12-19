# RedLine FPV · V6

**[Download RedLine FPV V6 for Windows x64 · 1.20 GB](https://github.com/Insidecylinder9/redline-fpv/releases/download/v6.0.0/RedLine-FPV-V6-Windows-x64.zip)**

[Controller setup](docs/PLAY.md) · [Watch the three sites · 21 s MP4](https://github.com/Insidecylinder9/redline-fpv/releases/download/v6.0.0/RedLine-FPV-V6-Three-Sites.mp4) · [SHA-256 checksums](https://github.com/Insidecylinder9/redline-fpv/releases/download/v6.0.0/SHA256SUMS.txt) · [Release notes](https://github.com/Insidecylinder9/redline-fpv/releases/tag/v6.0.0)

**V6.0.0 is the recommended public pre-release for testing.** Fly three abandoned industrial sites from 27 launch pads. Practice for as long as you want, with no races, scoring or timer. The earlier releases remain available to show how the simulator evolved.

[![Fly through La Rotonde under the steel roof. Select the image for a scripted preview of all three sites.](docs/images/v6-grigny.jpg)](https://github.com/Insidecylinder9/redline-fpv/releases/download/v6.0.0/RedLine-FPV-V6-Three-Sites.mp4)

## First flight

1. **Extract the entire Windows ZIP.** Open the extracted folder and run **RedLineFPV.exe**. Keep both the Engine and RedLineFPV folders beside it.
2. **Connect your transmitter.** First disconnect the flight battery from any real quad. Use a USB data cable and choose **USB Joystick** on the radio. You can plug in before launching the game.
3. **Calibrate once.** A new radio opens the setup screen. Hold each position and click **Capture position**. Check that throttle reads zero at idle and the other sticks center.
4. **Fly from Traverse.** Wait for the pad to be ready. With throttle low, click **Fly**, then gently raise throttle. If you assigned a simulator arm switch, cycle it off and on at idle once the pad is ready.

Press **Esc** to pause. Choose **Level and pad** to move, **Reset to pad** to retry, or **Quit → Quit to desktop** to exit. Without a radio, choose **Fly with keyboard**. Use W/S for lift, A/D for yaw and the arrow keys for pitch and roll.

Windows x64, a DirectX 12 GPU with Shader Model 6, current drivers and the [Visual C++ x64 runtime](https://aka.ms/vs/17/release/vc_redist.x64.exe). Allow 3 GB for the ZIP and extracted game. No Steam, Epic or GitHub login is required to play. This build is unsigned, so Windows SmartScreen may show a warning. [Player terms](native/v6.0/PLAYER-TERMS.txt)

## Where to fly

| Site | Pads | Try this line |
|---|---:|---|
| **La Rotonde** · Grigny, France | 8 | Launch at Traverse, skim the turntable, slip between the columns and loop outside into the yard. |
| **Meridian Garage** · fictional Toledo site | 8 | Launch at Roof run, drop through the unfinished decks, then line up a smokestack dive. |
| **Corvid Point** · fictional industrial port | 11 | Take Pad C under the conveyor, then try the rail door and trestles. |

The preview follows scripted in-game cameras. Use the playable build to judge input response.

## Recommended starting settings

Start with **My quad**, the loaded five-inch setup at **835 g**. Use **USB Acro** to compare the response to your own quad. A fresh installation uses Low Latency graphics, Light motion blur, a 30° camera tilt and a 110° reference field of view. The first window opens at 60% of the desktop dimensions. USB calibration and some preferences can carry over on an upgrade.

- **Drone** opens the workshop. Compare the 3.5, 5 and 7.5 inch setups or change the camera payload.
- **Settings → Display** controls the window and blur toggle. **Graphics & sound** changes quality, daylight and blur strength.
- **Settings → Flight** offers camera adjustments and practice tools. God mode keeps practice going after impacts. Mark a location, rewind a line or review a replay.
- A boundary warning gives you six seconds to turn back. If you stay outside, recover at a nearby landing area and lower throttle before relaunching. The height limit is 400 ft.

![V6 drone workshop](docs/images/v6-drone.jpg)

## What to test

[Send a flight report](https://github.com/Insidecylinder9/redline-fpv/issues/new?template=flight-report.md). Include the site, pad, transmitter, GPU and settings. How does the quad respond in a fast turn? Where did a visible gap feel different from its collision boundary? Remove personal details from any screenshots or logs.

Tested on one Windows 11 PC with a GeForce RTX 3060. The last live test used a RadioMaster TX15 in USB Joystick mode. Earlier V6 tests used a RadioMaster Pocket. Reconnect tests used simulated inputs. Physical USB replugging and stick-to-screen delay remain unmeasured. Meridian may stutter briefly while loading and stays disarmed until ready.

## Develop V6

[Browse the game code](native/v6.0/Source/RedLineFPV) · [Unreal 5.9 project · 794 MB](https://github.com/Insidecylinder9/redline-fpv/releases/download/v6.0.0/RedLine-FPV-V6-UE59-Source.zip) · [Build instructions](native/v6.0/BUILD.txt) · [Flight model](native/v6.0/Source/RedLineFPV/FlightCore.h) · [USB input](native/v6.0/Source/RedLineFPV/RotorRadio.cpp)

Use the **UE59-Source** release ZIP for all three maps and saved assets. The automatic GitHub source archives omit the large Content folder. The Windows download is all you need to play.

RedLine FPV began as a test of how a five-inch quad should respond to stick inputs. We used ChatGPT, Codex and Claude to help build and review the simulator. The original code is [MIT licensed](LICENSE). Unreal Engine and third-party content keep their own terms. [Credits](native/v6.0/CREDITS.txt) · [Rights and notices](RIGHTS.md)

The La Rotonde turntable, cab and apron adapt [David SEVE’s Grigny scan](https://sketchfab.com/3d-models/photogrammetry-sncf-trains-roundhouse-grigny-bae49f85e82445e0b839da9124b5438b) under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). We rescaled, cleaned, recolored and relit the scan and built the surrounding practice yard. The game simulates flight. Get permission for real locations and follow local flight rules.

## Version archive

| Download | What you can fly | Radio setup |
| --- | --- | --- |
| [5.0.1 · Windows](https://github.com/Insidecylinder9/redline-fpv/releases/tag/v5.0.1) | Single-site La Rotonde pilot | V5 keyboard-driven menus and USB Acro |
| [3.0 · Windows](https://github.com/Insidecylinder9/redline-fpv/releases/tag/v3.0.0) | Original expanded industrial yard | Guided USB setup |
| [2.1 · Windows](https://github.com/Insidecylinder9/redline-fpv/releases/tag/v2.1.0) | La Rotonde with rebuilt track, weathered steel and the pause menu | Pocket preset or manual calibration |
| [2.0 · Windows](https://github.com/Insidecylinder9/redline-fpv/releases/tag/v2.0.0) | Original La Rotonde roundhouse | Manual calibration |
| [1.0 · Windows or offline web](https://github.com/Insidecylinder9/redline-fpv/releases/tag/v1.0.0) | Packard Plant, Motor Works, Sambre Stack, Mar Azul and Sierra Works | Manual setup in both editions |

For the [offline browser edition](https://github.com/Insidecylinder9/redline-fpv/releases/download/v1.0.0/RedLine-FPV-1.0.0-Offline-Web.zip), extract the ZIP, open `index.html` in desktop Edge or Chrome with WebGL 2, move a stick and select **Radio setup**. [Browser quick start](docs/PLAY.txt)

[Build history](docs/HISTORY.md) · [V5 controls](docs/PLAY-V5.md) · [Browser simulator](sim) · [Earlier build instructions](docs/BUILD.md)
