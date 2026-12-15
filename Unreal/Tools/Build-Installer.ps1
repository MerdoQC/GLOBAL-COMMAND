param(
    [Parameter(Mandatory=$true)][string]$PackageDir,
    [Parameter(Mandatory=$true)][string]$IsccExe,
    [string]$Version='0.1.0',
    [string]$OutputDir
)
$ErrorActionPreference='Stop'
if($Version -notmatch '^\d+\.\d+\.\d+(-[A-Za-z0-9.-]+)?$'){throw 'Invalid version'}
$PackageDir=(Resolve-Path -LiteralPath $PackageDir).Path
$IsccExe=(Resolve-Path -LiteralPath $IsccExe).Path
if(!(Test-Path -LiteralPath $IsccExe -PathType Leaf)){throw 'Missing Inno Setup compiler'}
if(!(Test-Path -LiteralPath (Join-Path $PackageDir 'GlobalCommand.exe') -PathType Leaf)){throw 'Select the packaged Windows directory containing GlobalCommand.exe'}
$Containers=@(Get-ChildItem -LiteralPath $PackageDir -Recurse -File | Where-Object {$_.Extension -in @('.pak','.ucas')})
if($Containers.Count -eq 0){throw 'Missing cooked content'}
if(!$OutputDir){$OutputDir=Join-Path $PSScriptRoot '..\GlobalCommand\Saved\Installers'}
$OutputDir=[IO.Path]::GetFullPath($OutputDir)
if($OutputDir.TrimEnd('\').StartsWith($PackageDir.TrimEnd('\')+'\',[StringComparison]::OrdinalIgnoreCase) -or $OutputDir.TrimEnd('\') -eq $PackageDir.TrimEnd('\')){throw 'Installer output must be outside packaged game directory'}
New-Item -ItemType Directory -Path $OutputDir -Force | Out-Null
$Installer=Join-Path $OutputDir "GlobalCommand-Setup-$Version.exe"
if(Test-Path -LiteralPath $Installer){throw "Installer already exists: $Installer"}
$Script=(Resolve-Path (Join-Path $PSScriptRoot '..\Installer\GlobalCommand.iss')).Path
& $IsccExe "/DPackageDir=$PackageDir" "/DOutputDir=$OutputDir" "/DGameVersion=$Version" $Script
if($LASTEXITCODE -ne 0){throw "Installer compiler failed: $LASTEXITCODE"}
if(!(Test-Path -LiteralPath $Installer -PathType Leaf)){throw 'Expected installer not found'}
$Hash=Get-FileHash -LiteralPath $Installer -Algorithm SHA256
"$($Hash.Hash)  $([IO.Path]::GetFileName($Installer))" | Set-Content -LiteralPath "$Installer.sha256" -Encoding ASCII
Write-Host "Installer created: $Installer"
Write-Host 'Manual installation, launch, update and uninstall tests remain mandatory.'
