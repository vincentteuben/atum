@echo off
setlocal
cd /d "%~dp0"
if exist flame.bmp del /q flame.bmp
if exist flame.bmp exit /b 1
ATUM-FLAME-win64.exe flame_logo_512x512_RGB565.bin flame.bmp --burner bootloader.nv kernel.img
if errorlevel 1 goto failed
if /i "%~1"=="--no-open" exit /b 0
start "" "%CD%\flame.bmp"
if errorlevel 1 goto failed
echo Leave a sparkle.
pause
exit /b 0
:failed
echo ATUM FLAME failed.
if /i not "%~1"=="--no-open" pause
exit /b 1
