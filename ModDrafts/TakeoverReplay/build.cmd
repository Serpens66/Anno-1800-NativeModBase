@echo off
rem Builds the test DLL. Touches neither the game nor the mods folder.
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
if not exist "%~dp0out" mkdir "%~dp0out"
cd /d "%~dp0out" || exit /b 1
cl /nologo /W4 /WX /O2 /MT /LD /I..\..\..\NativeModBase ..\src\probe.c /Fe:takeover_probe.dll || exit /b 1
