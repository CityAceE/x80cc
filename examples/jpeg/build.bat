@echo off
rem build.bat -- the JPEG viewer, with x80cc on the PATH (or the environment variable X80CC naming
rem it) and sjasmplus beside it: view.rks for the Specialist next to this file; with x80cc 0.11.0
rem or newer also view.rom for the MSX and view.sms for the Master System.
setlocal
if "%X80CC%"=="" set X80CC=x80cc
set HERE=%~dp0
"%X80CC%" --target=specialist -O2 -o "%HERE%view.rks" "%HERE%view.c" "%HERE%picojpeg.c"
if errorlevel 1 exit /b 1
"%X80CC%" --list-targets | findstr /b /c:"  msx " >nul
if errorlevel 1 exit /b 0
"%X80CC%" --target=msx -O2 -o "%HERE%view.rom" "%HERE%view.c" "%HERE%picojpeg.c"
if errorlevel 1 exit /b 1
"%X80CC%" --target=sms -O2 -o "%HERE%view.sms" "%HERE%view.c" "%HERE%picojpeg.c"
if errorlevel 1 exit /b 1
exit /b 0
