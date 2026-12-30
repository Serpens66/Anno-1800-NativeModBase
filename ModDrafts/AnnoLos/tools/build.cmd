@echo off
rem build.cmd Sight, Fleet or Order. Result in out, start it there
if "%~1"=="" exit /b 2
if not exist "%~dp0..\out" mkdir "%~dp0..\out"
call "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
cd /d "%~dp0..\out" || exit /b 1
set "host=..\..\..\NativeModBase"
set "mh=..\..\..\Documentation\out\native-hook-host\dependencies\minhook-c3fcafdc10146beb5919319d0683e44e3c30d537"
cl /nologo /std:c++20 /EHsc /MD /O2 /fp:strict /W4 /WX /DNOMINMAX /DWIN32_LEAN_AND_MEAN /I"%host%" /I"%mh%\include" /Fo:%1.obj /Fe:%1.exe ..\tools\%1.cpp bcrypt.lib /link /BASE:0x180000000
exit /b %errorlevel%
