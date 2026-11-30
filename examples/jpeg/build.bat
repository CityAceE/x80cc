@echo off
rem build.bat -- the JPEG viewer for the Specialist, with x80cc on the PATH (or the environment
rem variable X80CC naming it) and sjasmplus beside it. The image is view.rks next to this file.
setlocal
if "%X80CC%"=="" set X80CC=x80cc
set HERE=%~dp0
"%X80CC%" --target=specialist -O2 -o "%HERE%view.rks" "%HERE%view.c" "%HERE%picojpeg.c"
if errorlevel 1 exit /b 1
exit /b 0
