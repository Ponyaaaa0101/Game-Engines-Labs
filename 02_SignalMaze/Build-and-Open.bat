@echo off
setlocal
cd /d "%~dp0"
set "EngineFolder=%ProgramFiles%\Epic Games\UE_5.8"
if not "%~1"=="" set "EngineFolder=%~1"
if not exist "%EngineFolder%\Engine\Binaries\Win64\UnrealEditor.exe" goto noengine
call "%EngineFolder%\Engine\Build\BatchFiles\Build.bat" SignalMazeEditor Win64 Development -Project="%~dp0SignalMaze.uproject" -WaitMutex
if errorlevel 1 goto builderror
start "" "%EngineFolder%\Engine\Binaries\Win64\UnrealEditor.exe" "%~dp0SignalMaze.uproject"
exit /b 0
:noengine
echo Unreal Engine 5.8 was not found at "%EngineFolder%".
echo Pass the engine folder as a parameter or open SignalMaze.uproject with Unreal Engine 5.8.
pause
exit /b 1
:builderror
echo Build failed. Read the UnrealBuildTool error above.
pause
exit /b 1