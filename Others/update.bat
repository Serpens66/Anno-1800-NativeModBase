@echo off
setlocal EnableExtensions DisableDelayedExpansion
set "repo=%~dp0anno-asset-browser"
set "result=1"
if not exist "%repo%\.git\HEAD" (
    echo Lokaler Klon anno-asset-browser fehlt.
    goto end
)
pushd "%repo%" || goto end
git status --short --branch || goto finish
for /f "delims=" %%B in ('git branch --show-current') do if "%%B"=="main" goto branchok
echo Update nur auf main moeglich.
goto finish
:branchok
for /f "delims=" %%F in ('git status --porcelain -unormal') do (
    echo Lokale Aenderungen gefunden. Update abgebrochen.
    goto finish
)
for /f "delims=" %%U in ('git remote get-url origin') do if "%%U"=="https://github.com/Gosolceser1/anno-asset-browser.git" goto fetch
echo Unerwartete Quelle fuer den automatischen Build.
goto finish
:fetch
git fetch origin main || goto finish
git merge-base --is-ancestor HEAD FETCH_HEAD || (
    echo Lokale Historie weicht ab. Kein automatischer Abgleich.
    goto finish
)
git merge --ff-only FETCH_HEAD || goto finish
git log -1 --oneline || goto finish
rem Recheck even on unchanged HEAD so a failed build or benchmark can be retried.
set "launcher=%~dp0..\Documentation\tools\asset_browser.ps1"
echo [1/2] anno_research offline bauen ...
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%launcher%" --build
if errorlevel 1 (
    echo Build fehlgeschlagen. Benchmark uebersprungen.
    goto finish
)
echo [2/2] Ubisoft-Steam-Benchmark ...
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%launcher%" --research benchmark
if errorlevel 1 (
    echo Benchmark fehlgeschlagen. Ergebnisse oben pruefen.
    goto finish
)
echo Update, Build und Benchmark erfolgreich.
set "result=0"
:finish
popd
:end
if not "%result%"=="0" echo Update fehlgeschlagen.
if /i not "%~1"=="/nopause" pause
exit /b %result%
