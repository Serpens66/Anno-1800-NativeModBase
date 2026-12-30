# Inselübernahme im Mehrspieler: DontTouch und RuinState

Test von `TakeoverDontTouch` und `TakeoverModuleLinks` (NativeModBase 0.18.0, NativeFixes 0.11.0) mit zwei Rechnern. Ergebnistabelle und Grenzen: `Native/Documentation/reverse-engineering/island-takeover-transformation-20261230.md`, Abschnitt „Test with two computers“.

**Ergebnis 30.12.2026 (Ubisoft, getrennte Teams):** beide Modi funktionieren, beide Rechner bleiben gleich, auch nach gemeinsamem Neuladen.

**Offen:** Beim ersten Versuch stürzte das Spiel auf dem Hauptrechner im fertigen Ladebildschirm ab, 44 Sekunden nach dem Laden, vor „Segel setzen“ und vor jeder Eroberung. Das Connect-Protokoll `overlay_log.txt` zeigt den Start von `UplayCrashReporter.exe` zwei Sekunden vor dem Prozessende. Kein anderer Chat hat das Spiel zu der Zeit angefasst. Protokolle: `out/absturz1-*.log`.

Nachgestellt mit zehn neuen Partien und einem Absturz-Mitschreiber: kein Absturz, aber einmal ein Synch-Fehler in derselben Phase. Der ist ein Fehler des unveränderten Spiels, siehe `Native/Documentation/reverse-engineering/residence-path-desync-20261230.md`. Ob der Absturz dieselbe Ursache hat, ist nicht belegt.

**Nicht getestet:** Koop im selben Team, `OwnerChangeTarget`, Mensch als alter Besitzer, KI als Eroberer, lange Partien.

## Dateien

Skripte aus `out` starten, siehe [Übersicht](../README.md). `serp_luaext.lua` fehlt im Repo. Getestet wurde mit Version 13 der LuaExtension (30.12.2026). Aus dem Repo `LuaExtension/lua/serp_luaext.lua` neben `lib.lua` kopieren. Damit im Spiel noch nicht getestet.

| Datei | Aufgabe |
| --- | --- |
| `mod/Serp_DontTouchTest` | Testmod: je Profil DontTouch oder RuinState, starker Mörser am Flaggschiff. Nutzt die GUIDs 1500009990 und 1500009991 von Serp_LuaExtTest, nie zusammen aktivieren |
| `out/bin` | getestete Dateien von NativeModBase und NativeFixes |
| `../../_shared/lab.ps1`, `../../_shared/mp.ps1` | Hauptrechner und Lenovo einrichten und zurückbauen, `mp.ps1 run <Name>` führt `tools/cmd/<Name>.lua` auf beiden aus und vergleicht |
| `uc.ps1`, `c.ps1`, `go.sh` in `../../_shared` | Klicks und Bilder auf den unsichtbaren Testdesktops |
| `tools/cmd` | `h` Hilfsfunktionen (zuerst ausführen), `pre` Inseln merken, `near`/`near2` Schiff ans Ziel setzen, `post` Vergleich nach der Eroberung, `cmp` Kurzvergleich |
| `src/crashlog.c`, `build.cmd` | Absturz-Mitschreiber (nur Test): schreibt Absturzstelle, Aufrufliste und Speicherabbild nach `Bin/Win64/scripts`. `lab.ps1` und `mp.ps1` installieren ihn mit, wenn `out/crashlog.asi` existiert |
| `src/desync.py`, `src/old2.py`, `out/desync1` | Synch-Berichte zweier Rechner vergleichen, alte Berichte durchsuchen, Berichte vom 30.12.2026. Aus `out` starten |
| `tools/cycle.sh` | wiederholt neue Partien starten und im Ladebildschirm warten |
| `out/result-all.txt`, `out/host.log`, `out/host-client.log` | Rohdaten beider Rechner |
| `out/saves` | Spielstände nach der Eroberung und nach den Reparaturen, nur mit dem Testmod und zwei Spielern |

## Hinweise zur Bedienung

- Das Bild vom Lenovo zeigt nur die oberen linken zwei Drittel. `c.ps1 click` nimmt die Koordinaten des ganzen Fensters (1578 x 844) und rechnet selbst um, `Send.ps1 click` nicht.
- Hängt der Spielstart auf dem Lenovo, weil Connect dort beendet war, hilft `Send.ps1 retry` nach etwa zwei Minuten.
- Nach `Send.ps1 windowed` am Ende `Send.ps1 restore` ausführen.
- `accountdata.a7s` schreibt das Spiel selbst neu, sie weicht nach dem Test auf beiden Rechnern ab.
