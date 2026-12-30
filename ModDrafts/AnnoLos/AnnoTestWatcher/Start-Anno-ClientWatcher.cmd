@echo off
setlocal
set "errlog=%~dp0watcher-error-%RANDOM%-%RANDOM%.log"
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -ExecutionPolicy RemoteSigned -File "%~dp0Watch.ps1" 2>"%errlog%"
set "result=%errorlevel%"
if not "%result%"=="0" (
    echo [%date% %time%] Watcher exit code %result% >>"%errlog%"
    type "%errlog%"
    echo Error log: "%errlog%"
    pause
)
if exist "%errlog%" for %%F in ("%errlog%") do if %%~zF EQU 0 del /q "%errlog%"
exit /b %result%
