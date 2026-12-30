@echo off
rem Crash recorder for tests, output out\crashlog.asi
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
if not exist "%~dp0out\obj" mkdir "%~dp0out\obj"
cd /d "%~dp0out\obj"
cl /nologo /W4 /O1 /MT /LD ..\..\src\crashlog.c /Fe:crashlog.asi || exit /b 1
cl /nologo /W4 /MT ..\..\src\crashtest.c || exit /b 1
.\crashtest.exe
if not %errorlevel%==7 exit /b 1
copy /y crashlog.asi .. >nul
