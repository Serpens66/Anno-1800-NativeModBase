# RuinState: Felder behalten nach der Eroberung ihren Hof

Test und gebaute Dateien zu `TakeoverModuleLinks` in NativeFixes 0.11.0. Der Code liegt in `Native/NativeModBase/takeover.h` und `Native/NativeFixes`. Technik, Adressen und Ergebnistabelle: `Native/Documentation/reverse-engineering/island-takeover-transformation-20261230.md`.

**Ergebnis 30.12.2026 (Ubisoft, Einzelspieler):** funktioniert. Die Gebäude werden nicht abgerissen, sondern wechseln den Besitzer und verfallen an Ort und Stelle. Alle 75 Module behalten ihren Hof, nach der Reparatur produziert er. Ohne die Option hat derselbe Hof 0 von 72 Feldern.

**Mehrspieler und Eroberung durch einen Angriff:** funktioniert, siehe `Native/ModDrafts/TakeoverMultiplayer`.

**Nicht getestet:** Mensch als alter Besitzer, Steam im Spiel, Koop im selben Team, `OwnerChangeTarget` im Mehrspieler, Zoo- und Museumsmodule.

## Dateien

Skripte aus `out` starten, siehe [Übersicht](../README.md). `serp_luaext.lua` fehlt im Repo. Getestet wurde mit Version 13 der LuaExtension (30.12.2026). Aus dem Repo `LuaExtension/lua/serp_luaext.lua` neben `lib.lua` kopieren und die Test-DLL mit `build.cmd` bauen. Damit im Spiel noch nicht getestet.

| Datei | Aufgabe |
| --- | --- |
| `out/bin` | getestete `NativeModBase.asi` (0.18.0), `NativeFixes.dll` und `NativeFixes.ini` |
| `mod/Serp_DontTouchTest` | Testmod: RuinState für alle KI-Mitspieler, Schaffarm mit `OwnerChangeTarget`. Nutzt die GUIDs 1500009990 und 1500009991 von Serp_LuaExtTest. Nie zusammen aktivieren |
| `src/probe.c`, `build.cmd` | Test-DLL aus `Native/ModDrafts/DontTouch`, dazu `tp_ruin` (Ruine erkennen und reparieren) |
| `../../_shared/lab.ps1`, `../../_shared/uc.ps1` | Testumgebung einrichten und zurückbauen, Spiel auf dem unsichtbaren Desktop |
| `tools/cmd/*.lua` | Testschritte: `p` und `m` KI-Insel und Zuordnungen merken, `t` erobern, `c` vergleichen, `r` reparieren, `f` Betriebe, `ai` KI gegen KI |
| `out/result-all.txt`, `out/host-on.log`, `out/host-off.log` | Rohdaten |
| `out/saves` | Spielstände vor der Eroberung und mit Ruinen |
