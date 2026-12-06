@echo off
cd /d "%~dp0"
where py >nul 2>nul
if errorlevel 1 goto python
py -3 serve.py %*
goto done
:python
where python >nul 2>nul
if errorlevel 1 goto missing
python serve.py %*
goto done
:missing
echo Install Python 3 from https://www.python.org/downloads/windows/
:done
pause