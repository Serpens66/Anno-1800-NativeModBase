# DontTouch: Gebäude überstehen die Eroberung durch einen Spieler

Test und gebaute Dateien zu `TakeoverDontTouch` in NativeFixes 0.10.0. Der Code liegt in `Native/NativeModBase/takeover.h` und `Native/NativeFixes`. Technik, Adressen und Ergebnistabelle: `Native/Documentation/reverse-engineering/island-takeover-transformation-20261230.md`.

**Ergebnis 30.12.2026 (Ubisoft, Einzelspieler):** funktioniert. Außer dem Kontor bleiben alle Gebäude stehen, Felder gehören weiter zu ihrer Farm, Produktion und Speichern/Laden gehen. Erobert eine KI, bleibt alles wie in Vanilla.

**Mehrspieler und Eroberung durch einen Angriff:** funktioniert, siehe `Native/ModDrafts/TakeoverMultiplayer`.

**Nicht getestet:** Mensch als alter Besitzer, Steam im Spiel, Koop im selben Team.

## Benutzen

NativeModBase 0.16.0 und NativeFixes 0.10.0 zusammen installieren. Ein Mod setzt den Wert im Profil des **alten** Besitzers:

    <ModOp Type="merge" GUID="220,47,79,80,81,82,83,11,48,84,85" Path="/Values/Profile">
      <TakeoverBehaviour>DontTouch</TakeoverBehaviour>
    </ModOp>

Das sind alle elf KI-Mitspieler. `NativeModBase/host.log` nennt jede Insel: `takeover: area 8642 from 29 to 0, 162 of 162 buildings kept`.

## Dateien

Skripte aus `out` starten, siehe [Übersicht](../README.md). `serp_luaext.lua` fehlt im Repo. Getestet wurde mit Version 13 der LuaExtension (30.12.2026). Aus dem Repo `LuaExtension/lua/serp_luaext.lua` neben `lib.lua` kopieren und die Test-DLL mit `build.cmd` bauen. Damit im Spiel noch nicht getestet.

| Datei | Aufgabe |
| --- | --- |
| `out/bin` | getestete `NativeModBase.asi`, `NativeFixes.dll` und `NativeFixes.ini` |
| `mod/Serp_DontTouchTest` | Testmod, nutzt die GUIDs 1500009990 und 1500009991 von Serp_LuaExtTest. Nie zusammen aktivieren |
| `src/probe.c`, `build.cmd` | Test-DLL aus `Native/ModDrafts/TakeoverReplay`, dazu `tp_parent` (Farm eines Feldes). Nimmt `TakeoverReplay/out/luaext_snapshot.c`, sonst die aktuelle `LuaExtension/src/luaext.c` |
| `../../_shared/lab.ps1`, `../../_shared/uc.ps1` | Testumgebung einrichten und zurückbauen, Spiel auf dem unsichtbaren Desktop |
| `tools/cmd/*.lua` | Testschritte: `i` Inseln, `p` KI-Insel merken, `t` erobern, `v` vergleichen, `f` Felder und Betriebe, `aa` KI gegen KI, `ha` KI vergisst ihre Gebäude, `pi` Pirateninsel |
| `out/result-ingame.txt`, `out/host.log` | Rohdaten |
| `out/saves/after-takeover.a7s` | Spielstand nach der ersten Eroberung |
