# Build RedLine FPV

For **V6**, use the [complete Unreal project](https://github.com/Insidecylinder9/redline-fpv/releases/download/v6.0.0/RedLine-FPV-V6-UE59-Source.zip) and [V6 build instructions](../native/v6.0/BUILD.txt). The steps below apply to earlier versions.

To fly immediately, choose the **Windows x64** or **Offline Web** package on the [releases page](https://github.com/Insidecylinder9/redline-fpv/releases). To change the game, download the matching source and follow one of the two paths below. Run commands from the repository root.

The [MIT license](../LICENSE) covers the original game code. [Map and dependency rights](../RIGHTS.md) are separate. Unreal Engine comes from [Epic](https://www.unrealengine.com/download) under its own terms.

## Native Windows game

Use Windows x64, a DirectX 12 graphics card, Unreal Engine 5.9 with Win64 support, and Visual Studio 2022 with Game development with C++, MSVC v143 and a Windows SDK. Keep the checkout path short, for example `C:\Dev\RedLine`. Close any open editor instance for the project before compiling.

### 1. Get matching level content

| Project | Editable content | Source and checksums |
| --- | --- | --- |
| `native/v3.0` · La Rotonde and expanded industrial yard | [3.0.0 ZIP](https://github.com/Insidecylinder9/redline-fpv/releases/download/v3.0.0/RedLine-FPV-3.0.0-Unreal-Content.zip) | [v3.0.0](https://github.com/Insidecylinder9/redline-fpv/releases/tag/v3.0.0) |
| `native/v2.1` · La Rotonde with Pocket preset and Escape menu | [2.1.0 ZIP](https://github.com/Insidecylinder9/redline-fpv/releases/download/v2.1.0/RedLine-FPV-2.1.0-Unreal-Content.zip) | [v2.1.0](https://github.com/Insidecylinder9/redline-fpv/releases/tag/v2.1.0) |
| `native/v2.0` · Original La Rotonde | [2.0.0 ZIP](https://github.com/Insidecylinder9/redline-fpv/releases/download/v2.0.0/RedLine-FPV-2.0.0-Unreal-Content.zip) | [v2.0.0](https://github.com/Insidecylinder9/redline-fpv/releases/tag/v2.0.0) |
| `native/v1.0` · Packard Plant and four other locations | [1.0.0 ZIP](https://github.com/Insidecylinder9/redline-fpv/releases/download/v1.0.0/RedLine-FPV-1.0.0-Unreal-Content.zip) | [v1.0.0](https://github.com/Insidecylinder9/redline-fpv/releases/tag/v1.0.0) |

Check the archive before extracting. Compare the printed hash with the line for that exact ZIP in `SHA256SUMS.txt` from the same release.

```powershell
$zip = Join-Path $HOME 'Downloads\RedLine-FPV-3.0.0-Unreal-Content.zip'
.\native\Build.ps1 -Version v3.0 -Action Check -ContentZip $zip
```

Extract the ZIP into an empty temporary folder. Copy its **Content** directory directly beside the matching `RedLineFPV.uproject`. For example, the map should appear as `native\v3.0\Content\Spots\grigny.umap`. Preserve `Content\FlightData` for collisions and launches. Each project needs its own version of the files.

### 2. Build and run

[Build.ps1](../native/Build.ps1) finds a standard Epic Games installation under Program Files or your user folder. For a different location, supply `-EngineRoot 'D:\Epic Games\UE_5.9'` on each command or set `REDLINE_UE_ROOT` to that directory.

```powershell
.\native\Build.ps1 -Version v3.0 -Action Check
.\native\Build.ps1 -Version v3.0 -Action Play
```

`Check` inspects project inputs and engine tools. `Play` compiles the editor target and starts the default map in a window. Expect a longer first load while shaders compile. To edit the scene, use `-Action Build` and open the project file, then select a map under **Content → Spots**. The startup editor world can be empty. See the [flight model](../native/v3.0/Source/RedLineFPV/FlightCore.h), [USB radio mapping](../native/v3.0/Source/RedLineFPV/RotorRadio.cpp) and [game controls](../native/v3.0/Source/RedLineFPV/RedLineFPV.cpp).

### 3. Make a standalone build

```powershell
.\native\Build.ps1 -Version v3.0 -Action Package
```

The helper builds the editor and Shipping targets, cooks the maps, stages the game and copies notices. Launch `native\v3.0\Saved\StagedBuilds\Windows\RedLineFPV.exe`. Keep the whole Windows directory together. Check the [player terms](PLAYER-TERMS.txt), credits and your own distribution requirements before sharing a build.

### Optional · Regenerate La Rotonde

Skip this section when using the release content ZIP. Use a separate working copy for level generation because an import replaces generated level assets. Follow [the Grigny export and collision steps](../flight30/README.md) first. They produce `Exchange` and `Content\FlightData` in the native project. Keep the project's Python Script, Editor Scripting Utilities and Interchange plugins enabled.

For the final V3.0 steel pass, obtain [Rusty Iron 02](https://polyhaven.com/a/rusty_iron_02) and [Rusty Metal 04](https://polyhaven.com/a/rusty_metal_04) from Poly Haven. The following optional PowerShell commands download their six 2K JPEG maps, including DirectX normals and packed occlusion, roughness and metalness. Check that `native\v3.0\Steel` contains only these six files before importing.

```powershell
$steel = New-Item -ItemType Directory -Force -Path '.\native\v3.0\Steel'
foreach ($set in 'rusty_iron_02','rusty_metal_04') {
    foreach ($map in 'diff','nor_dx','arm') {
        $file = "$($set)_$($map)_2k.jpg"
        $path = Join-Path $steel.FullName $file
        if (!(Test-Path -LiteralPath $path)) {
            Invoke-WebRequest -Uri "https://dl.polyhaven.org/file/ph-assets/Textures/jpg/2k/$set/$file" -OutFile $path
        }
    }
}
.\native\Build.ps1 -Version v3.0 -Action Import -Steel
```

For 2.1, use [the original refinement instructions](../refine/README.md) and replace v3.0 with v2.1 throughout. Omit `-Steel` to use the base materials. For V2.0 use `.\native\Build.ps1 -Version v2.0 -Action Import`. The helper checks each GLB against its manifest, runs the level and lens scripts, and applies the V2.0 polish and precision passes automatically. Check the project's `Saved\Logs` if an import fails. Use `-Action Play` after the import.

## Offline browser game

The web project builds the five-location 1.0 game. It uses Node.js 22 or newer with npm and Python 3.10 or newer available as `python`. It runs independently of Unreal Engine and the Grigny content packs.

```sh
npm ci
npm test
npm run build
npm run release
```

Open `RedLine.html` locally to play. The release step writes `release/RedLine-FPV-v1.0.0-Packard.zip` and its SHA-256 file. The archive includes `index.html`, [controls](PLAY.txt) and [third-party notices](THIRD-PARTY.txt). Rerun the build after any source change before packaging.
