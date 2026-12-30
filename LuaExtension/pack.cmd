@echo off
rem Stellt den installierbaren Mod unter Documentation\out\luaext\release zusammen. Vorher build.cmd ausfuehren.
rem Beruehrt weder Spiel noch Mods-Ordner.
cd /d "%~dp0" || exit /b 1
set "OUT=..\Documentation\out\luaext"
if not exist %OUT%\serp_luaext.dll echo Zuerst build.cmd ausfuehren & exit /b 1
set "TO=%OUT%\release\Serp_LuaExtension"
if exist "%TO%" rd /s /q "%TO%"
robocopy mod "%TO%" /E /NFL /NDL /NJH /NJS /NP >nul
if errorlevel 8 exit /b 1
mkdir "%TO%\data\scripts_serp" "%TO%\NativeModBase\modules" "%TO%\docs" || exit /b 1
copy /y lua\serp_luaext.lua "%TO%\data\scripts_serp\luaext.lua" >nul || exit /b 1
rem mod.io nimmt keine Archive mit .dll an, .asi ist dasselbe Format
copy /y %OUT%\serp_luaext.dll "%TO%\NativeModBase\modules\serp_luaext.asi" >nul || exit /b 1
for %%f in (functions object-list python-functions) do copy /y docs\%%f.md "%TO%\docs\" >nul || exit /b 1
echo %TO%
set "EX=%OUT%\release\Serp_LuaExtensionExample"
if exist "%EX%" rd /s /q "%EX%"
robocopy example "%EX%" /E /NFL /NDL /NJH /NJS /NP >nul
if errorlevel 8 exit /b 1
echo %EX%
exit /b 0
