# UiExtensions – Tests für Native/NativeUiExtensions

Stand 30.12.2026: dreimal im Einzelspieler auf Ubisoft getestet und zurückgebaut, zuletzt mit allen 38 Asset-Werten samt Lua. Ergebnis und Grenzen stehen im [Audit](../../Documentation/reverse-engineering/ui-extensions-20261230.md#in-game-test).

- `out/mod/NativeUiExtensions`: fertige Mod.
- `testmod/zz UI Extensions Test`: Testzeilen im Schiffs-Tooltip (Infotip 500460) und `probe.lua`, das alle Wörter mit den Werten aus `assets.xml` vergleicht.
- `tools/host_test.cpp`, `tools/ht.ps1`: Hooks mit dem echten NativeModBase-Code in beiden Programmdateien.
- `tools/lab.ps1`: Spieltest auf dem verborgenen Desktop, aus `out/live` starten, siehe [Übersicht](../README.md). Bedienung mit `../../../_shared/uc.ps1` und `s.ps1`. `lab.ps1` erwartet beide Mods in `out/live/mods` und `NativeModBase.asi` in `out/live`.
- `out/live/accountdata-vor-test.a7s`, `accountdata-vor-test-2.a7s`, `accountdata-vor-test-3.a7s`: Kontodatei vor den drei Tests.
- `out/beleg`: Bilder und `host.log` des zweiten Tests, dazu `ingame-38-woerter.jpg`, `lua-ergebnis.txt` und `host-38-woerter.log` des dritten.

## Offen

1. Umschalt+Klick mit echter Tastatur in der Endfassung.
2. Steam-Version und Mehrspieler.
