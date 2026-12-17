# Fly the closing line

The film ends in La Rotonde 2.1 with a continuous 24-second camera path. It dives into the turntable pit, climbs around the roof lantern and follows the rails back out. This is a scripted camera move. Its positions and orientations do not represent a recorded pilot or prove that a real quad can follow the exact path.

## Generate and check the camera path

Install the [2.1 developer content](BUILD.md), install Node.js and open an x64 Developer PowerShell for Visual Studio at the repository root. Use a clean working copy. The generator writes `native/v2.1/Saved/finale.csv`.

```powershell
npm ci
$project = Resolve-Path 'native/v2.1'
New-Item -ItemType Directory -Force "$project/Saved" | Out-Null
cl /nologo /EHsc /std:c++17 /O2 /I native/v2.1/Source/RedLineFPV native/v2.1/Tests/check.cpp "/Fo:$project/Saved/check.obj" "/Fe:$project/Saved/check.exe"
node tools/finale.mjs "$project/Saved/check.exe"
```

The [generator](../tools/finale.mjs) uses a cubic B-spline with speed limited through bends. The [checker](../native/v2.1/Tests/check.cpp) samples the segments between poses against the level collision mesh. In the release geometry the camera travels about 282 m. We checked 10,166 samples at intervals of at most 3 cm, with zero contacts and a minimum gap of 0.509 m outside the collision sphere. The CSV has 1,440 rows at 60 Hz. Each row contains the shot index, XYZ in Unreal centimetres, then an XYZW quaternion.

To work on the path without compiling the checker, run `node tools/finale.mjs`. That command alone skips collision testing.

## Render the shot

Use an empty capture directory and allow at least 12 GB for raw frames, in addition to the engine and project. Build the editor target with [the native helper](BUILD.md). Adjust the engine path if needed. This uses the game's built-in proof capture.

```powershell
.\native\Build.ps1 -Version v2.1 -Action Build
$editor = 'C:\Program Files\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe'
$project = Resolve-Path 'native/v2.1'
if ((Test-Path "$project/Saved/poses.csv") -or (Test-Path "$project/Saved/Frames")) {
    throw 'Back up the previous capture and use an empty capture directory.'
}
New-Item -ItemType Directory "$project/Saved/Frames" | Out-Null
Copy-Item "$project/Saved/finale.csv" "$project/Saved/poses.csv"
& $editor "$project/RedLineFPV.uproject" /Game/Spots/grigny -game -windowed -ResX=1920 -ResY=1080 -ForceRes -RenderOffscreen -Unattended -NoSplash -NoSound -NoLiveCoding -NoP4 -RedLineProof -UseFixedTimeStep -FPS=60 | Out-Null
```

Once Unreal exits, confirm 1,440 files of 8,294,400 bytes in `Saved/Frames`. An example silent encode using FFmpeg with libx264 follows.

```powershell
ffmpeg -n -f image2 -framerate 60 -c:v rawvideo -pixel_format bgra -video_size 1920x1080 -i "$project/Saved/Frames/%04d.bgra" -vf "scale=out_color_matrix=bt709:out_range=tv,format=yuv420p" -c:v libx264 -crf 16 -colorspace bt709 -color_trc bt709 -color_primaries bt709 -movflags +faststart "$project/Saved/La-Rotonde.mp4"
```

The film uses an original instrumental and synthesized rotor sound. The render command captures the picture only. If sharing your own version, preserve the [scan attribution, license and change notices](../native/v2.1/CREDITS.txt).

## Compare the browser and Windows solvers

For the five original locations, compare the [JavaScript](../sim/flight.mjs) and [C++](../native/v1.0/Source/RedLineFPV/FlightCore.h) implementations in the same developer shell. This exports the 1.0 flight data into a temporary directory for the test.

```powershell
$env:REDLINE_STAGE = Join-Path $env:TEMP ([guid]::NewGuid().ToString())
$env:CXX = 'cl'
node tools/export-flight.mjs
node tools/flight-core-check.mjs
Remove-Item Env:REDLINE_STAGE
Remove-Item Env:CXX
```

The original comparison runs 58,035 physics ticks across five maps. It checks numerical consistency between implementations. Real flight validation also needs matched airframe, input and gyro data.
