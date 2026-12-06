@echo off
cd /d "%~dp0"
start "" "%~dp0..\Tools\Godot\Godot_v4.5.1-stable_win64.exe" --path "%CD%"
