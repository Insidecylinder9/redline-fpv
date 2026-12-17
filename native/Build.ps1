# RedLine FPV native projects. Windows PowerShell 5.1 or PowerShell 7.
[CmdletBinding()]
param(
    [ValidateSet('v1.0','v2.0','v2.1','v2.2','v3.0')][string]$Version='v3.0',
    [ValidateSet('Check','Build','Play','Package','Import')][string]$Action='Check',
    [string]$EngineRoot=$env:REDLINE_UE_ROOT,
    [string]$ContentZip,
    [switch]$Steel
)
$ErrorActionPreference='Stop'
$dir=Join-Path $PSScriptRoot $Version
$project=Join-Path $dir 'RedLineFPV.uproject'
$repo=Split-Path $PSScriptRoot -Parent
$release=$Version.Substring(1)+'.0'
$zipName="RedLine-FPV-$release-Unreal-Content.zip"
$maps=@('grigny')
if($Version -eq 'v1.0'){ $maps=@('packard','detroit','tower','hotel','works') }
if($Steel -and ($Action -ne 'Import' -or $Version -notin @('v2.1','v2.2','v3.0'))){throw 'Use -Steel with -Action Import and version v2.1, v2.2 or v3.0.'}
if(!(Test-Path -LiteralPath $project -PathType Leaf)){throw "Missing $project"}
$needed=@()
foreach($id in $maps){
    $needed+="Content/FlightData/$id.json"
    if($id -eq 'grigny'){ $needed+="Content/FlightData/$id.tri" }
    if($Action -ne 'Import'){ $needed+="Content/Spots/$id.umap" }
}
# Offline archive inspection. No files are extracted or overwritten.
if($ContentZip){
    if($Action -ne 'Check'){throw 'Use -ContentZip with -Action Check. Extract Content before building.'}
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    $zip=[IO.Compression.ZipFile]::OpenRead((Resolve-Path -LiteralPath $ContentZip).Path)
    try {
        foreach($name in $needed){
            $entry=$zip.GetEntry($name)
            if(!$entry -or $entry.Length -lt 1){throw "Missing $name in archive. Expected $zipName."}
        }
        $reader=[IO.StreamReader]::new($zip.GetEntry('BUILD.txt').Open())
        try { $label=$reader.ReadLine() } finally { $reader.Dispose() }
        if(!$label.StartsWith("RedLine FPV $release ")){throw "Wrong version. Expected $zipName."}
    } finally { $zip.Dispose() }
    Write-Output "Checked $Version archive. Compare SHA-256 to the published SHA256SUMS.txt."
    (Get-FileHash -LiteralPath $ContentZip -Algorithm SHA256).Hash
    return
}
foreach($name in $needed){
    $path=Join-Path $dir $name
    if(!(Test-Path -LiteralPath $path -PathType Leaf) -or !(Get-Item -LiteralPath $path).Length){
        throw "Missing $path. Extract Content from $zipName next to the .uproject or consult docs/BUILD.md."
    }
}
if(!$EngineRoot){
    foreach($where in @($env:ProgramFiles,$env:USERPROFILE)){
        $candidate=Join-Path $where 'Epic Games\UE_5.9'
        if(Test-Path -LiteralPath (Join-Path $candidate 'Engine\Build\BatchFiles\Build.bat')){ $EngineRoot=$candidate; break }
    }
}
if(!$EngineRoot){throw 'Set REDLINE_UE_ROOT or pass -EngineRoot pointing at the UE_5.9 installation.'}
$root=(Resolve-Path -LiteralPath $EngineRoot).Path
$build=Join-Path $root 'Engine\Build\BatchFiles\Build.bat'
$uat=Join-Path $root 'Engine\Build\BatchFiles\RunUAT.bat'
$editor=Join-Path $root 'Engine\Binaries\Win64\UnrealEditor.exe'
$cmdEditor=Join-Path $root 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
foreach($file in @($build,$uat,$editor,$cmdEditor)){
    if(!(Test-Path -LiteralPath $file -PathType Leaf)){throw "Missing Unreal tool $file"}
}
Write-Output "Project $project"
Write-Output "Engine $root"
if($Action -eq 'Check'){ Write-Output 'Required map files, flight files and engine tools present.'; return }
if($Action -eq 'Import'){
    foreach($id in $maps){
        $glb=Join-Path $dir "Exchange\$id.glb"
        $metadata=Get-Content -LiteralPath (Join-Path $dir "Exchange\$id.json") -Raw | ConvertFrom-Json
        if($metadata.id -ne $id -or (Get-FileHash -LiteralPath $glb).Hash -ne $metadata.sha256){throw "GLB manifest mismatch for $id"}
    }
    if($Version -eq 'v3.0'){
        0..16 | ForEach-Object {
            $file=Join-Path $dir ('Paint/T_YardPaint{0:00}.png' -f $_)
            if(!(Test-Path -LiteralPath $file)){throw 'Run node flight30/make-paint.mjs native/v3.0 first.'}
        }
    }
    if($Steel){
        foreach($set in 'rusty_iron_02','rusty_metal_04'){
            foreach($type in 'diff','nor_dx','arm'){
                $jpg=Join-Path $dir "Steel\$($set)_$($type)_2k.jpg"
                if(!(Test-Path -LiteralPath $jpg -PathType Leaf)){throw "Missing $jpg"}
            }
        }
    }
}

