@echo off
setlocal
set "launcher=%~dp0mods\steam.py"
if exist "%~dp0runtime\python.exe" goto portable
where py.exe >nul 2>nul
if not errorlevel 1 goto python_launcher
where python.exe >nul 2>nul
if errorlevel 1 goto missing
python.exe -X utf8 -B "%launcher%" %*
goto result

:python_launcher
py.exe -3 -X utf8 -B "%launcher%" %*
goto result

:portable
"%~dp0runtime\python.exe" -X utf8 -B "%launcher%" %*
goto result

:missing
echo Install Python 3.10 or later from python.org and try again.
if not defined SIMON_NO_PAUSE pause
exit /b 1

:result
set "status=%errorlevel%"
if not "%status%"=="0" if not defined SIMON_NO_PAUSE pause
exit /b %status%
