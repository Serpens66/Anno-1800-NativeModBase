# TakeoverReplay: Nimmt die KI nachgemeldete Gebäude an?

Lokaler Einzelspieler-Test für die Ubisoft-Version 34203. Kein Mod zum Weitergeben. Vorbereitung für `DontTouch` in NativeFixes.

**Ergebnis 30.12.2026 (Ubisoft, Einzelspieler):** Ja, die KI nimmt nachgemeldete Gebäude an, auch nach einer echten Übernahme und nach Speichern und Laden. Danach reißt sie aber überzählige Betriebe ab, auch auf ihrer eigenen Hauptinsel. Ohne Nachmeldung passierte das nicht.

## Frage

Wechselt ein Gebäude nur den Besitzer, erfährt die Bau-KI nichts davon. Vanilla meldet Gebäude sonst beim Bauen über `0xD155F0`. Der Test ruft diese Funktion nachträglich auf und liest danach in den Daten der KI, ob das Gebäude in ihrem Inselmodell steht.

Hintergrund und Adressen: `Native/Documentation/reverse-engineering/island-takeover-transformation-20261230.md`

## Aufbau

| Datei | Aufgabe |
| --- | --- |
| `src/probe.c` | Test-DLL ohne Hooks und Patches. Liest das KI-Modell und ruft Meldung, Besitzerwechsel und Übernahme auf |
| `build.cmd` | baut `out/takeover_probe.dll`, danach nach `mod/.../bin` kopieren |
| `mod/Serp_TakeoverReplayTest` | Testmod. Enthält Kopien der LuaExtension und setzt `OwnerChangeTarget` auf das Gebäude selbst (Liste aus KeepOnTakeover) |
| `../../_shared/lab.ps1` | `setup`, `run -n <Skript>`, `restore` |
| `../../_shared/uc.ps1` | Connect und Anno auf einem unsichtbaren Desktop |
| `tools/cmd/*.lua` | die Testschritte |

Skripte aus `out` starten, siehe [Übersicht](../README.md). `build.cmd` nimmt `out/luaext_snapshot.c`, eine lokale Kopie von `LuaExtension/src/luaext.c` vom 30.12.2026 (Version 13), sonst die aktuelle Datei. Test-DLL und `serp_luaext.lua` müssen dieselbe Version haben. `serp_luaext.lua` fehlt im Repo. Getestet wurde mit Version 13 der LuaExtension (30.12.2026). Aus dem Repo `LuaExtension/lua/serp_luaext.lua` neben `lib.lua` kopieren. Damit im Spiel noch nicht getestet. Die Trigger nutzen die GUIDs 1500009990 und 1500009991 von Serp_LuaExtTest. Beide Mods nie zusammen aktivieren.

## Ablauf

1. Neues freies Spiel mit KI-Mitspielern und aufgedeckter Karte. `state` zeigt Inseln und KI-Modelle.
2. **A, Insel mit bestehendem Modell:** `a1` meldet ein bekanntes Gebäude ab und wieder an. `a2` stellt ein Gebäude des Spielers auf die KI-Insel und prüft es mit Meldung sowie nach einem reinen Besitzerwechsel.
3. **C, KI übernimmt KI (so gelaufen):** `c1` übergibt die Insel von Teilnehmer 29, danach `b3`, `b4`, `b3`. `c2` ist der Gegenversuch ohne Nachmeldung, `m` vergleicht alle KI-Inseln, auch nach dem Laden.
   **B, KI übernimmt Spieler (nicht gelaufen):** `b1` baut auf der Insel des Spielers, `b2` übergibt sie mit der Übernahme von Vanilla an die KI. `b3` zeigt den Stand, `b4` meldet nach, dann wieder `b3`.
4. Einige Minuten laufen lassen, speichern, laden, `b3` erneut.
5. Testspielstand nach `out/` kopieren, falls er noch gebraucht wird. Das eigene Testprofil im Spiel löschen, dann `../../_shared/lab.ps1 restore`.

Spielstände in `out/saves`: `start.a7s` (Spielbeginn) und `after-replay.a7s`. Rohdaten: `out/result-ingame.txt`.

Angenommen heißt: Das Gebäude steht im Inselmodell der KI, die Anzahl je GUID stimmt mit der Welt überein und das bleibt nach dem Laden so. Ob die KI dadurch weniger doppelt baut, zeigt erst der Vergleich über einige Minuten.
