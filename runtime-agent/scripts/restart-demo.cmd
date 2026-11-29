@echo off
REM Double-click shortcut: kills port 8097, then starts air-strike demo
powershell -ExecutionPolicy Bypass -File "%~dp0restart-demo.ps1" %*
