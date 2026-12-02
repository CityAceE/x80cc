@echo off
rem build.bat -- "Almazy" for every machine, with x80cc on the PATH (or the environment variable
rem X80CC naming it) and sjasmplus beside it. The images go to out\ next to this file.
setlocal
if "%X80CC%"=="" set X80CC=x80cc
set HERE=%~dp0
set OUT=%HERE%out
if not exist "%OUT%" mkdir "%OUT%"
set OPT=-O2 -fexec-charset=UTF-8
set GAME="%HERE%main.c" "%HERE%game.c" "%HERE%caves.c" "%HERE%tiles.c" "%HERE%bot.c"
set FRAMES=%GAME% "%HERE%frames.c"
set FAILED=0

"%X80CC%" --target=specialist %OPT% -o "%OUT%\almazy_specialist.rks" %GAME% "%HERE%sound.c" "%HERE%mx2.c" "%HERE%beeper.asm"
if errorlevel 1 set FAILED=1
"%X80CC%" --target=vector %OPT% -o "%OUT%\almazy_vector.rom" %GAME% "%HERE%vector.c"
if errorlevel 1 set FAILED=1
"%X80CC%" --target=lviv %OPT% -o "%OUT%\almazy_lviv.lvt" %GAME% "%HERE%sound.c" "%HERE%lviv.c" "%HERE%beeper_lviv.asm"
if errorlevel 1 set FAILED=1
call :one zx tap
call :one zx128 tap
call :one pk8000 cas
call :one korvet kdi
call :one okean com
call :one rk86 rkr
call :one mikrosha rkm
call :one krista rkm
call :one apogey rka
"%X80CC%" --target=partner --org=0x100 %OPT% -o "%OUT%\almazy_partner.rkp" %FRAMES%
if errorlevel 1 set FAILED=1
rem The MSX and the Master System, cartridges: x80cc 0.11.0 or newer.
"%X80CC%" --list-targets | findstr /b /c:"  msx " >nul
if not errorlevel 1 (
    call :one msx rom
    call :one sms sms
)
call :one cpm com
if %FAILED%==1 exit /b 1
exit /b 0

:one
"%X80CC%" --target=%1 %OPT% -o "%OUT%\almazy_%1.%2" %FRAMES%
if errorlevel 1 set FAILED=1
exit /b 0
