@echo off
setlocal
set UE=%USERPROFILE%\Epic Games\UE_5.9
cd /d "%~dp0"
echo Malzemeler hazirlaniyor...
"%UE%\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "%~dp0GlobalCommand.uproject" -run=pythonscript -script="%~dp0Tools\CreateCombatMaterials.py" -unattended -nop4 -nosplash -stdout > "%~dp0Saved\combat-materials.log" 2>&1
echo Derleniyor...
call "%UE%\Engine\Build\BatchFiles\Build.bat" GlobalCommandEditor Win64 Development -Project="%~dp0GlobalCommand.uproject" -WaitMutex > "%~dp0Saved\combat-build.log" 2>&1
if errorlevel 1 (echo DERLEME HATASI, Saved\combat-build.log dosyasina bak & pause & exit /b 1)
echo Oyun aciliyor...
start "" "%UE%\Engine\Binaries\Win64\UnrealEditor.exe" "%~dp0GlobalCommand.uproject" -game -windowed -ResX=1600 -ResY=900 -GCAutoCombat -log
