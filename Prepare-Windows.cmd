@echo off
cd /d "%~dp0"
if "%~1"=="" (
 echo Drag a Classics ISO or prepared USRDIR folder onto this file.
 pause
 exit /b 1
)
py -3 prepare-assets.py %*
pause
