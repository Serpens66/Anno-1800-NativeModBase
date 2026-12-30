# Scrollbare Baumenü-Reiter (30.12.2026)

Das Baumenü zeigt bis zu 17 Reiter ohne Blättern: Der offene Reiter behält Symbol und Namen, geschlossene werden ab 8 Reitern schmaler und zeigen ihren Namen als Tooltip. Erst ab 18 Reitern wird geblättert.

**Version 1.1 ist gebaut und nur offline geprüft, der Spieltest steht aus.** Version 1.0 (höchstens 7 Reiter, 93 % Breite, danach blättern) war im Einzelspieler und kurz im Mehrspieler getestet. Der Mod liegt im Ordner [Scrollable Construction Tabs (Serp)](<Scrollable Construction Tabs (Serp)/>) und ist weder installiert noch veröffentlicht.

## Anlass

"More Construction Menu Tabs" (mod.io 4539907) verkleinert jeden Reiter von 128 auf 75 Breite. In den Kommentaren wird bemängelt, dass die Beschriftung des offenen Reiters den Nachbarn überdeckt, die Klickflächen klein sind und auch 12 Reiter manchen nicht reichen.

## Grundlage im Originalspiel

- Kette: `constructionbarscene` -> `98f0dfeb` -> `eff2372a` (Baumenü) -> `ConstrBarTabList`, Vorlage `24b50131` -> `b5724195` (einzelner Reiter, 128 x 38).
- `ConstrBarTabList` ist schon eine waagerechte Liste mit begrenzbarer Anzahl (Typ `0871ad3b`). `VisibleItemCount` steht auf 100, deshalb wird nie gescrollt.
- Die Leiste ist 970 breit. Das Original hat höchstens 7 Reiter (Stufen der Alten Welt, `ConstructionMenu` 25000035), alle anderen Ansichten und Regionen haben 3 bis 6: 7 x 128 = 896, je Seite bleiben 37 frei.
- `dacb5c28` setzt bei einer anderen Liste `FirstVisibleIndex` über eine Verknüpfung. `e71088d6` vergleicht solche Zahlen mit `Greater`.

## Änderungen

Dateien, Breitenformel, Tooltip und Kennungen stehen in [TECHNICAL-DETAILS.md](<../../../Anno-1800-Mods/WorkInProgress-Mods/Scrollable Construction Tabs (Serp)/TECHNICAL-DETAILS.md>). Weiterhin wird nur eine Originaldatei ersetzt (`eff2372a`). Liste und Reiter sind eigene Kopien, weil die Konsolen-Oberfläche die Originalliste mitbenutzt.

## Testplan für 1.1

`tools/gametest.py` baut eine Testmod mit 20 Reitern in der Alten Welt, 8 in der Neuen Welt und je 11 in Arktis und Enbesa. Ob alle 20 Kategorien in der Alten Welt erscheinen, ist noch nicht geprüft.

1. Start ohne Hängen, Protokoll ohne Oberflächenfehler.
2. Ohne Testmod: höchstens 7 Reiter, 128 breit wie im Original.
3. Mit 8 und 11 Reitern: Breite der geschlossenen Reiter, Klick und Hervorhebung genau an den Rändern zweier Nachbarn.
4. Anderen Reiter öffnen: Die übrigen rücken nach, ohne Lücke oder Überlappung.
5. Tooltip: richtige Höhe und Mitte, vor allen anderen Elementen, kein zweiter Tooltip des Spiels. Schnell über mehrere Reiter fahren, klicken, Menü schließen, Reiter per Taste wechseln: Er darf nie stehen bleiben.
6. Mit 20 Reitern: Pfeile, Mausrad, offener Reiter außerhalb des sichtbaren Bereichs.
7. Danach kurz zusammen mit UI Merge.

Am unsichersten ist Punkt 5: Die Mitte des Tooltips kommt aus der Position des Reiters in der Liste. Kein Originalbeispiel belegt, dass sie die mittige Ausrichtung schon enthält. Wäre der Tooltip gleichmäßig versetzt, muss nur diese Rechnung angepasst werden.

## Offline geprüft

- Alle vier Dateien lassen sich lesen und stabil neu schreiben. Die Toolbox findet keine neuen inneren Fehler.
- `tools/simulate.py` rechnet die Verknüpfungen der fertigen Dateien mit 1 bis 25 Reitern nach: Alle Breiten passen zwischen die Umschaltknöpfe, Pfeile und Blättern stimmen, der Tooltip verschwindet in allen nachgestellten Fällen. `out/preview-1.1.png` (nur lokal) zeigt die gerechneten Breiten als Schema.
- Die Toolbox meldet für den Klang der Pfeile denselben Hinweis (`end_placed_component`) wie für den Blätterknopf im unveränderten Original.

## Im Spiel geprüft (Version 1.0)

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

`modinfo.json` und `changelog.txt` werden dort von Hand gepflegt. Die Kopie des Mods in diesem Ordner nutzen die Tests von UiMerge, sie lässt sich über das dritte Argument des Skripts mit aktualisieren. Die Testmod beschreibt der Testplan oben.
