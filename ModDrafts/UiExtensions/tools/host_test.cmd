@echo off
rem host_test.cmd BUILDFOLDER, then: BUILDFOLDER\host_test.exe UiMerge.asi TEMP Anno1800.exe
rem MINHOOK: source tree with src and include. FFI: ffi.h folder. FFIX86: ffitarget.h folder. FFILIB: nmb_ffi.lib.
rem A build of Native\NativeModBase provides all of them below _deps and Release.
if "%MINHOOK%%FFI%%FFIX86%%FFILIB%"=="" echo Set MINHOOK, FFI, FFIX86 and FFILIB first.& exit /b 2
set "O=%~f1"
if not exist "%O%" mkdir "%O%"
call "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1
cl /nologo /O2 /MD /c /I"%~dp0..\..\..\NativeUiExtensions" /Fo"%O%\\" "%MINHOOK%\src\hook.c" "%MINHOOK%\src\buffer.c" "%MINHOOK%\src\trampoline.c" "%MINHOOK%\src\hde\hde64.c" || exit /b 1
cl /nologo /std:c++20 /O2 /MD /EHsc /utf-8 /DNOMINMAX /DWIN32_LEAN_AND_MEAN /DFFI_STATIC_BUILD /I"%~dp0..\..\..\NativeModBase" /I"%MINHOOK%\include" /I"%FFI%" /I"%FFIX86%" /I"%~dp0..\..\..\NativeUiExtensions" /Fo"%O%\\" /Fe"%O%\host_test.exe" "%~dp0host_test.cpp" "%O%\hook.obj" "%O%\buffer.obj" "%O%\trampoline.obj" "%O%\hde64.obj" "%FFILIB%" bcrypt.lib
