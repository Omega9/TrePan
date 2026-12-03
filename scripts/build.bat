@echo off
REM Build TrePan (VST3 + Standalone) on Windows.
setlocal
cd /d "%~dp0.."

cmake -S . -B build -G "Visual Studio 17 2022" -A x64
if errorlevel 1 goto :fail

cmake --build build --config Release --parallel
if errorlevel 1 goto :fail

echo.
echo Done:
echo   VST3:       build\TrePan_artefacts\Release\VST3\TrePan.vst3
echo   Standalone: build\TrePan_artefacts\Release\Standalone\TrePan.exe
exit /b 0

:fail
echo Build failed.
exit /b 1
