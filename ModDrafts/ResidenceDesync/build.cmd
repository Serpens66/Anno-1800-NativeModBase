@echo off
rem Race test module, output out\racetest.asi
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
if not exist "%~dp0out\obj" mkdir "%~dp0out\obj"
cd /d "%~dp0out\obj"
cl /nologo /W4 /O2 /MT /LD ..\..\src\racetest.c /Fe:racetest.asi || exit /b 1

copy /y racetest.asi .. >nul
