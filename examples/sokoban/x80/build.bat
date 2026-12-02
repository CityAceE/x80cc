@echo off
rem build.bat -- Sokoban for every machine x80cc builds for, with x80cc on the PATH (or the
rem environment variable X80CC naming it). The images go to out\ beside src\ and x80\.
setlocal
if "%X80CC%"=="" set X80CC=x80cc
set ROOT=%~dp0..
set SRC="%ROOT%\src\main.c" "%ROOT%\src\game-engine.c" "%ROOT%\src\level-parser.c" "%ROOT%\src\world.c" "%ROOT%\x80\x80-view.c" "%ROOT%\x80\x80-port.c"
set OPT=-O2 -w "-I%ROOT%\src" "-I%ROOT%\x80"
if not exist "%ROOT%\out" mkdir "%ROOT%\out"
set FAILED=0
call :one specialist rks
rem The magazine's Specialist: its five-colour module, and bit 4 of port C left alone.
"%X80CC%" --target=specialist -DSOKOBAN_SP_5COLOURS %OPT% -o "%ROOT%\out\sokoban_specialist-5col.rks" %SRC%
if errorlevel 1 set FAILED=1
call :one vector rom
call :one lviv lvt
call :one zx tap
call :one zx128 tap
call :one pk8000 cas
call :one korvet kdi
call :one okean com
call :one rk86 rkr
call :one rk86-16k rkr
call :one mikrosha rkm
call :one krista rkm
call :one apogey rka
call :one partner rkp
rem The MSX and the Master System, cartridges: x80cc 0.11.0 or newer.
"%X80CC%" --list-targets | findstr /b /c:"  msx " >nul
if not errorlevel 1 (
    call :one msx rom
    call :one sms sms
)
call :one cpm com
call :one test bin
if %FAILED%==1 exit /b 1
exit /b 0

:one
"%X80CC%" --target=%1 %OPT% -o "%ROOT%\out\sokoban_%1.%2" %SRC%
if errorlevel 1 set FAILED=1
exit /b 0
