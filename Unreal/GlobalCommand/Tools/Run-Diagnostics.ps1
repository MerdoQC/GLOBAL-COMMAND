param(
  [string]$UE = "$env:USERPROFILE\Epic Games\UE_5.9",
  [int]$WaitSeconds = 40,
  [string[]]$Modes = @('Sea:17','Sea:18:tests'),
  [switch]$SkipBuild
)
$ErrorActionPreference = 'Continue'
Add-Type -AssemblyName System.Windows.Forms, System.Drawing
$proj   = Split-Path -Parent $PSScriptRoot
$uproj  = Join-Path $proj 'GlobalCommand.uproject'
$cmd    = Join-Path $UE 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
$editor = Join-Path $UE 'Engine\Binaries\Win64\UnrealEditor.exe'
$build  = Join-Path $UE 'Engine\Build\BatchFiles\Build.bat'
foreach($p in @($uproj,$cmd,$editor,$build)){ if(-not (Test-Path $p)){ Write-Host "MISSING: $p" -ForegroundColor Red; return } }
if(Get-Process UnrealEditor -ErrorAction SilentlyContinue){ Write-Host "Close the Unreal editor first." -ForegroundColor Red; return }
$stamp = Get-Date -Format 'yyyyMMdd_HHmmss'
$out   = Join-Path $env:USERPROFILE "gc-diagnostics-$stamp"
New-Item -ItemType Directory -Force $out | Out-Null
function Step($t){ Write-Host "`n=== $t ===" -ForegroundColor Cyan }

Step '1/5 Backup Content'
$bk = Join-Path $env:USERPROFILE "GC_Content_Backup_$stamp"
foreach($d in 'Vehicles','Exhibition'){
  $src = Join-Path $proj "Content\$d"
  if(Test-Path $src){ Copy-Item $src (Join-Path $bk $d) -Recurse -Force; Write-Host "backed up $d" }
}
Step '2/5 CPU access + inspect'
foreach($s in @('EnableCpuAccess.py')){
  & $cmd $uproj -run=pythonscript -script="$(Join-Path $PSScriptRoot $s)" -unattended -nop4 -nosplash -stdout -FullStdOutLogOutput 2>&1 |
    Tee-Object -FilePath (Join-Path $out "$s.log") | Select-String 'GC:|GC-INSPECT|GC-MAT' | ForEach-Object { $_.Line }
}
Step '3/5 Build'
if(-not $SkipBuild){
  & $build GlobalCommandEditor Win64 Development "-Project=$uproj" -WaitMutex 2>&1 | Tee-Object -FilePath (Join-Path $out 'build.log') | Select-Object -Last 8
  if($LASTEXITCODE -ne 0){ Write-Host "BUILD FAILED, see build.log" -ForegroundColor Red }
}
Step '4/5 Play arenas'
foreach($spec in $Modes){
  $parts = $spec.Split(':'); $m = $parts[0]; $veh = $parts[1]; $tests = ($parts.Count -gt 2)
  $tag = $spec.Replace(':','_')
  Write-Host "arena: $spec"
  $log = Join-Path $out "game-$tag.log"
  $gameArgs = @($uproj,'-game','-windowed','-ResX=1280','-ResY=720','-WinX=0','-WinY=0',"-GCAutoArena=$m","-GCAutoVehicle=$veh",'-log',"-abslog=$log",'-nosplash')
  if($tests){ $gameArgs += '-GCAutoTests' }
  $p = Start-Process $editor -ArgumentList $gameArgs -PassThru
  Start-Sleep -Seconds $(if($tests){150}else{$WaitSeconds})
  foreach($i in 1,2){
    $bmp = New-Object System.Drawing.Bitmap 1280,720
    $g = [System.Drawing.Graphics]::FromImage($bmp)
    $g.CopyFromScreen(0,0,0,0,$bmp.Size)
    $bmp.Save((Join-Path $out "shot-$tag-$i.png")); $g.Dispose(); $bmp.Dispose()
    Start-Sleep -Seconds 8
  }
  if(-not $p.HasExited){ Stop-Process -Id $p.Id -Force }
  Start-Sleep -Seconds 3
}
Step '5/5 Package'
Get-ChildItem (Join-Path $proj 'Saved\Screenshots') -Recurse -Filter *.png -ErrorAction SilentlyContinue | Where-Object { $_.LastWriteTime -gt (Get-Date).AddMinutes(-30) } | Copy-Item -Destination $out -Force
Get-CimInstance Win32_VideoController | Select-Object Name,DriverVersion | Out-String | Set-Content (Join-Path $out 'gpu.txt')
git -C $proj status --short | Set-Content (Join-Path $out 'git-status.txt')
Get-ChildItem $out -Filter 'game-*.log' | ForEach-Object {
  Select-String -Path $_.FullName -Pattern 'GC:|GC-INSPECT|GC-MAT|ProfileGPU|Warning: .*(mesh|Material|Shader|Directional)|Error:|SM_|LogRHI|Unaccounted|Total GPU' |
    Select-Object -First 400 | ForEach-Object Line | Set-Content ($_.FullName -replace '\.log$','-filtered.txt')
}
$zip = "$out.zip"
Compress-Archive -Path "$out\*" -DestinationPath $zip -Force
Write-Host "`nDONE. Send me this file: $zip" -ForegroundColor Green