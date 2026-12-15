param(
    [Parameter(Mandatory=$true)][string]$EngineRoot,
    [Parameter(Mandatory=$true)][string]$BlenderExe,
    [Parameter(Mandatory=$true)][string]$IsccExe,
    [string]$PythonExe='python',
    [string]$Version='0.1.0',
    [switch]$ReplaceModels
)
$ErrorActionPreference='Stop'
foreach($Tool in @($BlenderExe,$IsccExe,(Join-Path $EngineRoot 'Engine\Build\BatchFiles\RunUAT.bat'),(Join-Path $EngineRoot 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'))){
    if(!(Test-Path -LiteralPath $Tool -PathType Leaf)){throw "Missing release tool: $Tool"}
}
& $PythonExe (Join-Path $PSScriptRoot 'check_sources.py')
if($LASTEXITCODE -ne 0){throw 'Static preflight failed; release stopped before build.'}
$Root=(Resolve-Path (Join-Path $PSScriptRoot '..\GlobalCommand')).Path
$Release=Join-Path $Root "Saved\Releases\$Version"
if($Version -notmatch '^\d+\.\d+\.\d+(-[A-Za-z0-9.-]+)?$'){throw 'Invalid version'}
if(Test-Path -LiteralPath $Release){throw "Release directory already exists: $Release. Choose a new version."}
New-Item -ItemType Directory -Path $Release -Force | Out-Null
$Log=Join-Path $Release 'release-transcript.log'
Start-Transcript -Path $Log
try {
    & (Join-Path $PSScriptRoot 'Prepare-FinalBuild.ps1') -EngineRoot $EngineRoot -BlenderExe $BlenderExe -PythonExe $PythonExe -ReplaceModels:$ReplaceModels
    $Package=Join-Path $Release 'Package'
    & (Join-Path $PSScriptRoot 'Package-Windows.ps1') -EngineRoot $EngineRoot -Configuration Shipping -OutputDir $Package
    $Candidates=@(Get-ChildItem -LiteralPath $Package -Recurse -File -Filter 'GlobalCommand.exe' | Where-Object {
        Test-Path -LiteralPath (Join-Path $_.DirectoryName 'Engine')
    })
    if($Candidates.Count -ne 1){throw 'Could not uniquely locate packaged game root'}
    & (Join-Path $PSScriptRoot 'Build-Installer.ps1') -PackageDir $Candidates[0].DirectoryName -IsccExe $IsccExe -Version $Version -OutputDir (Join-Path $Release 'Installer')
    Write-Host 'Release candidate generated. Installation and manual gameplay validation remain.'
} finally {Stop-Transcript}
