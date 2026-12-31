# Lokale Testpakete für NativeEnumExtensions

Die [Installationsanleitung](trial-readme.md) gehört zum Modul. Die zwei ZIPs bleiben lokal unter `out`. Weder Spielstände noch Testmods noch der ASI-Loader sind enthalten. NativeModBase lässt sich einzeln bauen, testen und installieren.

## Getrennter Release-Bau

Vom Stamm des Native-Repositorys mit PowerShell, CMake, Visual Studio 2022 x64 und Python ausführen. Für jeden Lauf ein neues Arbeitsverzeichnis verwenden. Die Variablen `$ffi` und `$mh` bezeichnen die lokalen libffi- und MinHook-Quellordner in den vom Host verwendeten Versionen. `$ubi` und `$steam` sind die lokalen Originaldateien von Ubisoft 34203 und Steam 34201. `$py` ist der absolute Pfad zu Python. Nur mit geprüften Quellen arbeiten. Der Host stammt aus dem angegebenen Commit, das Modul und die Dokumentation aus der aktuellen Arbeitskopie. Abweichungen vorab prüfen.

```powershell
$ErrorActionPreference = 'Stop'
function Invoke-TrialStep {
    param([string]$Tool, [string[]]$Arguments)
    & $Tool @Arguments
    if ($LASTEXITCODE -ne 0) { throw "$Tool failed ($LASTEXITCODE)" }
}
$lab = 'ModDrafts/EnumLab'
$p = Join-Path (Get-Location) "$lab/out/trial-build"
New-Item -ItemType Directory -Path $p | Out-Null
Invoke-TrialStep git @('archive','-o',"$p/host.zip",'HEAD','NativeModBase')
Expand-Archive "$p/host.zip" "$p/alone"
$common = @('-G','Visual Studio 17 2022','-A','x64','-DBUILD_TESTING=ON')
$local = @('-DFETCHCONTENT_FULLY_DISCONNECTED=ON',
    "-DFETCHCONTENT_SOURCE_DIR_LIBFFI=$ffi","-DFETCHCONTENT_SOURCE_DIR_MINHOOK=$mh",
    "-DNMB_UBISOFT_EXE=$ubi","-DNMB_STEAM_EXE=$steam","-DPython3_EXECUTABLE=$py")
Invoke-TrialStep cmake (@('-S',"$p/alone/NativeModBase",'-B',"$p/h") + $common + $local)
Invoke-TrialStep cmake @('--build',"$p/h",'--config','Release','--parallel','3')
Invoke-TrialStep ctest @('--test-dir',"$p/h",'-C','Release','--output-on-failure','--no-tests=error')
Invoke-TrialStep cmake @('--install',"$p/h",'--config','Release','--component','NativeMods','--prefix',"$p/host")
$sdk = (Resolve-Path "$p/host/sdk/NativeModBase").Path
Invoke-TrialStep cmake (@('-S','NativeEnumExtensions','-B',"$p/e","-DNATIVE_MOD_BASE_SDK=$sdk") + $common)
Invoke-TrialStep cmake @('--build',"$p/e",'--config','Release','--parallel','3')
Invoke-TrialStep ctest @('--test-dir',"$p/e",'-C','Release','--output-on-failure','--no-tests=error')
foreach ($name in 'TrialA','TrialB') {
    Invoke-TrialStep $py @('-B',"$lab/tools/trial_package.py","$p/host","$p/h","$p/e",$name)
}
foreach ($file in 'NativeModBase.zip','NativeEnumExtensions.zip','SHA256SUMS.txt') {
    if ((Get-FileHash "$lab/out/TrialA/$file").Hash -ne (Get-FileHash "$lab/out/TrialB/$file").Hash) {
        throw "Different package contents in $file"
    }
}
```

Der Paketbau prüft die SDK-Zuordnung, die installierten Host-Dateien gegen Manifest und Quellen sowie den Moduldeskriptor. Jeder ZIP-Eintrag wird erneut gelesen und byteweise verglichen. Identische Eingabedateien ergeben identische Archive. Ein erneuter Compilerlauf kann andere Binärdateien erzeugen. Das Skript bestätigt keine Herkunft fremder Builds und ersetzt weder CTest noch den integrierten [Regressionstest](tools/offline_suite.py) oder die [Spielprüfung](../../NativeEnumExtensions/trial-checks.md).
