@echo off
setlocal

echo ==========================================
echo   Compilation SPX90_DSP Windows (v2.1.0)
echo ==========================================

cmake -B build_win -G "Visual Studio 17 2022" -A x64
if %errorlevel% neq 0 exit /b %errorlevel%

cmake --build build_win --config Release --parallel
if %errorlevel% neq 0 exit /b %errorlevel%

echo ==========================================
echo   SUCCES ! Artefacts generes :
echo ==========================================
dir /s /b build_win\SPX90_DSP_artefacts\Release\VST3\SPX90_DSP.vst3
dir /s /b build_win\SPX90_DSP_artefacts\Release\Standalone\SPX90_DSP.exe
pause
