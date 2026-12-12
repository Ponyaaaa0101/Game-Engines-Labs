@echo off
setlocal
cd /d "%~dp0"
set "godot=%~dp0..\Tools\Godot\Godot_v4.5.1-stable_win64.exe"
if not exist "%godot%" set "godot=godot.exe"
"%godot%" --headless --path "%CD%" --import
if errorlevel 1 (
    echo Open project.godot in Godot 4.5.1 and press F5.
    pause
    exit /b 1
)
start "" "%godot%" --path "%CD%"
