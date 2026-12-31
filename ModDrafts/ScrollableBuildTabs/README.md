# Scrollbare Baumenü-Reiter (30.12.2026)

Das Baumenü zeigt bis zu 17 Reiter ohne Blättern: Der offene Reiter behält Symbol und Namen, geschlossene werden ab 8 Reitern schmaler. Zeigt die Maus auf einen Reiter, erscheint sein Name als Tooltip. Erst ab 18 Reitern wird geblättert.

**Version 1.1 ist im Einzelspieler und kurz im Mehrspieler getestet (31.12.2026).** Version 1.0 (höchstens 7 Reiter, 93 % Breite, danach blättern) war im Einzelspieler und kurz im Mehrspieler getestet. Der Mod liegt im Ordner [Scrollable Construction Tabs (Serp)](<Scrollable Construction Tabs (Serp)/>) und ist weder installiert noch veröffentlicht.

## Anlass

"More Construction Menu Tabs" (mod.io 4539907) verkleinert jeden Reiter von 128 auf 75 Breite. In den Kommentaren wird bemängelt, dass die Beschriftung des offenen Reiters den Nachbarn überdeckt, die Klickflächen klein sind und auch 12 Reiter manchen nicht reichen.

## Grundlage im Originalspiel

- Kette: `constructionbarscene` -> `98f0dfeb` -> `eff2372a` (Baumenü) -> `ConstrBarTabList`, Vorlage `24b50131` -> `b5724195` (einzelner Reiter, 128 x 38).
- `ConstrBarTabList` ist schon eine waagerechte Liste mit begrenzbarer Anzahl (Typ `0871ad3b`). `VisibleItemCount` steht auf 100, deshalb wird nie gescrollt.
- Die Leiste ist 970 breit. Das Original hat höchstens 7 Reiter (Stufen der Alten Welt, `ConstructionMenu` 25000035), alle anderen Ansichten und Regionen haben 3 bis 6: 7 x 128 = 896, je Seite bleiben 37 frei.
- `dacb5c28` setzt bei einer anderen Liste `FirstVisibleIndex` über eine Verknüpfung. `e71088d6` vergleicht solche Zahlen mit `Greater`.

## Änderungen

Dateien, Breitenformel, Tooltip und Kennungen stehen in [TECHNICAL-DETAILS.md](<../../../Anno-1800-Mods/WorkInProgress-Mods/Scrollable Construction Tabs (Serp)/TECHNICAL-DETAILS.md>). Weiterhin wird nur eine Originaldatei ersetzt (`eff2372a`). Liste und Reiter sind eigene Kopien, weil die Konsolen-Oberfläche die Originalliste mitbenutzt.

## Im Spiel geprüft (Version 1.1)

31.12.2026, Ubisoft 18.4.1412158, Einzelspieler, Fenster 1584 x 861. `tools/gametest.py` baut die Testmod mit zusätzlichen Reitern. Bilder: `out/ingame-1.1*.jpg` (nur lokal).

1. Start ohne Hängen, keine Oberflächenfehler im Protokoll.
2. Ohne Testmod: 7 Reiter in der Alten Welt und 2 in der Arktis, 128 breit wie im Original.
3. 8 Reiter in der Neuen Welt, 9 in der Arktis, 20 in Kap Trelawney: Reiter liegen lückenlos nebeneinander. Direkt neben einer Grenze reagiert nur der Reiter unter der Maus.
4. Anderen Reiter öffnen: Die übrigen rücken ohne Lücke oder Überlappung nach. Auch "Verbrauchsgüter" steht vollständig im offenen Reiter.
5. Tooltip: mittig über dem Reiter, vor den Gebäudesymbolen. Er verschwindet beim Verlassen, Klicken, Blättern und Öffnen des Pausenmenüs.
6. 20 Reiter: Pfeile und Mausrad gehen, auch wenn der offene Reiter hinausgescrollt ist.
7. Beide Sortierungen: junge Partie mit 20 Reitern nach Bevölkerung und 23 nach Typ, Enbesa mit 13 und 16. Der Tooltip erscheint auch am offenen Reiter.

Die erste Testmod hängte Typ-Kategorien wie "Material" an die Bevölkerungsansicht. In einer jungen Partie fehlten viele davon: Das Spiel zeigt eine Kategorie nur, wenn mindestens ein Gebäude darin freigeschaltet ist. `tools/gametest.py` legt deshalb jetzt eigene Kategorien je Ansicht an ("Bauern 2", "Material 2"), die immer sichtbar sind. Sie nutzen die GUIDs 1500009200 bis 1500009283. Die gebaute Testmod bleibt in `out/`, damit das GUID-Register sie findet.

Zwei Fehler hat erst das Spiel gezeigt, beide sind behoben:

- Die Reiter wurden schmaler gezeichnet, standen aber weiter 128 auseinander. Die Reiterdatei erzwingt ihre Größe. Jetzt setzt der Mod diese Größe selbst.
- Das Original zeigt den Namen schon in einem eigenen Tooltip am Mauszeiger, dadurch erschienen zwei. Der des Originals ist in der Kopie des Reiters abgeschaltet.

Am selben Tag nachgeholt, ohne neue Fehler (Bilder nur lokal unter `out/ingame-1.1-*.jpg`):

- Neun Fenstergrößen von 1024 x 768 bis 3840 x 2052, auch 4:3, 16:10 und 21:9, mit mehr als 17 Reitern. Menüs mit 4, 6, 8 und 13 Reitern bei je drei Größen.
- Eine Taste zum Reiterwechsel gibt es im Spiel nicht. B, S und Escape lassen kein Schild stehen.
- Mit UI Merge 0.2.1 und zwei weiteren Mods an derselben Datei: Ergebnis bytegleich mit der Python-Vorlage. Verschiebt eine andere Mod nur die Reiterliste, wandert das Schild nicht mit.
- Mehrspieler, zwei Rechner, getrennte Teams, wenige Minuten: Blättern, beide Sortierungen und Bauen gehen, gleiche `Final checksum`-Werte, kein Desync. Das Schild wurde nur am Host geprüft.

Offen für 1.1: Steam, exklusives Vollbild, längere Partien, andere veröffentlichte Mods mit zusätzlichen Reitern.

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

`modinfo.json` und `changelog.txt` werden dort von Hand gepflegt. Die Kopie des Mods in diesem Ordner nutzen die Tests von UiMerge, sie lässt sich über das dritte Argument des Skripts mit aktualisieren. Die Testmod baut `tools/gametest.py`.