& $build RedLineFPVEditor Win64 Development "-Project=$project" -WaitMutex -NoHotReloadFromIDE -MaxParallelActions=2
if($LASTEXITCODE -ne 0){throw "Editor build failed with exit code $LASTEXITCODE."}
if($Action -eq 'Build'){Write-Output "Open $project"; return}
function Invoke-RedLineEditorPass([string]$Pass,[string]$Marker){
    $script=(Join-Path $dir "Editor\$Pass.py").Replace('\','/')
    $log=Join-Path $dir "Saved\Logs\$($env:REDLINE_SPOT)-$Pass.log"
    $argsUE=@(('"{0}"' -f $project),'-unattended','-NoSplash','-NoSound','-NoLiveCoding','-NoP4',
        ('-ABSLOG="{0}"' -f $log),('-ExecutePythonScript="{0}"' -f $script))
    $process=Start-Process -FilePath $cmdEditor -ArgumentList $argsUE -WindowStyle Hidden -PassThru -Wait
    if($process.ExitCode -ne 0 -or !(Select-String -LiteralPath $log -SimpleMatch $Marker -Quiet)){throw "Check $log"}
    Write-Output $Marker
}
if($Action -eq 'Import'){
    New-Item -ItemType Directory -Path (Join-Path $dir 'Saved\Logs') -Force | Out-Null
    $previous=$env:REDLINE_SPOT
    try {
        foreach($id in $maps){
            $env:REDLINE_SPOT=$id
            Invoke-RedLineEditorPass 'build_spots' "[RedLineFPV] Saved /Game/Spots/$id"
            if($Version -ne 'v1.0'){Invoke-RedLineEditorPass 'camera' 'Saved Grigny FPV lens'}
            if($Version -eq 'v2.0'){
                Invoke-RedLineEditorPass 'polish' 'Polish saved'
                Invoke-RedLineEditorPass 'precision' 'Saved scan with full fallback triangles'
            }
            if($Steel){Invoke-RedLineEditorPass 'steel' 'Rebuilt rim'}
            if($Version -eq 'v3.0'){Invoke-RedLineEditorPass 'repaint' 'Saved 17 weathered paint instances'}
        }
    } finally { $env:REDLINE_SPOT=$previous }
    return
}
if($Action -eq 'Play'){
    Start-Process -FilePath $editor -ArgumentList @(('"{0}"' -f $project),"/Game/Spots/$($maps[0])",'-game','-windowed','-ResX=1600','-ResY=900','-NoSplash','-NoLiveCoding')
    return
}
& $build RedLineFPV Win64 Shipping "-Project=$project" -WaitMutex -NoHotReloadFromIDE -MaxParallelActions=2
if($LASTEXITCODE -ne 0){throw "Shipping build failed with exit code $LASTEXITCODE."}
$mapList=($maps | ForEach-Object { "/Game/Spots/$_" }) -join '+'
& $uat BuildCookRun "-project=$project" -installed -noP4 -unattended -utf8output -skipbuildeditor -nocompileeditor -platform=Win64 -clientconfig=Shipping -skipbuild -cook "-map=$mapList" -stage -pak -iostore -compressed -package -nodebuginfo
$windows=Join-Path $dir 'Saved\StagedBuilds\Windows'
if($LASTEXITCODE -ne 0 -or !(Test-Path -LiteralPath (Join-Path $windows 'RedLineFPV.exe'))){throw "Packaging failed with exit code $LASTEXITCODE."}
foreach($name in 'CREDITS.txt','THIRD-PARTY.txt'){Copy-Item -LiteralPath (Join-Path $dir $name) -Destination $windows -Force}
foreach($name in 'LICENSE','docs\PLAYER-TERMS.txt'){Copy-Item -LiteralPath (Join-Path $repo $name) -Destination $windows -Force}
if(Test-Path "$dir/START HERE.txt"){Copy-Item -LiteralPath "$dir/START HERE.txt" -Destination $windows -Force}
Write-Output "Standalone build $windows\RedLineFPV.exe"
