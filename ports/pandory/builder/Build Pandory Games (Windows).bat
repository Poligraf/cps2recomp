@echo off
rem Builds the Pandory DX games whose ROM sets are in a folder (choose it, or drop the folder on this file).
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0builder\windows.ps1" %*
echo.
pause
