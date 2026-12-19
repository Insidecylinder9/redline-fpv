# Fly RedLine FPV

**[Download V5 for Windows x64](https://github.com/Insidecylinder9/redline-fpv/releases/download/v5.0.1/RedLine-FPV-V5-Pilot-Windows-x64.zip)** · [Earlier builds](https://github.com/Insidecylinder9/redline-fpv/releases) · [Browser instructions](PLAY.txt)

## Installation

1. Choose the Windows-x64 ZIP and save it locally. Allow about 2 GB for the download and extracted game. Use a separate folder for every version.
2. Right-click the ZIP and choose **Extract All**. Read the included [player terms](PLAYER-TERMS.txt). Open the extracted folder and run **RedLineFPV.exe**. Keep its folders together.
3. If Windows reports a missing VC runtime, install the [Microsoft Visual C++ x64 Redistributable](https://aka.ms/vc14/vc_redist.x64.exe) from Microsoft. The Windows edition targets x64 PCs with DirectX 12 graphics. No Steam, Epic or Unreal installation is required.

To check a download, open PowerShell in the folder containing the ZIP. Compare the result against **SHA256SUMS.txt** from the [V5 release](https://github.com/Insidecylinder9/redline-fpv/releases/tag/v5.0.1).

```powershell
Get-FileHash -Algorithm SHA256 .\RedLine-FPV-V5-Pilot-Windows-x64.zip
```

The game executable is unsigned. If a checksum differs, discard the file. Do not turn off security protections.

## Set up the transmitter

Keep any real aircraft powered off. Connect a radio with a USB data cable and choose **USB Joystick** on EdgeTX. Launch the game. For a new radio you must complete ten prompts before flying with it. **Esc** during setup selects keyboard control instead.

1. Begin with throttle low and all other sticks centered. Hold the position and press **Enter**.
2. Record full throttle, then minimum throttle. Press **Enter** at each position.
3. Keep throttle low. Record roll right, roll left, pitch forward, pitch back, yaw right and yaw left. Move just the requested axis and press **Enter** at each stop.
4. Return to low throttle and centered sticks. Press **Enter** to finish. Check the four mapped bars for direction and full travel before starting.

Confirmed profiles are saved locally when Windows can identify one matching radio with a usable serial number. If identification is ambiguous, repeat setup on reconnecting. After changing your radio model, channel order, trims or endpoints, use **C** in the menu to recalibrate.

## Your first flight in V5

V5.0.1 starts with **01 / 08 · Traverse** and the **5″ Bando Thrasher**. Follow the [recommended starting settings](../README.md#recommended-starting-settings) for **Agile** stick feel and **V5 Loaded** physics. Lower throttle, center the other sticks and press **Enter**. Raise throttle gently and follow the turntable toward an open bay.

With a radio you fly in acro. Centering the sticks stops rotation and holds your current attitude. Use a small opposite input to level out. On keyboard, assist starts enabled. Use **W/S** to climb or descend, **A/D** to yaw and the arrows to pitch and roll.

Practice is untimed. You can land and lift off again. God mode starts on so you can keep flying after contact. **Esc** opens the menu. To quit from there, press **X** and then **Enter**.

## V5 controls

[Full controls, settings and eight practice routes](../native/v5.0/README.md) · [Quick reference](../native/v5.0/START%20HERE.txt)

Press **J** to switch input, **C** to calibrate a connected radio or **A** to toggle keyboard assist. Use **L** to cycle from Low Latency through Balanced and Cinematic. **U** changes volume.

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
