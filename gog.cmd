@echo off
setlocal
call "%~dp0steam.cmd" --gog %*
exit /b %errorlevel%
