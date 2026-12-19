# Set up RedLine FPV V6

**[Download RedLine FPV V6 for Windows x64 · 1.20 GB](https://github.com/Insidecylinder9/redline-fpv/releases/download/v6.0.0/RedLine-FPV-V6-Windows-x64.zip)** · [SHA-256 checksums](https://github.com/Insidecylinder9/redline-fpv/releases/download/v6.0.0/SHA256SUMS.txt)

Windows x64, a DirectX 12 GPU with Shader Model 6, current drivers and the [Visual C++ x64 runtime](https://aka.ms/vs/17/release/vc_redist.x64.exe). Allow 3 GB for the ZIP and extracted game. No Steam, Epic or GitHub login is required to play. This build is unsigned, so Windows SmartScreen may show a warning. Read [player terms](../native/v6.0/PLAYER-TERMS.txt) before use. Choose **Extract All** into a short path such as C:\Games. The window title may say **Practice pilot 03**, the tested build included in this V6 release.

1. **Extract the entire Windows ZIP.** Open the extracted folder and run **RedLineFPV.exe**. Keep both the Engine and RedLineFPV folders beside it.
2. **Connect your transmitter.** First disconnect the flight battery from any real quad. Use a USB data cable and choose **USB Joystick** on the radio. You can plug in before launching the game.
3. **Calibrate once.** A new radio opens the setup screen. Hold each position and click **Capture position**. Check that throttle reads zero at idle and the other sticks center.
4. **Fly from Traverse.** Wait for the pad to be ready. With throttle low, click **Fly**, then gently raise throttle. If you assigned a simulator arm switch, cycle it off and on at idle once the pad is ready.

![First launch at Traverse with the controller disconnected](images/v6-first-flight.jpg)

## USB Acro calibration

Choose **Connect radio** on the pad. A recognized radio reuses its saved profile. Use **Controller** on Home or **Settings → Radio** from Pause to inspect it. Click **Calibrate** to start over. With multiple controllers attached, choose **Next controller** to select yours.

![Controller screen showing input device, calibration and switch options](images/v6-radio.jpg)

Move only the requested control. Hold it steady while selecting **Capture position** or pressing **Enter**.

| Prompts | Positions |
|---|---|
| 1–3 | Throttle low with other sticks centered, full throttle, then minimum |
| 4–5 | Roll right, then left |
| 6–7 | Pitch forward, then back |
| 8–9 | Yaw right, then left |
| 10 | Throttle low, other sticks centered |

Check all four bars and their directions. If throttle reads above zero with the stick down, repeat calibration before flying. A mapped arm switch is optional. When using one, start with the switch off. After a disconnect, lower throttle and verify the selected device and bars before resuming.

## Practice

Start with **My quad**, the loaded five-inch setup at **835 g**. Use **USB Acro** to compare the response to your own quad. A fresh installation uses Low Latency graphics, Light motion blur, a 30° camera tilt and a 110° reference field of view. The first window opens at 60% of the desktop dimensions. USB calibration and some preferences can carry over on an upgrade.

Press **Esc** to pause. Choose **Level and pad** to move, **Reset to pad** to retry, or **Quit → Quit to desktop** to exit. Without a radio, choose **Fly with keyboard**. Use W/S for lift, A/D for yaw and the arrow keys for pitch and roll.

Use **B** to mark, **F** to return, **T** to rewind and **V** to replay. The optional local flight log is off by default. **F8** starts or saves a log. Avoid sharing your personal settings or raw logs.

## Troubleshooting

- **Missing radio.** Check that Windows sees moving axes in `joy.cpl`. Check the radio’s data port, cable and USB Joystick mode.
- **Unclear turns.** Leave Low Latency on. Under **Settings → Display**, compare the same turn with motion blur off.
- **Missing runtime.** Install the Microsoft runtime linked above. Keep the full extracted folder together.
- **Loading at Meridian.** Wait for the pad to become ready, then launch. Input during the load check does not queue a takeoff.

Tested on one Windows 11 PC with a GeForce RTX 3060. The last live test used a RadioMaster TX15 in USB Joystick mode. Earlier V6 tests used a RadioMaster Pocket. Reconnect tests used simulated inputs. Physical USB replugging and stick-to-screen delay remain unmeasured. Meridian may stutter briefly while loading and stays disarmed until ready.

[Send a flight report](https://github.com/Insidecylinder9/redline-fpv/issues/new?template=flight-report.md). Include the site, pad, transmitter, GPU and settings. How does the quad respond in a fast turn? Where did a visible gap feel different from its collision boundary? Remove personal details from any screenshots or logs.

[Older V5 setup](PLAY-V5.md) · [Browser guide](PLAY.txt)
