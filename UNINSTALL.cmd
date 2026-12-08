@echo off
setlocal EnableExtensions EnableDelayedExpansion
title Drop100K - uninstall
color 0E
cd /d "%~dp0"
echo.
echo   Drop100K uninstall  -  removes mods\Drop100K.asi and mods\ViceHook.dll
echo   (Your larp folder, saves and the game folder are untouched.)
echo.
set "LARP="
if exist "%~dp0mods\Drop100K.asi" set "LARP=%~dp0"
if not defined LARP if exist "%~dp0..\mods\Drop100K.asi" set "LARP=%~dp0.."
if not defined LARP goto ask
for %%I in ("%LARP%.") do set "LARP=%%~fI"
goto remove

:ask
echo   Could not find a larp folder next to this file.
echo   Paste your larp folder (the one that contains series-x.cmd), or press Enter to quit:
set /p "LARP=  ^> "
if not defined LARP ( echo   Nothing removed. & pause & exit /b 1 )

:remove
set "LARP=!LARP:"=!"
if "!LARP:~-1!"=="\" set "LARP=!LARP:~0,-1!"
if not exist "!LARP!\mods\" ( echo   No mods\ folder in "!LARP!". Nothing to do. & pause & exit /b 0 )
echo.
if exist "!LARP!\mods\Drop100K.asi" ( del /q "!LARP!\mods\Drop100K.asi" && echo   [removed] Drop100K.asi ) else ( echo   [not found] Drop100K.asi )
if exist "!LARP!\mods\ViceHook.dll"  ( del /q "!LARP!\mods\ViceHook.dll"  && echo   [removed] ViceHook.dll  ) else ( echo   [not found] ViceHook.dll  )
if exist "!LARP!\mods\ViceHook.log"  del /q "!LARP!\mods\ViceHook.log"
echo.
echo   Done. The bank balance you already added stays in your save (it is normal money).
echo.
pause
exit /b 0
