@echo off
setlocal EnableExtensions EnableDelayedExpansion
title Drop100K - uninstall
color 0E
cd /d "%~dp0"
echo.
echo   Drop100K uninstall  -  removes mods\Drop100K.asi and mods\ViceHook.dll
echo   (Your larp folder, saves and the game folder are untouched.)
echo.
set "LARP=%~dp0"
if not exist "!LARP!\mods\Drop100K.asi" if exist "%~dp0..\mods\Drop100K.asi" set "LARP=%~dp0.."
if not exist "!LARP!\mods\Drop100K.asi" (
  echo   Paste your larp folder (the one with series-x.cmd):
  set /p "LARP=  ^> "
)
set "LARP=!LARP:"=!"
if "!LARP:~-1!"=="\" set "LARP=!LARP:~0,-1!"
if not exist "!LARP!\mods\" ( echo   No mods\ folder in !LARP!. Nothing to do. & pause & exit /b 0 )
del /q "!LARP!\mods\Drop100K.asi" 2>nul && echo   [removed] Drop100K.asi || echo   [not found] Drop100K.asi
del /q "!LARP!\mods\ViceHook.dll"  2>nul && echo   [removed] ViceHook.dll  || echo   [not found] ViceHook.dll
del /q "!LARP!\mods\ViceHook.log"  2>nul
echo.
echo   Done. The bank balance you already added stays in your save (it is normal money).
echo.
pause
exit /b 0
