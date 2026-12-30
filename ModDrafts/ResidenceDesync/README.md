# ResidenceDesync

Nachweis des Synch-Fehlers beim Hausbau der KI, 30.12.2026. Ergebnis: [Native-Dokumentation](../../Documentation/reverse-engineering/residence-path-desync-20261230.md).

| Teil | Inhalt |
| --- | --- |
| `src/racetest.c`, `build.cmd` | Testmodul nur für Ubisoft 34203. Zählt zu frühe Abschlüsse, weitet die Lücken, enthält die Reparatur zum Ausprobieren. Nicht veröffentlichen |
| `src/pausetest.cpp` | Schreibt Pausenanfragen und Zustandswechsel mit, nur für Ubisoft 34203. Verträgt sich mit NativeModBase |
| `out/d1`, `out/d2` | Synch-Berichte beider Rechner (3 ms an der ersten, 25 ms an der zweiten Lücke) |
| `out/crash`, `out/crash2` | Aufzeichnung der beiden Abstürze |
| `tools/disa.py` | Disassembler mit Verweisen |
| `../../_shared` | Testablauf, aus `out` starten, siehe [Übersicht](../README.md) |

`race.ini` neben dem Modul: `delay1 delay2 fix slow`, wird im laufenden Spiel neu gelesen. `fix` und `slow` nicht mitten in der Partie zusammen mit `delay1` einschalten: Der erste Schritt läuft dann noch ohne Reparatur, und die Überlappung hält sich selbst am Leben.
