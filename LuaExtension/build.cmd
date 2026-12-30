@echo off
rem Baut die DLL nach Documentation\out\luaext und fuehrt die Offline-Tests aus. Beruehrt weder Spiel noch Mods-Ordner.
if not exist "%~dp0local.cmd" echo Zuerst local.example.cmd als local.cmd kopieren und die Pfade eintragen & exit /b 1
call "%~dp0local.cmd"
call "%VCVARS%" >nul || exit /b 1
set "S=..\..\..\LuaExtension"
if not exist "%~dp0..\Documentation\out\luaext" mkdir "%~dp0..\Documentation\out\luaext"
cd /d "%~dp0..\Documentation\out\luaext" || exit /b 1
if not exist "home\Documents\Anno 1800\log" mkdir "home\Documents\Anno 1800\log"
set "ANNO_PYTHON=%ANNO%\Bin\Win64\python35.dll"
set "PYTHONDONTWRITEBYTECODE=1"
if exist detours.txt del detours.txt
cl /nologo /W4 /WX /O2 /MT /LD /I..\..\..\NativeModBase %S%\src\luaext.c /Fe:serp_luaext.dll || exit /b 1
cl /nologo /W4 /WX /wd4152 /wd4996 /wd4191 /MT /LD %S%\test\host.c /Fe:host.dll || exit /b 1
"%LUA%" %S%\test\test.lua || exit /b 1
cd /d "%~dp0" && "%LUA%" test\example.lua || exit /b 1
cd /d "%~dp0..\LuaToolsNative" && "%LUA%" test\test.lua
