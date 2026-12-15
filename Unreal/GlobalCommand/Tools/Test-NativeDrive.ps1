param([string]$UE = "$env:USERPROFILE\Epic Games\UE_5.9")
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$project = Join-Path $root 'GlobalCommand.uproject'
$build = Join-Path $UE 'Engine\Build\BatchFiles\Build.bat'
$editor = Join-Path $UE 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
foreach ($path in @($project, $build, $editor)) {
    if (!(Test-Path -LiteralPath $path)) { throw "Missing $path" }
}
& $build GlobalCommandEditor Win64 Development "-Project=$project" -WaitMutex -NoHotReloadFromIDE
if ($LASTEXITCODE -ne 0) { throw "Unreal build failed ($LASTEXITCODE)" }
$report = Join-Path $root ("Saved\DriveTests\" + (Get-Date -Format 'yyyyMMdd_HHmmss'))
& $editor $project -unattended -nosound -NullRHI -NoSplash '-ExecCmds=Automation RunTests GlobalCommand.Arena' '-TestExit=Automation Test Queue Empty' "-ReportExportPath=$report" -stdout
if ($LASTEXITCODE -ne 0) { throw "Unreal automation failed ($LASTEXITCODE)" }
$data = Get-Content -Raw -LiteralPath (Join-Path $report 'index.json') | ConvertFrom-Json
if ($data.failed -or $data.notRun -or !$data.succeeded) { throw "Inspect $report" }
foreach ($name in @('FlightMotion','VisualMotion','DriveAssist')) {
    if (!($data.tests | Where-Object { $_.fullTestPath -eq "GlobalCommand.Arena.$name" -and $_.state -like 'Success*' })) { throw "Missing or failed $name" }
}
Write-Host "Editor build and automation passed. Play-in-editor checks still required. $report"
