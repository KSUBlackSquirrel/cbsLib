@echo off
rem Windows launcher for install.ps1 that works without changing the
rem PowerShell execution policy. Usage:
rem     install.cmd C:\path\to\pros-project [-DryRun] [-Force]
rem or drag the PROS project folder onto this file in Explorer.
if "%~1"=="" (
    echo Usage: install.cmd ^<path to PROS project^> [-DryRun] [-Force]
    echo    or: drag your PROS project folder onto install.cmd
    pause
    exit /b 1
)
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0install.ps1" -Target %*
pause
