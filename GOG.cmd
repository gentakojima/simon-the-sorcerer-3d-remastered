@echo off
setlocal
call "%~dp0Play.cmd" --gog %*
exit /b %errorlevel%
