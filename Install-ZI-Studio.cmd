@echo off
powershell -NoProfile -File "%~dp0Install-ZI-Studio.ps1"
if errorlevel 1 pause
