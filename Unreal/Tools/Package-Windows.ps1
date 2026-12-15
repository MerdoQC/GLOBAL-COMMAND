param(
    [Parameter(Mandatory=$true)][string]$EngineRoot,
    [ValidateSet('Development','Shipping')][string]$Configuration='Shipping',
    [string]$OutputDir
)
$ErrorActionPreference='Stop'
$Project=(Resolve-Path (Join-Path $PSScriptRoot '..\GlobalCommand\GlobalCommand.uproject')).Path
$UAT=Join-Path $EngineRoot 'Engine\Build\BatchFiles\RunUAT.bat'
if(!(Test-Path -LiteralPath $UAT -PathType Leaf)){throw "Missing Unreal Automation Tool: $UAT"}
if(Get-Process UnrealEditor -ErrorAction SilentlyContinue){throw 'Close Unreal Editor before packaging.'}
if(!$OutputDir){$OutputDir=Join-Path (Split-Path $Project) "Saved\Packages\$Configuration"}
$OutputDir=[IO.Path]::GetFullPath($OutputDir)
New-Item -ItemType Directory -Path $OutputDir -Force | Out-Null
if(@(Get-ChildItem -LiteralPath $OutputDir -Force).Count -ne 0){throw "Choose an empty output directory to avoid stale packages: $OutputDir"}
$Log=Join-Path (Split-Path $Project) "Saved\Package-$Configuration.log"
$Args=@('BuildCookRun',"-project=$Project",'-noP4','-unattended','-platform=Win64',"-clientconfig=$Configuration",'-build','-cook','-stage','-pak','-iostore','-archive',"-archivedirectory=$OutputDir",'-prereqs','-utf8output')
& $UAT @Args 2>&1 | Tee-Object -FilePath $Log
if($LASTEXITCODE -ne 0){throw "Packaging failed. See $Log"}
$Launchers=@(Get-ChildItem -LiteralPath $OutputDir -Recurse -File -Filter 'GlobalCommand.exe')
if($Launchers.Count -eq 0){throw 'No packaged launcher found.'}
$Containers=@(Get-ChildItem -LiteralPath $OutputDir -Recurse -File | Where-Object {$_.Extension -in @('.pak','.ucas')})
if($Containers.Count -eq 0){throw 'No cooked content containers found.'}
$Manifest=Get-ChildItem -LiteralPath $OutputDir -Recurse -File | ForEach-Object {
    [PSCustomObject]@{Path=$_.FullName.Substring($OutputDir.Length).TrimStart('\');Bytes=$_.Length;SHA256=(Get-FileHash -LiteralPath $_.FullName -Algorithm SHA256).Hash}
}
$Manifest | ConvertTo-Json -Depth 3 | Set-Content -LiteralPath (Join-Path $OutputDir 'package-manifest.json') -Encoding UTF8
Write-Host "Package created at $OutputDir. Manual launch and gameplay checks remain."
