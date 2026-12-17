@echo off
cd /d "%~dp0"
powershell.exe -NoProfile -ExecutionPolicy RemoteSigned -File "%~dp0Start-Miu.ps1" -NoBrowser
if errorlevel 1 (pause & exit /b 1)
start "" http://127.0.0.1:18473/
