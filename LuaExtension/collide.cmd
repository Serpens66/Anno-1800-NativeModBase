@echo off
rem Prueft serp_luaext.dll offline gegen den vollstaendigen Hook-Plan von NativeModBase, fuer Ubisoft und Steam.
rem Weitere Mod-DLLs als Parameter angeben, um sie gemeinsam zu pruefen. Vorher build.cmd ausfuehren.
setlocal
call "%~dp0local.cmd"
call "%VCVARS%" >nul || exit /b 1
if not defined UBISOFT_EXE set "UBISOFT_EXE=%ANNO%\Bin\Win64\Anno1800.exe"
rem Zuerst allein mit fester Zahl: so faellt auch eine still weggelassene Stelle auf.
call "%~dp0..\NativeModBase\collide.cmd" "%~dp0..\Documentation\out\luaext\serp_luaext.dll" --places 36 || exit /b 1
if "%~1"=="" exit /b 0
call "%~dp0..\NativeModBase\collide.cmd" "%~dp0..\Documentation\out\luaext\serp_luaext.dll" %*
