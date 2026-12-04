@echo off
setlocal
cd /d "%~dp0"
if not "%~1"=="" set "OPENRAC_SDK=%~1"
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0build.ps1"
exit /b %errorlevel%
