@echo off
rem Prueft serp_luaext.dll offline gegen die Konfliktregeln von NativeModBase, fuer Ubisoft und Steam.
rem Einige Sprungziele des Hosts bleiben absichtlich offen (FORCE), sie werden hier nie ausgefuehrt.
rem Vorher build.cmd ausfuehren. Liest nur aus Native, startet das Spiel nicht.
call "%~dp0local.cmd"
call "%VCVARS%" >nul || exit /b 1
cd /d "%~dp0..\Documentation\out\luaext" || exit /b 1
set "N=..\..\..\NativeModBase"
set "B=..\enum-order\integrated"
set "D=/DWIN32_LEAN_AND_MEAN /DNOMINMAX /D_DISABLE_CONSTEXPR_MUTEX_CONSTRUCTOR /DNMB_ENUM_SOCKETS /DNMB_ENUM_TREES /DNMB_ENUM_ALLOCATIONS /DNMB_ENUM_REGION_TRIAL /DNMB_FIXED_REGION_TRIAL /DNMB_ENUM_REWARD_TRIAL /DNMB_ENUM_FESTIVAL_TRIAL /DFFI_STATIC_BUILD"
if not exist collide mkdir collide
for %%f in (enum_building_calls) do ml64 /nologo /DNMB_ENUM_REGION_TRIAL /DNMB_ENUM_FESTIVAL_TRIAL /c /Focollide\%%f.obj %N%\%%f.asm >nul || exit /b 1
cl /nologo /std:c++20 /EHsc /O1 /MD %D% /I%N% /I"..\native-hook-host\dependencies\minhook-c3fcafdc10146beb5919319d0683e44e3c30d537\include" /I"%B%\_deps\libffi-build\include" /I..\enum-order\ffi\libffi-3.4.8\src\x86 /I..\..\..\Anno1800Types\include /Focollide\ ..\..\..\LuaExtension\test\collide.cpp %N%\blueprint_hooks.cpp %N%\combat_hooks.cpp %N%\notify_hooks.cpp %N%\module_parent_hooks.cpp collide\enum_building_calls.obj "%B%\_deps\minhook-build\Release\minhook.x64.lib" "%B%\NativeModBase\Release\nmb_ffi.lib" bcrypt.lib user32.lib advapi32.lib /Fe:collide\collide.exe /link /FORCE:UNRESOLVED || exit /b 1
collide\collide.exe "%ANNO%\Bin\Win64\Anno1800.exe" ubisoft serp_luaext.dll || exit /b 1
for /d %%s in (..\native-reference\steam-*) do collide\collide.exe "%%s\Anno1800.exe" steam serp_luaext.dll || exit /b 1
