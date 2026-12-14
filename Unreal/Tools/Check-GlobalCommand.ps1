# Read-only inventory. Optional -Build compiles the editor target without opening it.
[CmdletBinding()]
param([switch]$Build, [string]$EngineRoot)
$ErrorActionPreference = 'Stop'
$root = Join-Path (Split-Path $PSScriptRoot -Parent) 'GlobalCommand'
$project = Join-Path $root 'GlobalCommand.uproject'
$content = Join-Path $root 'Content'
$version = (Get-Content -LiteralPath $project -Raw | ConvertFrom-Json).EngineAssociation
Write-Host "Project: $project | UE $version"
$paths = @('RealisticDesertPack\Maps\Desert_H.umap','FC_Coastal_Landscape\Maps\Map_CoastalLandscape.umap')
foreach ($slot in 'Aero_A100','Aero_A200','Terra_T60','Terra_T80','Maris_M40','Maris_M70') {
    $paths += "Vehicles\$slot\SM_$slot.uasset"
}
foreach ($slot in 'F4','Rafale','Su27','Leopard2A6','ChallengerII','T72','BTR80','GeraldFord','Type23','Nimitz') {
    $paths += "Exhibition\$slot\SM_$slot.uasset"
}
foreach ($item in $paths) {
    $path = Join-Path $content $item
    if ((Test-Path -LiteralPath $path -PathType Leaf) -and (Get-Item -LiteralPath $path).Length -gt 0) {
        Write-Host "OK       $item" -ForegroundColor Green
    } else {
        Write-Warning "Missing or empty: $item"
    }
}
foreach ($folder in 'NeonParallax','WaterPlane') {
    $path = Join-Path $content $folder
    if (Test-Path -LiteralPath $path) {
        Get-ChildItem -LiteralPath $path -File -Recurse -Filter '*.umap' | ForEach-Object { Write-Host "Map: $($_.Name)" }
    }
}
if (!$EngineRoot) {
    $key = "HKLM:\SOFTWARE\EpicGames\Unreal Engine\$version"
    if (Test-Path -LiteralPath $key) { $EngineRoot = (Get-ItemProperty -LiteralPath $key).InstalledDirectory }
    if (!$EngineRoot) { $EngineRoot = Join-Path $env:ProgramFiles "Epic Games\UE_$version" }
}
$builder = Join-Path $EngineRoot 'Engine\Build\BatchFiles\Build.bat'
if (!(Test-Path -LiteralPath $builder -PathType Leaf)) {
    Write-Warning "Build.bat missing under $EngineRoot. Specify -EngineRoot."
    return
}
Write-Host "Build tool: $builder"
if (!$Build) { return }
if (Get-Process -Name UnrealEditor -ErrorAction SilentlyContinue) { throw 'Close Unreal Editor before building.' }
& $builder GlobalCommandEditor Win64 Development "-Project=$project" -WaitMutex
if ($LASTEXITCODE -ne 0) { throw "Build failed: $LASTEXITCODE" }
Write-Host 'Editor target built.' -ForegroundColor Green
