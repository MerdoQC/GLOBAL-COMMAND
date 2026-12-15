param(
    [Parameter(Mandatory=$true)][string]$BlenderExe,
    [Parameter(Mandatory=$true)][string]$UnrealEditorCmd,
    [switch]$ReplaceModels,
    [switch]$SkipGeneration
)
$ErrorActionPreference = 'Stop'
$tools = $PSScriptRoot
$project = Join-Path $tools '..\GlobalCommand\GlobalCommand.uproject'
$output = Join-Path $tools '..\GlobalCommand\Saved\GeneratedVehicles'
foreach ($file in @($BlenderExe,$UnrealEditorCmd,$project)) {
    if (!(Test-Path -LiteralPath $file -PathType Leaf)) { throw "Missing file: $file" }
}
if (Get-Process UnrealEditor -ErrorAction SilentlyContinue) { throw 'Close Unreal Editor before importing assets.' }
New-Item -ItemType Directory -Path $output -Force | Out-Null
$output = (Resolve-Path -LiteralPath $output).Path
if (!$SkipGeneration) {
    & $BlenderExe -b -t 4 --python-exit-code 1 --python (Join-Path $tools 'generate_civil_models.py') -- --output $output
    if ($LASTEXITCODE -ne 0) { throw "Blender failed: $LASTEXITCODE" }
}
$names = @('Aero_A100','Aero_A200','Terra_T60','Terra_T80','Maris_M40','Maris_M70')
foreach ($name in $names) {
    foreach ($suffix in @('', '_LOD1', '_LOD2')) {
        $fbx = Join-Path $output "$name\SM_$name$suffix.fbx"
        if (!(Test-Path -LiteralPath $fbx -PathType Leaf) -or (Get-Item -LiteralPath $fbx).Length -eq 0) { throw "Missing FBX: $fbx" }
    }
}
$env:GC_VEHICLE_SOURCE = $output
$env:GC_REPLACE_MODELS = if ($ReplaceModels) { '1' } else { '0' }
$report = Join-Path $output 'unreal_import_report.json'
if (Test-Path -LiteralPath $report) { Remove-Item -LiteralPath $report }
try {
    $project = (Resolve-Path -LiteralPath $project).Path
    $script = Join-Path $tools 'import_civil_models.py'
    $proc = Start-Process -FilePath $UnrealEditorCmd -ArgumentList @("`"$project`"","-ExecutePythonScript=`"$script`"","-unattended","-nop4","-nosplash","-nullrhi") -Wait -PassThru
    if ($proc.ExitCode -ne 0) { throw "Unreal import failed: $($proc.ExitCode)" }
    if (!(Test-Path -LiteralPath $report)) { throw 'Missing import report.' }
    $results = @((Get-Content -LiteralPath $report -Raw | ConvertFrom-Json) | ForEach-Object { $_ })
    if ($results.Count -ne 6 -or @($results | Where-Object { $_.status -notin @('imported','skipped_existing') }).Count -gt 0) { throw "Incomplete import: $report" }
    $actualNames = @($results | ForEach-Object { $_.name } | Sort-Object)
    if (@(Compare-Object ($names | Sort-Object) $actualNames).Count -ne 0) { throw 'Vehicle report has missing or unexpected model names.' }
    foreach ($row in $results) {
        if ([int]$row.lod_count -lt 3) { throw "Incomplete LOD chain: $($row.name)" }
        $expected = "/Game/Vehicles/$($row.name)/SM_$($row.name)"
        if ($row.asset -ne $expected) { throw "Unexpected asset path: $($row.asset)" }
    }
    $results | Format-Table
    Write-Host "Vehicle import report: $report"
} finally {
    Remove-Item Env:GC_VEHICLE_SOURCE -ErrorAction SilentlyContinue
    Remove-Item Env:GC_REPLACE_MODELS -ErrorAction SilentlyContinue
}
