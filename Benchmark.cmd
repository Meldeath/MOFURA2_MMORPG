@echo off
setlocal
cd /d "%~dp0"
powershell.exe -NoProfile -File "%~dp0Tools\Benchmark.ps1" %*
set "result=%errorlevel%"
if "%~1"=="" pause
exit /b %result%
