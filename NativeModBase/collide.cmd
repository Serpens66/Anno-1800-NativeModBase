@echo off
rem Builds tests\collisions.cpp and checks native modules against the complete host plan, see docs\collisions.md.
rem Usage: collide.cmd [module.dll ...] [--places N] [--probe RVA ...]
rem Set UBISOFT_EXE and/or STEAM_EXE before. The game is never started. cmake must be in the PATH.
rem Optional: NMB_OUT for the build folder, NMB_CMAKE_ARGS for the first configuration.
setlocal
if not defined UBISOFT_EXE if not defined STEAM_EXE echo Set UBISOFT_EXE or STEAM_EXE to an audited Anno1800.exe & exit /b 2
if not defined NMB_OUT set "NMB_OUT=%~dp0..\Documentation\out\collisions"
if not exist "%NMB_OUT%\CMakeCache.txt" cmake -S "%~dp0." -B "%NMB_OUT%" -A x64 %NMB_CMAKE_ARGS% || exit /b 1
cmake --build "%NMB_OUT%" --config Release --target NmbCollisionTests -- /v:quiet /nologo || exit /b 1
set "FAILED="
if defined UBISOFT_EXE "%NMB_OUT%\Release\NmbCollisionTests.exe" "%UBISOFT_EXE%" %* || set "FAILED=1"
if defined STEAM_EXE "%NMB_OUT%\Release\NmbCollisionTests.exe" "%STEAM_EXE%" %* || set "FAILED=1"
if defined FAILED exit /b 1
exit /b 0
