# Lua-Brücke, Machbarkeitstest

Prüft, ob das Lua im Spiel eine eigene DLL laden und aufrufen kann. Kein Hook, kein Loader, keine Spielfunktion.

**Ergebnis vom 25.12.2026, Ubisoft-Version, Einzelspieler: funktioniert.** Lua lud die DLL während des Ladens einer neuen Partie. Auch der zweite Aufruf nach Betreten der Welt lief durch, auf demselben Thread.

## Inhalt

- `src/luabridge.c`: die DLL mit `bridge_info` und `bridge_add`. Sie prüft zuerst die Spielversion und liefert bei unbekannten Programmen nichts zurück.
- `Serp_LuaBridgeTest/`: Testmod mit Trigger 1500009990 und `probe.lua`. Schreibt `result.txt` in den eigenen Modordner.
- `build.cmd`: baut die DLL mit den VS 2022 BuildTools und kopiert sie in den Testmod.
- `out/offline-result.txt`, `out/live-result.txt`: Protokolle aus Lua 5.3.5 und aus dem Spiel.

## Grenzen

- Nur Ganzzahlen. Texte, Tabellen, Callbacks und Lua-Fehler aus der DLL sind nicht geprüft.
- Nicht geprüft: Spielstand laden, zweite Partie ohne Neustart, Multiplayer, Steam. Unter Steam liefert die DLL absichtlich nichts.
- Der Testmod ist nicht zur Weitergabe gedacht und speichert seinen Trigger im Spielstand. Nur mit Wegwerfpartien verwenden.
- `probe.lua` erwartet den Mod unter `Dokumente\Anno 1800\mods\Serp_LuaBridgeTest`.

Technische Einzelheiten: [Native/Documentation](../../Documentation/reverse-engineering/lua-loadlib.md).
