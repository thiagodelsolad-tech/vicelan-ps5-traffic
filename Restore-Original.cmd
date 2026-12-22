@echo off
set "V=%USERPROFILE%\Downloads\vodka-win64"
if not exist "%V%\mods\" set /p "V=Type the path of your VODKA folder: "
if not exist "%V%\mods\" (echo Mods folder not found. Nothing was changed. & pause & exit /b 1)
set "M=%V%\mods\ViceLAN-08A-Receiver.asi"
tasklist /fi "imagename eq vodka.exe" | find /i "vodka.exe" >nul && (echo Close the game and VODKA first. & pause & exit /b 1)
copy /y "%~dp0module\ViceLAN-08A-Receiver.asi.original" "%M%" >nul || (echo Copy failed. & pause & exit /b 1)
fc /b "%~dp0module\ViceLAN-08A-Receiver.asi.original" "%M%" >nul || (echo The copy does not match. & pause & exit /b 1)
echo Done: original ViceLAN 0.4.0 module restored.
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0VODKA-Settings.ps1" -Mode restore
pause
