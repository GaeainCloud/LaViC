@echo off
REM ============================================================
REM  LaViC Live — Unified Startup (Double-click Launcher)
REM
REM  Starts gaeactor-cli + runtime-agent together.
REM  For custom options, run from PowerShell:
REM    powershell -ExecutionPolicy Bypass -File scripts/start-all.ps1 -ApiKey "sk-xxx"
REM ============================================================

powershell -ExecutionPolicy Bypass -File "%~dp0start-all.ps1" %*
pause
