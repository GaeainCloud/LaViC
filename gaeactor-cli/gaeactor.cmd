@echo off
REM gaeactor.cmd — Launcher for the gaeactor CLI wrapper
REM Usage: gaeactor status | gaeactor snapshot --recordSig xxx | ...

powershell -ExecutionPolicy Bypass -File "%~dp0gaeactor.ps1" %*
