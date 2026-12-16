@echo off
setlocal
set UE=%USERPROFILE%\Epic Games\UE_5.9
cd /d "%~dp0"
echo Derleniyor...
call "%UE%\Engine\Build\BatchFiles\Build.bat" GlobalCommandEditor Win64 Development -Project="%~dp0GlobalCommand.uproject" -WaitMutex
if errorlevel 1 (echo DERLEME HATASI & pause & exit /b 1)
echo Oyun aciliyor...
start "" "%UE%\Engine\Binaries\Win64\UnrealEditor.exe" "%~dp0GlobalCommand.uproject" -game -windowed -ResX=1600 -ResY=900 -GCAutoBattle -log
