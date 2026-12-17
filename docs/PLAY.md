# Fly RedLine FPV

**[Get Windows 2.1](https://github.com/Insidecylinder9/redline-fpv/releases/download/v2.1.0/RedLine-FPV-2.1.0-Windows-x64.zip)** · [Earlier builds](https://github.com/Insidecylinder9/redline-fpv/releases) · [Browser instructions](PLAY.txt)

## Installation

1. Choose the Windows-x64 ZIP and save it locally. Allow about 2 GB for the download and extracted game. Use a separate folder for every version.
2. Right-click the ZIP and choose **Extract All**. Read the included [player terms](PLAYER-TERMS.txt). Open the extracted folder and run **RedLineFPV.exe**. Keep its folders together.
3. If Windows reports a missing VC runtime, install the [Microsoft Visual C++ x64 Redistributable](https://aka.ms/vc14/vc_redist.x64.exe) from Microsoft. The Windows edition targets x64 PCs with DirectX 12 graphics. No Steam, Epic or Unreal installation is required.

To check a download, open PowerShell in the folder containing the ZIP. Compare the result against **SHA256SUMS.txt** from the same release.

```powershell
Get-FileHash -Algorithm SHA256 .\RedLine-FPV-2.1.0-Windows-x64.zip
```

The game executable is unsigned. If a checksum differs, discard the file. Do not turn off security protections.

## Set up the transmitter

Use a USB data cable and a joystick model on the radio. Keep any real aircraft powered off. With EdgeTX choose **USB Joystick**, then start the game. In 2.1 check the four mapped bars on the right.

![Version 2.1 controls and live Pocket mapping](images/pocket.jpg)

A matching RadioMaster Pocket uses a measured preset. Channel order can vary by radio model and mixer settings. Confirm throttle rises to full, and check right roll, forward pitch and right yaw individually. Return all controls to rest. On the tested Pocket, Windows reported throttle on Z, roll on X, pitch on Y and yaw on inverted V.

Press **C** to set up a different layout. Follow each prompt and press **Enter** while holding each requested position. Move one axis at a time. Start and finish at low throttle with the other sticks centered. The calibration is saved locally. Generic USB controllers need at least four usable Windows joystick axes.

With a radio you fly in acro. Centering the sticks stops rotation and holds your current attitude. Use a small opposite input to level out.

## Windows controls

| Action | Key |
| --- | --- |
| Start or resume | Enter |
| Pause or resume | Space, or Esc in 2.1 |
| Exit 2.1 | From the pause menu, X then Enter. Esc cancels. |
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
| Switch quad, rates or flight physics | Q, P or K while paused |
| Adjust tilt and field of view | Up/down and left/right while paused |
| Graphics and daylight | L and Y while paused |
| Keyboard assist | A while paused, keyboard selected |
| Select location in Windows 1.0 | 1 through 5 while paused |

## Troubleshooting

- **No radio in game.** Run `joy.cpl` from Windows Run. If the stick axes do not move there, check the data port, cable and joystick mode. Disconnect extra gamepads and try again. If the radio disconnects in flight, lower the throttle before resuming.
- **Controls reversed or drifting.** Press C and repeat the calibration. Check the live meters before starting. Use a plain transmitter model without mixes or trims.
- **Slow or uneven response.** Pause and cycle L to Balanced or Low Latency. The cinematic videos use fixed render steps. Your real-time frame rate depends on the PC.
- **Web game opens without a radio.** Give the game focus, move a stick, then open Radio setup. Use a current desktop browser with graphics acceleration.
- **Still stuck?** [Open a support issue](https://github.com/Insidecylinder9/redline-fpv/issues/new/choose).
