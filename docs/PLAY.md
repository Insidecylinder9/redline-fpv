# Fly RedLine FPV

**[Download V3 for Windows x64](https://github.com/Insidecylinder9/redline-fpv/releases/download/v3.0.0/RedLine-FPV-3.0.0-Windows-x64.zip)** · [Earlier builds](https://github.com/Insidecylinder9/redline-fpv/releases) · [Browser instructions](PLAY.txt)

## Installation

1. Choose the Windows-x64 ZIP and save it locally. Allow about 2 GB for the download and extracted game. Use a separate folder for every version.
2. Right-click the ZIP and choose **Extract All**. Read the included [player terms](PLAYER-TERMS.txt). Open the extracted folder and run **RedLineFPV.exe**. Keep its folders together.
3. If Windows reports a missing VC runtime, install the [Microsoft Visual C++ x64 Redistributable](https://aka.ms/vc14/vc_redist.x64.exe) from Microsoft. The Windows edition targets x64 PCs with DirectX 12 graphics. No Steam, Epic or Unreal installation is required.

To check a download, open PowerShell in the folder containing the ZIP. Compare the result against **SHA256SUMS.txt** from the [V3 release](https://github.com/Insidecylinder9/redline-fpv/releases/tag/v3.0.0).

```powershell
Get-FileHash -Algorithm SHA256 .\RedLine-FPV-3.0.0-Windows-x64.zip
```

The game executable is unsigned. If a checksum differs, discard the file. Do not turn off security protections.

## Set up the transmitter

Keep any real aircraft powered off. Connect a radio with a USB data cable and choose **USB Joystick** on EdgeTX. Launch the game. For a new radio you must complete ten prompts before flying with it. **Esc** during setup selects keyboard control instead.

1. Begin with throttle low and all other sticks centered. Hold the position and press **Enter**.
2. Record full throttle, then minimum throttle. Press **Enter** at each position.
3. Keep throttle low. Record roll right, roll left, pitch forward, pitch back, yaw right and yaw left. Move just the requested axis and press **Enter** at each stop.
4. Return to low throttle and centered sticks. Press **Enter** to finish. Check the four mapped bars for direction and full travel before starting.

Confirmed profiles are saved locally when Windows can identify one matching radio with a usable serial number. If identification is ambiguous, repeat setup on reconnecting. When moving from 2.1 to V3, expect to calibrate again. After changing your radio model, channel order, trims or endpoints, use **C** in the menu to recalibrate.

## Your first flight in V3

Use **Tab** at the menu to select **East bridge**. Start with the five-inch Bando Thrasher and Precision rates. Lower the throttle and press **Enter**. Raise the throttle gently and fly under the bridge. Aim for the large doorway ahead.

With a radio you fly in acro. Centering the sticks stops rotation and holds your current attitude. Use a small opposite input to level out. On keyboard, assist starts enabled. Use **W/S** to climb or descend, **A/D** to yaw and the arrows to pitch and roll.

Practice is untimed. You can land and lift off again. God mode starts on so you can keep flying after contact. **Esc** opens the menu. To quit from there, press **X** and then **Enter**.

## Windows controls

| Action | Key |
| --- | --- |
| Start or resume | Enter |
| Pause or resume | Space, or Esc in 2.1 and V3 |
| Exit 2.1 or V3 | From the pause menu, X then Enter. Esc cancels. |
| Exit 1.0 or 2.0 | Alt+F4 |
| Keyboard pitch and roll | Arrow keys |
| Keyboard lift and yaw | W/S and A/D |
| Switch input or calibrate | J or C while paused |
| Recover or change God mode | G |
| Restart at launch point | R |
| Save a point and return to it | B then F |
| Rewind about three seconds | T |
| Replay and change playback speed | V, then Tab during replay |
| Show or hide flight display | H |
| Change the launch point | Tab while paused |
| Switch quad or rates | Q or P while paused. Both reset the flight. |
| Change V3 flight physics | K while paused |
| Adjust tilt and field of view | Up/down and left/right while paused |
| Change motion blur in V3 | M while paused |
| Graphics and daylight | L and Y while paused |
| Keyboard assist | A while paused, keyboard selected |
| Select location in Windows 1.0 | 1 through 5 while paused |

V3 warns you as you approach the yard edge, 158 m from the center. Return before three seconds pass or you reach 5 m beyond the boundary. The 400 ft ceiling stops your climb while leaving you free to fly sideways or descend. [Routes and practice limits](PRACTICE.md)

## Using a Pocket in the older 2.1 build

![Version 2.1 controls and live Pocket mapping](images/pocket.jpg)

In 2.1 a matching RadioMaster Pocket uses a measured preset. Channel order can vary by radio model and mixer settings. Confirm throttle rises to full, and check right roll, forward pitch and right yaw individually. Return all controls to rest. On the tested Pocket, Windows reported throttle on Z, roll on X, pitch on Y and yaw on inverted V.

Press **C** to set up a different layout. Follow each prompt and press **Enter** while holding each requested position. Move one axis at a time. Start and finish at low throttle with the other sticks centered. The calibration is saved locally. Generic USB controllers need at least four usable Windows joystick axes.

## Troubleshooting

- **No radio in game.** Run `joy.cpl` from Windows Run. If the stick axes do not move there, check the data port, cable and joystick mode. Disconnect extra gamepads and try again. If the radio disconnects in flight, lower the throttle before resuming.
- **Controls reversed or drifting.** Press C and repeat the calibration. Check the live meters before starting. Use a plain transmitter model without mixes or trims.
- **Slow or uneven response.** Pause and cycle L to Balanced or Low Latency. For a clearer view through tight gaps, try **M** to switch motion blur off. Your real-time frame rate depends on the PC.
- **Web game opens without a radio.** Give the game focus, move a stick, then open Radio setup. Use a current desktop browser with graphics acceleration.
- **Still stuck?** [Open a support issue](https://github.com/Insidecylinder9/redline-fpv/issues/new/choose).
