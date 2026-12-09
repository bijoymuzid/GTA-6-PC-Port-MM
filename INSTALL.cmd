@echo off
setlocal EnableExtensions EnableDelayedExpansion
title Drop100K - GTA VI money mod installer (larp-amd)
color 0A
cd /d "%~dp0"

echo.
echo   ============================================================
echo       Drop100K 2.1  -  GTA VI PC port money mod installer (made by Bijoy)
echo   ============================================================
echo    Press F8 in story mode  =  menu (Items, Vehicles, BuckMe)  /  F7 = fix a frozen account
echo.
echo    Game   : GTA VI  Xbox Series build 1.0.2.1  (PE 6AF783D4)
echo    Port   : larp-amd 4.6.1   (folder with series-x.cmd)
echo    Needs  : ViceHook 0.3.2  (included)
echo   ------------------------------------------------------------
echo    The game folder is NEVER modified. 2 files go into
echo    your larp folder's mods\ folder. Uninstall = UNINSTALL.cmd
echo   =============================================================
echo.

if not exist "%~dp0dist\Drop100K.asi"   ( echo [ERROR] dist\Drop100K.asi missing. Extract the whole ZIP first. & pause & exit /b 1 )
if not exist "%~dp0dist\ViceHook.dll"   ( echo [ERROR] dist\ViceHook.dll missing. Extract the whole ZIP first. & pause & exit /b 1 )

set "LARP="
rem ---- auto-detect: larp folder = the one with series-x.cmd + bin\larp.exe ------------------------------
if exist "%~dp0series-x.cmd"              set "LARP=%~dp0"
if not defined LARP if exist "%~dp0..\series-x.cmd"       set "LARP=%~dp0.."
if not defined LARP if exist "%USERPROFILE%\Desktop\series-x.cmd" call :desk "%USERPROFILE%\Desktop"

if defined LARP (
  for %%I in ("%LARP%.") do set "LARP=%%~fI"
  echo   Found a larp folder:  !LARP!
  echo   Install there?  [Y = yes / N = pick another]
  set /p ASK=  ^> 
  if /i "!ASK!"=="n" ( set "LARP=" ) else ( set "OK=1" )
)

if not defined LARP if not defined OK (
  echo.
  echo   Paste your larp folder below - the folder that contains series-x.cmd
  echo   Example:  D:\New folder\New folder
  echo   (or type SKIP to just extract the files to a mods\ folder on the Desktop)
  echo.
  set /p "LARP=  larp folder ^> "
)

if /i "!LARP!"=="SKIP" (
  set "DEST=%USERPROFILE%\Desktop\Drop100K-mods\"
  echo.
  echo   Extracting to  !DEST!  - copy both files into your layer's mods\ folder yourself.
) else (
  set "LARP=!LARP:"=!"
  if "!LARP:~-1!"=="\" set "LARP=!LARP:~0,-1!"
  if not exist "!LARP!\bin\larp.exe" (
    echo.
    echo   [WARNING] !LARP!\bin\larp.exe was not found.
    echo   This does not look like a larp folder. Install anyway? [y/N]
    set /p ASK2=  ^> 
    if not "!ASK2!"=="y" if not "!ASK2!"=="Y" ( echo   Aborted. Nothing was changed. & pause & exit /b 1 )
  )
  if exist "!LARP!\mods\Drop100K.asi" (
    echo.
    echo   An older Drop100K.asi is already in !LARP!\mods\. Replace it? [Y/n]
    set /p ASK3=  ^> 
    if /i "!ASK3!"=="n" ( echo   Aborted. Nothing was changed. & pause & exit /b 1 )
  )
  set "DEST=!LARP!\mods\"
)

echo.
echo   Installing to:  !DEST!
if not exist "!DEST!" mkdir "!DEST!"
copy /y "%~dp0dist\Drop100K.asi" "!DEST!Drop100K.asi" >nul || ( echo [ERROR] copy failed - is the game running? Close it and retry. & pause & exit /b 1 )
copy /y "%~dp0dist\ViceHook.dll"  "!DEST!ViceHook.dll"  >nul || ( echo [ERROR] copy failed. & pause & exit /b 1 )

echo   [OK] Drop100K.asi
echo   [OK] ViceHook.dll
echo.
echo   ------------------------------------------------------------
echo    DONE.  Start the game with series-x.cmd as always, load a
echo    story save and press  F8.
echo.
echo    Check !DEST!ViceHook.log  for  "Drop100K: 11/11 signatures ok".
echo   Kill switch:  set LARP_NO_MODS=1   before series-x.cmd
echo   Uninstall   :  UNINSTALL.cmd
echo   ------------------------------------------------------------
echo.
dir /b "!DEST!"
echo.
pause
exit /b 0

:desk
if exist "%~1\series-x.cmd" ( set "LARP=%~1\" ) else ( for /d %%D in ("%~1\*") do if exist "%%~D\series-x.cmd" set "LARP=%%~D\" )
goto :eof
