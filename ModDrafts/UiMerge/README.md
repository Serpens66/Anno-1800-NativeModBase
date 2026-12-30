# UiMerge – UI-Änderungen mehrerer Mods zusammenführen

Stand 30.12.2026: Das Modul ist fertig gebaut, offline geprüft und auf Ubisoft 34203 im Einzelspieler (0.2.0) und im Mehrspieler auf zwei Rechnern (0.2.1) getestet. Es ist nicht installiert.

## Was es tut

Der Modloader patcht nur XML. Oberflächen-Dateien unter `data/ui/studio/generated` ersetzt er als Ganzes, also gewinnt bisher die zuletzt geladene Mod allein. Dieses Modul vergleicht jede Mod-Datei mit dem Original aus den Spielarchiven und führt die Änderungen zusammen. Andere Mods müssen dafür nichts ändern.

1. Während der Modloader die Dateien der aktiven Mods auflistet, merkt sich das Modul alle Mods mit UI-Dateien in Ladereihenfolge.
2. Diese Mod lädt zuletzt (`LoadAfterIds: *`, ModID am Ende des Alphabets). Kurz bevor der Loader ihre Dateien auflistet, legt das Modul die Ergebnisse in ihren eigenen Ordner. Der Loader behandelt sie wie gewöhnliche Mod-Dateien.
3. Das gemeinsame Log aller nativen Mods, `Bin/Win64/NativeModBase/host.log`, nennt bei jedem Start jede zusammengeführte Datei, jeden Konflikt und Dateien mit doppelten Kennungen (Zeilen mit `serp.uimerge:`). Eine eigene Log- oder Berichtsdatei gibt es nicht.

Das Modul hält den Spielstart nie an. Bei einem Fehler schreibt es ins Log und lässt die Dateien der Mods, wie sie sind.

Haben sich die Mods nicht geändert, bleiben die Ergebnisse des letzten Starts stehen. Nach einer Änderung dauert der Start einmalig etwa 3 bis 4 Sekunden länger, weil alle UI-Dateien des Spiels verglichen werden.

## Regeln

- Ändert nur eine Mod etwas, gilt ihre Änderung. Ändern zwei Mods dasselbe Feld verschieden, gilt die später geladene, und das Log nennt es als Konflikt.
- Elemente und Animationen werden über ihre GUID erkannt, Datenverknüpfungen über ihren Inhalt. Neue Verknüpfungen beider Mods bekommen neue Nummern.
- Vektorpfade und andere Listen ohne Schlüssel gelten als ein Wert.

## Grenzen

- Benötigt einen ASI Loader und NativeModBase 0.14.0 oder neuer. Unterstützt sind genau die beiden bekannten Programmdateien (Ubisoft 34203, Steam 34201).
- ZIP-Mods werden gemeldet, aber nicht zusammengeführt. Ihre Dateien gehen im Ergebnis verloren, wenn andere Mods dieselbe Datei ändern.
- Bringen zwei Mods dieselbe neue Datei mit, gibt es kein Original zum Vergleich. Die letzte gewinnt.
- Beruht eine Mod auf dem Original einer älteren Spielversion, gelten die Unterschiede zur heutigen Version als ihre Änderungen.
- Bringt eine Mod eine neue Datei mit, deren innere Kennungen aus einer Originaldatei kopiert sind, kann der Spielstart endlos hängen. Das liegt an der Mod und passiert auch ohne dieses Modul. Das Modul warnt davor im `host.log`, bei jedem Start und bevor das Spiel die Dateien lädt. Es verhindert das Hängen nicht. ZIP-Mods und später geladene Mods prüft es nicht.
- Das Ergebnis ist mechanisch richtig, muss aber nicht gut aussehen. Zwei Mods können Elemente an dieselbe Stelle setzen.
- Multiplayer: Gleiche Mods ergeben gleiche Dateien. Zwei Rechner mit denselben Mods konnten zusammen spielen, siehe unten. Was bei unterschiedlichen Mods passiert, ist nicht getestet.

## Geprüft

| Prüfung | Ergebnis |
| --- | --- |
| Alle 6870 UI-Dateien des Spiels lesen und schreiben | bytegleich, auch mit neu berechneten Nummern |
| Archivleser gegen anno-toolbox | alle 6870 Dateien gleich |
| C++ gegen Python: zufällige Änderungen von zwei und drei Mods an 4440 Szenen und Widgets, dazu gezielte Konflikte und die Scroll-Mod | 13318 Fälle bytegleich, gleiche Konflikte |
| Warnung vor doppelten Kennungen | Kopie einer Originaldatei gemeldet, auch mit den echten Archiven. Keine Meldung bei der Scroll-Mod und bei ersetzten Originalen |
| Szenen mit Wortnamen wie `pausemenuscene` (303 Dateien, von 0.1.0 übergangen) | werden zusammengeführt |
| Beschädigte und abgeschnittene Dateien | kein Absturz, Stichprobe auch mit Adressprüfer |
| Modul mit nachgebauten Mod-Objekten | Zusammenführen, Wiederverwenden, Reparieren, Entfernen, ZIP, zu spät geladene Mod |
| Hook über den echten NativeModBase-Code | wird in beiden Programmdateien gesetzt und ruft das Modul auf |

Im Spiel am 30.12.2026 (Ubisoft 34203, Einzelspieler, NativeModBase 0.15.0). Mit 0.1.0:

