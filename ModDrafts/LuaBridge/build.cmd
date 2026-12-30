@echo off
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
if not exist "%~dp0out" mkdir "%~dp0out"
cd /d "%~dp0out" || exit /b 1
cl /nologo /W4 /WX /O2 /MT /LD ..\src\luabridge.c /Fe:luabridge.dll || exit /b 1
copy /y luabridge.dll ..\Serp_LuaBridgeTest\bin\ >nul
