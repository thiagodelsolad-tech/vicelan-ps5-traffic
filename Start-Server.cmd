@echo off
cd /d "%~dp0"
start "" "%~dp0ViceLAN-PS5-Traffic-Server.exe"
start "CPU limit" /min powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0Limit-CPU.ps1"