- Die Mod wurde zuletzt geladen, der Hook lief im ersten Loader-Durchlauf. Nach der Installation war ein Neustart nötig, NativeModBase weist im Spiel darauf hin.
- Zwei Mods änderten dieselbe Baumenü-Datei: Eine verschob die Reiterleiste, die andere fügte das Scrollen ein. Das Ergebnis war bytegleich mit der Python-Vorlage, ohne Konflikt, und beide Änderungen waren im Spiel sichtbar.
- Ein weiterer Start ließ die unveränderte Datei stehen. Nach dem Entfernen einer der Mods wurde die zusammengeführte Datei gelöscht.

Mit 0.2.0, bis zum Hauptmenü ohne Spielstand (`tools/lab.ps1`, Testmods aus `tools/gametest.py`):

- Zwei Mods änderten `titlescene`, eine verkleinerte den Startbildschirm, die andere verschob ihn. Ohne UI Merge wirkte nur die zweite, mit UI Merge beide, siehe `out/ingame-scene-merge.jpg`.
- Eine unbenutzte Kopie einer Originaldatei löste die Warnung aus, das Spiel startete normal.
- Eine im Baumenü benutzte Kopie hängte den Start auf. Warnung und zusammengeführte Szene standen da schon im Log.

Neu in 0.2.1:

- Die eigene Datei `UI-Merge.txt` entfällt, alles steht im `host.log`.
- Behoben: Brachte eine Mod neue Verknüpfungen mit und änderte danach eine dritte Mod dieselbe Datei, schlug das Zusammenführen fehl und nur die letzte Mod wirkte. Die Zufallstests prüfen jetzt auch drei Mods.

Mit 0.2.1 im Mehrspieler, zwei Rechner mit denselben Mods, getrennte Teams, zwei neue Partien von je wenigen Minuten:

- Drei Mods änderten dieselbe Baumenü-Datei, zwei davon denselben Wert. Die zusammengeführte Datei war auf beiden Rechnern bytegleich und entsprach dem Python-Ergebnis. Beide `host.log` meldeten den Konflikt, die zuletzt geladene Mod gewann.
- Beitritt ohne Mod-Hinweis. In beiden Logs standen dieselben drei `Final checksum`-Werte, kein Desync.
- Das Baumenü ließ sich auf beiden Rechnern mit 11 Reitern blättern, siehe `out/ingame-mp-scroll.jpg`. Ein Haus wurde nur auf dem zweiten Rechner gebaut.

Offen: Steam, unterschiedliche Mods der Mitspieler, Laden eines Mehrspieler-Spielstands, längere Partien.

## Aufbau

- `native/`: `phx.h` liest und schreibt Phoenix-Dateien, `merge.h` enthält die Regeln, `guids.h` sucht doppelte Kennungen, `rda.h` liest die Spielarchive, `overlay.h` den Ablauf, `module.cpp` die Anbindung. `phoenix_table.h` ist erzeugt, die Formatbeschreibung stammt aus anno-toolbox (MIT, siehe `LICENSE-anno-toolbox.txt`).
- `tools/uimerge.py`: dieselben Regeln in Python, als lesbare Vorlage und Gegenprobe.
- `out/mod/zz UI Merge`: gebaute Mod für den Spieltest. Im Repo liegt sie samt Quellcode unter [UI Merge (Serp)](<../../../Anno-1800-Mods/WorkInProgress-Mods/UI Merge (Serp)>). Änderungen hier dorthin übernehmen.
- Nativer Befund: [UI-Dateien im Loader-Durchlauf](../../Documentation/reverse-engineering/modloader-ui-files-20261230.md).

## Bauen und prüfen

Bauen im Ordner `native`, `cmake` aus den Visual Studio Build Tools:

    cmake -S . -B <Bau> -G "Visual Studio 17 2022" -A x64
    cmake --build <Bau> --config Release --parallel
    cmake --install <Bau> --config Release --component Mod --prefix ../out/mod

Prüfen im Ordner von anno-toolbox mit `.venv\Scripts\python.exe -B`, `<tools>` ist `Native/ModDrafts/UiMerge/tools`:

    <tools>/packs.py ui.pkl ui.pack                        UI-Dateien des Spiels einsammeln
    <tools>/table.py ui.pkl <native>/phoenix_table.h       nur nach einer neuen toolbox-Version
    <tools>/check.py ui.pkl 7 0/4 faelle                   zufällige Fälle, Teile 0/4 bis 3/4 parallel
    <tools>/cases.py ui.pkl <ModDrafts> faelle             gezielte Konflikte
    <tools>/mini.py spiel                                  kleiner Spielordner für module_test

    uimerge_test roundtrip ui.pack
    uimerge_test cases faelle
    uimerge_test rda <Spiel>/maindata ui.pack
    uimerge_test mods <Spiel>/maindata <Temp> <Mod-Ordner>...   ganzer Ablauf mit echten Archiven, meldet auch doppelte Kennungen
    spiel/Bin/Win64/module_test UiMerge.asi <Temp> <ModDrafts> <Ubisoft-EXE> <Steam-EXE>

`tools/host_test.cmd` baut die Prüfung mit dem echten Hook-Code von NativeModBase. Die nötigen Pfade stehen am Anfang der Datei.
