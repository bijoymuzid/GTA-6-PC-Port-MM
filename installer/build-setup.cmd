@echo off
cd /d "%~dp0"
"C:\Program Files\Inno Setup 7\ISCC.exe" Drop100K.iss
echo SETUP_EXIT=%errorlevel%
if errorlevel 1 exit /b 1
dir ..\dist\Drop100K-Setup.exe
