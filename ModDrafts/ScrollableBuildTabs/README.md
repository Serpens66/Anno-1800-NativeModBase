# Scrollbare Baumenü-Reiter (30.12.2026)

Statt die Reiter immer schmaler zu machen, zeigt das Baumenü höchstens 7 Reiter in fast voller Größe (93 % Breite). Weitere erreicht man über Pfeile links und rechts. **Version 1.0 liegt fertig im Ordner [Scrollable Construction Tabs (Serp)](<Scrollable Construction Tabs (Serp)/>). Sie ist im Einzelspieler und kurz im Mehrspieler getestet, aber weder installiert noch veröffentlicht.**

## Anlass

"More Construction Menu Tabs" (mod.io 4539907) verkleinert jeden Reiter von 128 auf 75 Breite. In den Kommentaren wird bemängelt, dass die Beschriftung des offenen Reiters den Nachbarn überdeckt, die Klickflächen klein sind und auch 12 Reiter manchen nicht reichen.

## Grundlage im Originalspiel

- Kette: `constructionbarscene` -> `98f0dfeb` -> `eff2372a` (Baumenü) -> `ConstrBarTabList`, Vorlage `24b50131` -> `b5724195` (einzelner Reiter, 128 x 38).
- `ConstrBarTabList` ist schon eine waagerechte Liste mit begrenzbarer Anzahl (Typ `0871ad3b`). `VisibleItemCount` steht auf 100, deshalb wird nie gescrollt.
- Die Leiste ist 970 breit. Das Original hat höchstens 7 Reiter (Stufen der Alten Welt, `ConstructionMenu` 25000035), alle anderen Ansichten und Regionen haben 3 bis 6: 7 x 128 = 896, je Seite bleiben 37 frei.
- `dacb5c28` setzt bei einer anderen Liste `FirstVisibleIndex` über eine Verknüpfung. `e71088d6` vergleicht solche Zahlen mit `Greater`.

## Änderungen

| Datei | Änderung |
| --- | --- |
| `eff2372a-9b6d-44c8-8b18-fb143d7f338f` (ersetzt Original) | `VisibleItemCount` 100 -> 7, Leiste auf 93 % Breite, zwei Pfeile, 6 Hilfswerte, ein Ereignis, 11 neue Verknüpfungen |
| `e43adeb6-1ff5-5f83-8832-3ec135af72c3` (neu) | Pfeil, halbhohe Kopie des Blätterknopfs `867c89f9` |

Ein Klick verschiebt um einen Reiter. Der linke Pfeil erscheint bei `FirstVisibleIndex > 0`, der rechte bei `TotalItemCount > FirstVisibleIndex + 7`. Mit 7 oder weniger Reitern fehlen die Pfeile. Die 93 % schaffen den Platz für sie: Zwischen den Umschaltknöpfen am Rand sind nur 913 Einheiten frei. Ändert sich die Zahl der Reiter, springt die Leiste an den Anfang.

## Offline geprüft

- Beide Dateien lassen sich lesen und stabil neu schreiben. Die Toolbox findet keine neuen inneren Fehler.
- Im Baumenü sind nur zwei Originalwerte geändert, die Anzahl und die Breite der Leiste. Alle 130 alten Verknüpfungen und die Animationsziele sind gleich geblieben.
- Die Toolbox meldet für den Klang der Pfeile denselben Hinweis (`end_placed_component`) wie für den Blätterknopf im unveränderten Original.

## Im Spiel geprüft

30.12.2026, Ubisoft 34203, Einzelspieler, mit 4 bis 13 Reitern:

- Pfeile und Mausrad verschieben die Leiste sichtbar. An den Enden verschwindet der jeweilige Pfeil.
- Ein verschobener Reiter lässt sich normal auswählen.
- Beim Wechsel zwischen Stufen, Kategorien und Verzierungen beginnt die Leiste wieder vorn. Vorher blieb sie dabei leer.
- Mit 7 Reitern sieht das Menü bis auf die etwas schmaleren Reiter wie im Original aus, siehe `out/ingame-7-tabs.jpg`.
- Regionen: Kap Trelawney (13 Reiter), Neue Welt (genau 8), Arktis und Enbesa. Beim Regionswechsel beginnt die Leiste wieder vorn.
- Beim Wechsel der Ansicht wählt das Spiel selbst wieder den ersten Reiter, passend zur zurückgesetzten Leiste.
- Fenstergrößen 1280 x 720 bis 3840 x 2100, auch 16:10 und 21:9, siehe `out/ingame-resolutions.jpg`. Die Leiste behält überall ihre Form, die Pfeile bleiben klickbar.
- Das Spielprotokoll enthielt keine Oberflächenfehler.

Der erste Versuch hängte den Spielstart auf: Die Pfeildatei hatte die inneren Kennungen ihrer Vorlage behalten. `source/build.py` vergibt jetzt neue und prüft das.

Mehrspieler (30.12.2026, zusammen mit UI Merge 0.2.1 und Testmods): Blättern mit 11 Reitern ging auf beiden Rechnern, kein Desync in wenigen Minuten.

Offen: Steam, Vollbild, andere Mods mit zusätzlichen Reitern. Die Konsolen-Oberfläche (`cdc84a6c`) ist nicht enthalten.

## Bezug zur Kompatibilität

Der Entwurf eignet sich als echter Testfall für [UiMerge](../UiMerge/README.md): Er ergänzt Elemente und Verknüpfungen in einer Originaldatei und bringt eine neue Datei mit. "More Construction Menu Tabs" ändert andere Dateien, würde aber die Reiter weiter verkleinern und ist deshalb als unverträglich eingetragen.

## Bauen

Das Bauskript liegt jetzt eigenständig beim Mod im Repo: [source/build.py](<../../../Anno-1800-Mods/WorkInProgress-Mods/Scrollable Construction Tabs (Serp)/source/build.py>). Vorgehen, Aufruf und Fallen stehen auf Englisch in [TECHNICAL-DETAILS.md](<../../../Anno-1800-Mods/WorkInProgress-Mods/Scrollable Construction Tabs (Serp)/TECHNICAL-DETAILS.md>).

`modinfo.json` und `changelog.txt` werden dort von Hand gepflegt. Die Kopie des Mods in diesem Ordner nutzen die Tests von UiMerge, sie lässt sich über das dritte Argument des Skripts mit aktualisieren. `tools/gametest.py` baut eine Testmod mit 8 bis 13 Reitern je Region.
