# RedLine FPV · V5 Pilot

**[Download V5 for Windows x64 · 790 MB](https://github.com/Insidecylinder9/redline-fpv/releases/download/v5.0.0/RedLine-FPV-V5-Pilot-Windows-x64.zip)**  ·  [Controller setup](docs/PLAY.md)  ·  [Flight video · MP4, 14 seconds](https://github.com/Insidecylinder9/redline-fpv/releases/download/v5.0.0/RedLine-FPV-V5-Pilot.mp4)

**Start with V5 for flight testing.** Compare graphics, physics and quad sizes in one build and tell us how closely it matches your real quad. V1–V4 are milestones in the project's history. Earlier public downloads are kept for posterity so you can see how RedLine FPV evolved. V4 was a private development build.

[Jump to the recommended settings](#recommended-starting-settings)

Practice FPV in the abandoned roundhouse at Grigny, France. Pick one of eight launch points, dive through the workshops and fly back under the dome. Free flight is untimed, with no racing or scoring. God mode starts on so you can land, crash and keep practicing.

[![Download the V5 flight video. The quad crosses the turntable under the Grigny dome.](docs/images/turntable50.jpg)](https://github.com/Insidecylinder9/redline-fpv/releases/download/v5.0.0/RedLine-FPV-V5-Pilot.mp4)

## Start flying

1. **Download only the Windows ZIP** above. Right-click it and choose **Extract All**. Keep the **Engine** and **RedLineFPV** folders beside **RedLineFPV.exe**.
2. **Connect your controller.** With real aircraft powered off, use a USB data cable. On a RadioMaster Pocket or other EdgeTX radio, choose **USB Joystick**. Open **RedLineFPV.exe**.
3. **Calibrate a new radio.** Start with throttle low and the other sticks centered. Follow the ten prompts. Move only the requested stick and hold it while pressing **Enter**. Check the four bars. A recognized radio reuses its saved calibration. Press **C** in the menu to recalibrate.
4. **Fly.** Lower throttle, center the other sticks and press **Enter**. Raise throttle gently. **Esc** pauses, **Tab** in the menu changes launches, and **Esc → X → Enter** quits from flight.

**No radio?** Press **Esc** during setup for keyboard assist. Use **W/S** for lift, **A/D** for yaw and the arrow keys for pitch and roll.

The free Windows build is unsigned. It requires DirectX 12 and the Microsoft Visual C++ x64 runtime. No Steam or Epic login is needed. [Player terms](docs/PLAYER-TERMS.txt) · [SHA-256 checksums](https://github.com/Insidecylinder9/redline-fpv/releases/download/v5.0.0/SHA256SUMS.txt) · [Troubleshooting](docs/PLAY.md)

## Recommended starting settings

For your first radio test, I recommend this setup at **La Rotonde, Grigny**. Open the menu with **Esc** and match the values below. V5 starts with Planted stick feel and Balanced graphics on a fresh install. Select **Agile** and **Low Latency** for this test.

| Setting | Recommended value | Menu key |
| --- | --- | --- |
| Launch point | 01 / 08 · Traverse | Tab |
| Quad | 5″ Bando Thrasher · 750 g | Q |
| Input | USB Acro | J |
| Stick feel | Agile | P |
| Physics | **V5 Loaded** | K |
| God mode | On | G |
| Flight display | On | H |
| Daylight | Midday | Y |
| Graphics | Low Latency | L |
| Motion blur | Light | M |
| Camera tilt | 30° | ↑ / ↓ |
| Field of view | 110° | ← / → |

Only press a key if you need to change its setting. If physics shows Blended on the five-inch quad, press **K** once to reach **V5 Loaded**.

**Try the same line twice.** Fly from Traverse along the turntable toward an open bay. Restart with **R** and change one setting at a time. Compare graphics with **L**, then physics with **K** on the five-inch quad. Use **Q** to try the 3.5″ and 7.5″ quads with their available physics models. V5 Loaded is specific to the five-inch.

[Share flight feedback](https://github.com/Insidecylinder9/redline-fpv/issues/new/choose) with your real quad's weight, rates and camera angle. Where did the sim feel different during a throttle cut, bank reversal or dive recovery?

## What's new in V5

- **Gentler five-inch handling.** V5 Loaded and Planted are the defaults. Half-stick roll drops from 140°/s to 110°/s compared with Precision, while full stick remains 458°/s. Throttle is gentler near hover.
- **A more detailed La Rotonde.** Revised lighting, damp concrete, worn paint, workshop hardware and a rail valley surround the scanned turntable. [Download the offline video, stick display and nine V3/V5 comparisons](https://github.com/Insidecylinder9/redline-fpv/releases/download/v5.0.0/RedLine-FPV-V5-Pilot-Flight-Review.zip). Extract it and open **Review.html**.
- **Motor and wind audio.** Four simulated motor speeds drive the sound, with reflections under the dome. Press **U** in the menu for volume or mute.
- **Practice controls.** Mark a line with **B**, return with **F**, rewind with **T** or replay with **V**. The ceiling is 400 ft above the yard.

While paused, use **P** for stick feel, **K** for physics, **Q** for quad size and **L** for graphics. Try Low Latency if turns feel delayed. [All controls and routes](native/v5.0/README.md)

All 108 simulated route checks passed. Radio testing used saved calibration and simulated inputs. Live controller latency remains unverified. [Test report](native/v5.0/FlightReview/Flight%20checks.txt)

The turntable and cab adapt [David SEVE’s Grigny scan](https://sketchfab.com/3d-models/bae49f85e82445e0b839da9124b5438b) under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). The site includes reconstructed and fictional scenery. [V5 credits](native/v5.0/CREDITS.txt)

## Develop V5

[Browse the C++ code](native/v5.0/Source/RedLineFPV) or [download the complete Unreal Engine 5.9 project](https://github.com/Insidecylinder9/redline-fpv/releases/download/v5.0.0/RedLine-FPV-V5-Pilot-UE59-Source.zip) with the map and assets. Follow [BUILD.txt](native/v5.0/BUILD.txt) in the extracted project. GitHub's automatic source archives omit the large game assets.

## Version archive

These downloads document earlier stages of development. [Use V5 for current flight testing](#recommended-starting-settings).

| Download | What you can fly | Radio setup |
| --- | --- | --- |
| [3.0 · Windows](https://github.com/Insidecylinder9/redline-fpv/releases/tag/v3.0.0) | Original expanded industrial yard | Guided USB setup |
| [2.1 · Windows](https://github.com/Insidecylinder9/redline-fpv/releases/tag/v2.1.0) | La Rotonde with rebuilt track, weathered steel and the pause menu | Pocket preset or manual calibration |
| [2.0 · Windows](https://github.com/Insidecylinder9/redline-fpv/releases/tag/v2.0.0) | Original La Rotonde roundhouse | Manual calibration |
| [1.0 · Windows or offline web](https://github.com/Insidecylinder9/redline-fpv/releases/tag/v1.0.0) | Packard Plant, Motor Works, Sambre Stack, Mar Azul and Sierra Works | Manual setup in both editions |

For the [offline browser edition](https://github.com/Insidecylinder9/redline-fpv/releases/download/v1.0.0/RedLine-FPV-1.0.0-Offline-Web.zip), extract the ZIP, open `index.html` in desktop Edge or Chrome with WebGL 2, move a stick and select **Radio setup**. [Browser quick start](docs/PLAY.txt)

## Build and contribute

This project started with a question about how a five-inch quad should respond to real stick inputs. We used ChatGPT and Codex to develop the simulator, inspect geometry, compare repeatable flight paths and test the controls.

- [Flight dynamics](native/v5.0/Source/RedLineFPV/FlightCore.h) · [USB radio mapping](native/v5.0/Source/RedLineFPV/RotorRadio.cpp) · [Collision detection](native/v5.0/Source/RedLineFPV/ScanCollision.inl)
- [Level generation](flight30/README.md) · [Browser simulator](sim) · [V5 tests](native/v5.0/Tests)
- [Earlier build instructions](docs/BUILD.md) · [Development notes](docs/HISTORY.md) · [Recreate the V2.1 closing flight](docs/FILM.md)

For the earlier V3 project, pair the [v3.0.0 source](https://github.com/Insidecylinder9/redline-fpv/tree/v3.0.0) with its [Unreal content ZIP](https://github.com/Insidecylinder9/redline-fpv/releases/download/v3.0.0/RedLine-FPV-3.0.0-Unreal-Content.zip). Players only need the Windows ZIP.

[Report a bug or suggest a change](https://github.com/Insidecylinder9/redline-fpv/issues/new/choose). Include the version, launch point, transmitter, rates, graphics preset and what you expected the quad to do. Please remove private details and share only recordings you have permission to post.

Original RedLine FPV code is [MIT licensed](LICENSE). Unreal Engine, scans, textures and other dependencies keep their own terms. [Rights and third-party notices](RIGHTS.md)
