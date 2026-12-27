@echo off
setlocal
cd /d "%~dp0"
python render.py %*
exit /b %errorlevel%
