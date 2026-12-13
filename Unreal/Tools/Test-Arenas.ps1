param(
    [Parameter(Mandatory=$true)][string]$EngineRoot
)
$ErrorActionPreference = 'Stop'
$Project = (Resolve-Path (Join-Path $PSScriptRoot '..\GlobalCommand\GlobalCommand.uproject')).Path
$Build = Join-Path $EngineRoot 'Engine\Build\BatchFiles\Build.bat'
$Editor = Join-Path $EngineRoot 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
foreach ($File in @($Build,$Editor)) {
    if (!(Test-Path $File)) { throw "Missing Unreal tool: $File" }
}
if (Get-Process UnrealEditor -ErrorAction SilentlyContinue) {
    throw 'Close Unreal Editor before compiling.'
}
$Logs = Join-Path (Split-Path $Project) 'Saved\ArenaValidation'
New-Item -ItemType Directory -Path $Logs -Force | Out-Null
& $Build GlobalCommandEditor Win64 Development "-Project=$Project" -WaitMutex -NoHotReloadFromIDE 2>&1 | Tee-Object -FilePath (Join-Path $Logs 'Build.log')
if ($LASTEXITCODE -ne 0) { throw "Compilation failed. See $Logs\Build.log" }
& $Editor $Project -unattended -nop4 -NullRHI -nosplash '-ExecCmds=Automation RunTests GlobalCommand' '-TestExit=Automation Test Queue Empty' "-AbsLog=$Logs\Automation.log"
if ($LASTEXITCODE -ne 0) { throw "Automation failed. See $Logs\Automation.log" }
$Log = Get-Content (Join-Path $Logs 'Automation.log') -Raw
if ($Log -match 'No automation tests matched|No tests found|Test Completed\. Result=\{Fail\}|Automation Test Failed') { throw 'Automation did not pass; inspect Automation.log.' }
if ($Log -notmatch 'Test Completed') { throw 'No completed automation tests verified.' }
Write-Host "Build and automation process completed. Inspect logs: $Logs"
Write-Host 'Manual arena graphics, audio, controls and FPS checks are still required.'
