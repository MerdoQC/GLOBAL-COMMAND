param(
    [Parameter(Mandatory=$true)][string]$EngineRoot,
    [Parameter(Mandatory=$true)][string]$BlenderExe,
    [string]$PythonExe='python',
    [switch]$ReplaceModels
)
$ErrorActionPreference='Stop'
$Project=(Resolve-Path (Join-Path $PSScriptRoot '..\GlobalCommand\GlobalCommand.uproject')).Path
$Editor=Join-Path $EngineRoot 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
$Build=Join-Path $EngineRoot 'Engine\Build\BatchFiles\Build.bat'
foreach($f in @($Editor,$Build,$BlenderExe)){if(!(Test-Path -LiteralPath $f -PathType Leaf)){throw "Missing tool: $f"}}
if(Get-Process UnrealEditor -ErrorAction SilentlyContinue){throw 'Close Unreal Editor before running the final preparation.'}
& $Build GlobalCommandEditor Win64 Development "-Project=$Project" -WaitMutex -NoHotReloadFromIDE
if($LASTEXITCODE -ne 0){throw "Initial build failed: $LASTEXITCODE"}
& (Join-Path $PSScriptRoot 'Build-Vehicles.ps1') -BlenderExe $BlenderExe -UnrealEditorCmd $Editor -ReplaceModels:$ReplaceModels
$Audio=Join-Path (Split-Path $Project) 'Saved\GeneratedAudio'
& $PythonExe (Join-Path $PSScriptRoot 'generate_arena_audio.py') --output $Audio
if($LASTEXITCODE -ne 0){throw 'Audio generation failed'}
$Report=Join-Path $Audio 'unreal_audio_report.json'
if(Test-Path -LiteralPath $Report){Remove-Item -LiteralPath $Report}
$env:GC_AUDIO_SOURCE=$Audio
try {
    $Script=Join-Path $PSScriptRoot 'import_arena_audio.py'
    & $Editor $Project '-run=pythonscript' "-script=$Script" -unattended -nop4 -nosplash
    if($LASTEXITCODE -ne 0){throw 'Audio import failed'}
    if(!(Test-Path -LiteralPath $Report)){throw 'Missing audio import report'}
    $Rows=@(Get-Content -LiteralPath $Report -Raw | ConvertFrom-Json)
    $Names=@('FlightLoop','SeaLoop','GroundLoop','Checkpoint','Success','Failure','Impact')
    if($Rows.Count -ne 7 -or @(Compare-Object ($Names | Sort-Object) @($Rows.name | Sort-Object)).Count -ne 0){throw 'Incomplete audio import'}
    foreach($Row in $Rows){if($Row.asset -ne "/Game/Audio/Arena/$($Row.name)" -or $Row.looping -ne $Row.name.EndsWith('Loop')){throw "Invalid audio asset: $($Row.name)"}}
} finally {Remove-Item Env:GC_AUDIO_SOURCE -ErrorAction SilentlyContinue}
& (Join-Path $PSScriptRoot 'Test-Arenas.ps1') -EngineRoot $EngineRoot
Write-Host 'Preparation completed. Manual graphics, sound and gameplay checks remain.'
