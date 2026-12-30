# Baumenü je Session und Insel

Stand: 30.12.2026. Prototyp 0.7.0, offline gegen die Ubisoft- und die Steam-Version getestet, im Spiel mit Ubisoft im Einzelspieler und mit zwei Rechnern im Mehrspieler. **Steam ist im Spiel ungetestet.** Nicht installiert.

Der Prototyp legt per Regeldatei fest, welche Gebäude in einer Session oder auf einer Insel baubar sind. Der Locked-Status und `AssociatedRegions` bleiben unverändert, im Spielstand wird nichts gespeichert.

Vanilla-Grundlagen im Native-Projekt:

- [Menü, Bauvorschau und Bauausführung](../../Documentation/reverse-engineering/construction-menu-scope-20261224.md)
- [Straßen, Upgrades, Blaupausen und andere Bauwege](../../Documentation/reverse-engineering/construction-build-paths-20261224.md)
- [Inselkennung](../../Documentation/reverse-engineering/island-identity-20261224.md)

## Installation

1. ASI-Loader und NativeModBase einmalig in den Spielordner legen, siehe [Anleitung von NativeModBase](../../NativeModBase/README.md). Nötig ist der Host aus `out/release` oder ein neuerer. Mit einem älteren Host bleibt der Mod aus oder liest keine Regeln aus anderen Mods.
2. Den Ordner `out/release/SessionBuildMenu` in den normalen Mod-Ordner kopieren und den Mod aktivieren.
3. Das Spiel einmal neu starten. NativeModBase fragt beim Start, ob der native Code geladen werden darf.

Der native Teil ist eine `.asi`-Datei, weil mod.io keine `.dll` annimmt.

## Regeln

Regeln kommen aus zwei Quellen:

1. **Eigene Datei des Spielers.** `SessionBuildMenu.rules.ini` liegt im Mod unter `NativeModBase/modules`. Eine eigene Fassung gehört nach `Bin/Win64/NativeModBase/config/SessionBuildMenu_Serp/`, sie ersetzt die Datei im Mod und übersteht Updates.
2. **Andere aktive Mods**, siehe [Regeln aus anderen Mods](#regeln-aus-anderen-mods).

Wo die eigene Datei etwas festlegt, gilt sie. Sonst gelten die Regeln der Mods. [Vorlage mit Beispielen](prototype/SessionBuildMenu.rules.ini)

    [Session 180023]
    deny = 1010266

    [Session 180023 path=moderate_l_01]
    allow = 1010266

    [Session 110934 label=continental_island]
    exclusive = 1010278

| Schlüssel | Bedeutung |
|---|---|
| `deny` | Hier verboten |
| `allow` | Hier erlaubt, auch wenn die Session es verbietet |
| `exclusive` | Hier erlaubt und überall verboten, wo es nicht ausdrücklich erlaubt ist |

Inselregeln gehen vor Sessionregeln. Widersprechen sich zwei Abschnitte für dieselbe Insel, gilt das Verbot. Ohne Regel gilt Vanilla. Eine Datei mit einem Fehler wird ganz ignoriert, die Zeile steht im Host-Log. Alle anderen Dateien gelten weiter.

Eine Insel lässt sich auf drei Arten angeben:

| Angabe | Eignung |
|---|---|
| `path=` | Name der Kartendatei, mit oder ohne Ordner. Empfohlen, gilt auch in neuen Spielen |
| `label=` | Nur für Inseln mit Label, zum Beispiel `continental_island` |
| `id=` | Nummer der Insel, gilt nur für einen Spielstand |

Das Host-Log `NativeModBase/host.log` nennt jede Insel, für die eine Regel geprüft wurde, mit Session, `path`, `label` und `id`. Diese Werte lassen sich direkt übernehmen.

Dieselbe Kartendatei kann in einer Session zweimal vorkommen. Die Regel gilt dann für beide Inseln.

### Regeln aus anderen Mods

Jeder normale Mod kann eine Datei `SessionBuildMenu.rules.ini` in seinen Hauptordner legen, neben `modinfo.json`. Sie gilt, solange der Mod aktiv ist. Eigener nativer Code ist dafür nicht nötig.

- Alle Regeln zusammen ergeben eine Regelmenge. Die Ladereihenfolge spielt keine Rolle.
- Erlaubt ein Mod ein Gebäude und ein anderer verbietet es im selben Abschnitt, gilt das Verbot. Das Host-Log nennt beide Mods.
- `id=` ist hier nicht erlaubt, weil die Nummer nur für einen Spielstand gilt.
- Mods als ZIP-Datei werden nicht gelesen.
- `SessionBuildMenu_Serp` gehört in `ModDependencies`. Fehlt der native Teil, ist das Gebäude in der ganzen Region baubar.

### Gebäude hinzufügen

Der Mod kann nur wegnehmen. Für zusätzliche Gebäude:

1. Per XML das Gebäude in das Menü der Region aufnehmen und die Region in `AssociatedRegions` ergänzen.
2. Mit Regeln festlegen, wo es erlaubt ist. Für ein neues Gebäude genügt `exclusive`. Ein Gebäude, das Vanilla schon in einer anderen Region anbietet, wäre damit auch dort verboten. Dann besser `deny` für die neuen Sessions und `allow` für die Insel.

Der [Beispielmod](example/SessionBuildMenu.rules.ini) bringt so den Brunnengarten der Neuen Welt nach Kronfall. Er besteht aus [zwei XML-Änderungen](example/data/config/export/main/asset/assets.xml) und einer Regeldatei.

## Was der Prototyp abdeckt

| Bauweg | Verhalten |
|---|---|
| Baumenü | Einzelne Gebäude verschwinden |
| Produktionsketten | Verbotene Gebäude erscheinen wie Gebäude einer anderen Region |
| Schnellleiste | Gebäude, die in der ganzen Session verboten sind, erscheinen als leerer Platz. Die gespeicherte Belegung bleibt erhalten |
| Bauvorschau, Pipette | Gesperrt, beim Klick mit dem Vanilla-Text „Baugelände blockiert“ |
| Kopieren und Mehrfachbau | Gesperrt in Vorschau und Ausführung |
| Straßen | Gesperrt je Feld, einzeln und gezogen. Abreißen bleibt möglich |
| Schienen | Gesperrt in der Vorschau, sobald Anfang oder Ende auf einer verbotenen Insel liegt, und bei der Ausführung, ohne Kosten |
| Verschieben | Erlaubt, einzeln und als Gruppe |
| Upgrade und Aufstieg von Wohnhäusern | Gesperrt, wenn das nächste Gebäude verboten ist. Pfeil, Knopf im Fenster und Porträtsymbol entfallen |
| Ausbau von Wolkenkratzern | Gesperrt, wenn die nächste Stufe verboten ist. Pfeil und Knopf entfallen |
| Rückstufung | Knopf grau und gesperrt, wenn das vorherige Gebäude verboten ist, auch bei Wolkenkratzern |
| Bäume | Gesperrt in der Vorschau je Feld und bei der Ausführung, ohne Kosten |
| Blaupause zu echtem Gebäude | Gesperrt, wenn das Gebäude verboten ist. Knopf grau |

Bewusst nicht betroffen:

- KI-Spieler. Regeln gelten nur für Human0 bis Human7.
- Bestehende Gebäude und Ruinen
- Gebäude durch Quests, Items oder Skripte

Die Schnellleiste zeichnet das Spiel beim Betreten einer Session neu, nicht beim Wechsel der Insel. Ein Gebäude, das auf mindestens einer Insel der Session erlaubt ist, bleibt deshalb sichtbar. Ein Verbot nur für einzelne Inseln blendet es dort nicht aus. Das Bauen ist trotzdem gesperrt.

Wer in der Schnellleiste ein Gebäude auf einen scheinbar leeren Platz zieht, überschreibt die dort ausgeblendete Belegung.

## Zusammen mit NativeEnumExtensions

Beide laufen zusammen. NativeEnumExtensions braucht zwei Stellen im Spiel für sich:

- Baumbefehl: Seit 0.6.0 sperrt der Mod Bäume an einer anderen Stelle. Mit 0.5.0 wären alle Sperren ausgefallen.
- Schnellleiste: Ihr Filter fällt weg, solange NativeEnumExtensions zusätzliche Regionen nutzt. Verbotene Gebäude bleiben dort sichtbar, lassen sich aber nicht bauen.

## Mehrspieler

Die Sperren sitzen in den Funktionen, die jeder Rechner beim Ausführen eines Baubefehls durchläuft. Spieler, Session und Insel stammen dort aus dem Befehl. Alle Rechner entscheiden deshalb gleich, das hat ein Test mit zwei Rechnern bestätigt. Die Position des Mauszeigers fließt nur in Anzeigen ein.

- Alle Mitspieler brauchen denselben Mod und **dieselben Regeln**, auch aus anderen Mods, sonst droht ein Desync.
- Der [Mehrspieler-Abgleich](../../NativeModBase/docs/match.md) von NativeModBase vergleicht Mod und zusammengeführte Regeln beim Beitritt. Unterschiede stehen im Vanilla-Fenster für Mod-Unterschiede. Wer es schließt, landet im Hauptmenü. Wer trotzdem auf „Fortsetzen“ klickt, dessen „Bereit“ sollte laut Code nicht angenommen werden, das wurde nicht ausprobiert.
- Kommentare und Reihenfolge in der Regeldatei zählen dabei nicht, nur die Regeln selbst.
- Regeln mit `id=` gelten nur für einen Spielstand. `path=` und `label=` sind die bessere Wahl.

## Aufbau

| Datei | Inhalt |
|---|---|
| `prototype/rules.h` | Regeldatei und Entscheidung, ohne Spielzugriff |
| `prototype/context.h` | Übersetzt die Host-Abfragen für Session, Insel und Feld |
| `prototype/module.cpp` | 27 Hooks über `add_detour` (SDK 4) |
| `prototype/profiles.h` | Adressen und erwartete Bytes für Ubisoft und Steam |
| `example/` | Beispielmod: ein Gebäude für eine Insel |
| `prototype/mod/modinfo.json` | Beschreibung für den normalen Mod-Ordner |
| `out/release/` | Fertiger Mod-Ordner und passender Host |

Alle Regel-Hooks bilden eine Gruppe. Fehlt einer, bleibt alles aus. Produktionsketten, Schnellleiste, Baumvorschau, Fehlertext, Ausbauknopf, Blaupausenknopf, Tooltip und Regeln aus Mods haben je eine eigene Gruppe. Fallen sie aus, bleiben die Sperren aktiv. Scheitert ein Lesezugriff, gilt das Vanilla-Ergebnis.

**Host-Funktion:** Session, Feld und Insel liefert die neue NativeModBase-Funktion [`place.v1`](../../NativeModBase/docs/place.md). Ohne einen Host mit dieser Funktion bleibt der Mod aus.

## Offline geprüft

| Test | Ergebnis |
|---|---|
| Regeldatei, Vorrang und Fehlerfälle | Bestanden |
| Alle Hooks auf nachgebildetem Spielspeicher | Bestanden |
| Planung mit dem echten Host gegen die Ubisoft- und die Steam-EXE | 27 von 27 Einstiegen angenommen |
| Dasselbe mit den für NativeEnumExtensions reservierten Stellen | 26 von 27, nur die Schnellleiste entfällt |
| `place.v1` mit den Originalfunktionen beider EXEs | Bestanden |
| 22 absichtlich eingebaute Fehler (Stand 0.3.0) | 20 erkannt, die anderen zwei ändern das Verhalten nicht |
| 17 weitere im neuen Code (0.5.0) | 14 erkannt, die anderen drei ändern das Verhalten nicht |
| 12 weitere im neuen Code (0.6.0) | 12 erkannt |
| 12 weitere im neuen Code (0.7.0) | 12 erkannt |
| Alle 94 Tests von Mod und Host (0.7.0 mit Host 0.18.0) | Bestanden |
| Regeln werden dem Mehrspieler-Abgleich gemeldet | Bestanden |

Der Host war NativeModBase 0.17.0 mit [`mods.active.v1`](../../NativeModBase/docs/active-mods.md).

Nachbauen und testen:

    cmake -S prototype -B out/build -A x64
    cmake --build out/build --config Release
    ctest --test-dir out/build -C Release

Für den Abgleich mit den EXEs zusätzlich `NMB_UBISOFT_EXE` und `NMB_STEAM_EXE` setzen.

Den fertigen Mod-Ordner erzeugt:

    cmake --install out/build --config Release --component SessionBuildMenuMod --prefix <Ordner>

## Im Spiel geprüft

Mit 0.7.0 am 30.12.2026. Im Host-Log stand kein Fehler.

| Test | Ergebnis |
|---|---|
| Beispielmod | Der Brunnengarten steht auf Kronfall im Menü und ließ sich dort bauen. Auf Pedra Seca in derselben Session fehlt er |
| Regeldatei eines Mods mit Fehler | Nur diese Datei wird ignoriert, das Log nennt Mod und Zeile |
| Zwei Mods widersprechen sich | Das Verbot gilt, das Log nennt beide Mods |
| Stempel mit verbotenen Teilen | Verbotene Teile rot, nur das erlaubte Gebäude wird gebaut. In einer Session ohne Verbot alles |
| Knopf „Gebäude bauen“ einer Blaupause | Grau beim verbotenen Bauernhaus, aktiv beim erlaubten Lagerhaus |
| Koop im selben Team, zwei Rechner | Gleiche Insel und Kasse, Baumenü beim Spielleiter ohne die verbotenen Gebäude. Beide bauten erlaubte Lagerhäuser, die beim anderen ankamen. In einigen Minuten kein Desync. Verbotene Befehle wurden hier nicht erzwungen |
| Nur die Regeldatei eines anderen Mods weicht ab | Das Mods-Fenster meldet den Unterschied beim Beitritt |

Zusammen mit der Inselübernahme (NativeModBase 0.18.0, NativeFixes 0.11.0) am 30.12.2026, Ubisoft, Einzelspieler. Eine KI-Insel ging per Testskript an den Spieler, kein echter Angriff. Sieben ihrer Gebäudetypen waren per Regel verboten. In allen Läufen `shared_faults=0`.

| Test | Ergebnis |
|---|---|
| Übernahme mit `DontTouch` | 168 von 168 Gebäuden bleiben, auch die verbotenen. Alle 75 Module behalten ihren Hof, die Holzfällerhütte arbeitet weiter |
| Übernahme mit `RuinState` | 164 Gebäude bleiben, 49 davon als Ruine. Die verbotene Schaffarm wird trotzdem neu errichtet und behält ihre Module |
| Ruine einer verbotenen Holzfällerhütte renovieren | Funktioniert, Bestand ist von Verboten nicht betroffen |
| Verbotenes Gebäude auf der eroberten Insel kopieren | Rot, „Baugelände blockiert“. Ein erlaubtes Sägewerk ließ sich bauen |
| Neustart und Laden nach der Übernahme mit `DontTouch` | Gebäude und Module vollständig, Sperren gelten weiter |

Mit 0.6.1 am 30.12.2026. Im Host-Log stand kein Fehler.

| Test | Ergebnis |
|---|---|
| Verbotene Schienen ziehen | Keine Vorschau, keine Kosten, nichts gebaut |
| Erlaubte Schienen ziehen | Gebaut und bezahlt |
| Verbotenes Gebäude versetzen, einzeln und in einer Gruppe | Funktioniert |
| Mehrere Gebäude kopieren | Nur die erlaubten werden gebaut |
| Verbotenen Feldweg ziehen | Rot, nicht gebaut |
| Blaupause eines verbotenen Gebäudes ausführen | Gesperrt |
| KI-Gegner | Baut Bauernhäuser und Feldwege, obwohl beides für Spieler verboten ist |
| Mehrspieler, unterschiedliche Regeln | Das Mods-Fenster nennt die Regeln beim Beitritt unter „Fehlt“ und „Nicht vom Spielleiter aktiviert“ |
| Mehrspieler, gleiche Regeln | Beitritt ohne Hinweis, Start mit getrennten Teams |
| Mehrspieler, verbotene Baubefehle ohne Menü- und Vorschaufilter (Testvariante) | Bauernhaus und Holzfäller von beiden Rechnern und Feldweg vom Spielleiter gesperrt, erlaubtes Lagerhaus auf beiden gebaut. In einigen Minuten kein Desync |
| Verbotener Schienenbefehl ohne Vorschaufilter (Testvariante, Einzelspieler) | Nichts gebaut, kein Material verbraucht |

Dabei gefunden und behoben: Verbotene Schienen ließen sich in 0.6.0 bauen, und verbotene Gebäude ließen sich nicht versetzen. Ein Zwischenstand der Schienensperre brachte das Spiel zum Absturz, die Ursache steht bei den [Vanilla-Grundlagen](../../Documentation/reverse-engineering/construction-build-paths-20261224.md#rails).

Mit 0.6.0 am 29.12.2026, geladen als `.asi` aus einem normalen Mod-Ordner, mit Kopien zweier Spielstände. Das Host-Log enthielt in keinem Lauf einen Fehler.

| Test | Ergebnis |
|---|---|
| Laden aus dem Mod-Ordner | Nach dem Neustart-Hinweis aktiv |
| Steinstraße in Kap Trelawney verboten | Platz in der Schnellleiste dort leer, in der Alten Welt gefüllt |
| Laubbäume verboten | Fehlen im Menü, andere Bäume bleiben und wachsen |
| Verbotener Baumbefehl ohne Menü- und Vorschaufilter (Testvariante) | Fünf Klicks pflanzen nichts, mit erlaubten Tannen fünf Bäume |
| Wolkenkratzer Stufe 3, Stufen 4 und 2 verboten | Kein Ausbau, kein Rückbau, kein Pfeil, Knopf entfällt. Ohne Regel geht beides |
| Arbeiterhaus, Handwerkerhaus verboten | Kein Aufstieg, Knopf und Porträtsymbol entfallen |
| Ingenieurhaus, Handwerkerhaus verboten | Rückbau grau und wirkungslos |
| Holzfällerhütte in der Session verboten, auf Cartholme erlaubt | In der Produktionskette auf Cartholme frei, auf Spittalfurt grau |
| Auf Cartholme gewählt, auf Spittalfurt gesetzt | Vorschau rot, Klick baut nichts, Text „Baugelände blockiert“ |
| Zusammen mit NativeEnumExtensions | Alle Sperren aktiv, nur der Filter der Schnellleiste fehlt |

Dabei gefunden und behoben: Der Ausbauknopf blieb trotz Sperre hell, und ein Tooltip nannte fälschlich „Kann nur in der Alten Welt gebaut werden“. Der Tooltip-Fix lief nur ohne NativeEnumExtensions.

Mit Version 0.2.0 am 25.12.2026 in drei Läufen mit Kopien zweier Spielstände. Alle elf damaligen Hooks waren aktiv, das Host-Log enthielt keinen Fehler.

| Test | Ergebnis |
|---|---|
| Fischerei nur in der Alten Welt verboten | Fehlt dort im Menü, in Kap Trelawney vorhanden |
| Feldweg nur auf Kronfall verboten (`label=`) | Fehlt dort im Menü, auf der Nachbarinsel Pedra Seca vorhanden |
| Holzfällerhütte in der Session verboten, auf einer Insel erlaubt (`path=`) | Dort Vorschau frei, auf der zweiten eigenen Insel gesperrt |
| Verbotenes Gebäude setzen | Vorschau rot, Klick baut nichts, Text „Baugelände blockiert“ |
| Erlaubtes Gebäude an derselben Stelle | Wird gebaut |
| Bauernhaus kopieren | Gesperrt |
| Aufstieg Bauer zu Arbeiter verboten | Kein Aufstieg, kein Materialabzug |
| Aufstieg Arbeiter zu Handwerker erlaubt | Läuft normal |
| Einzelnes Straßenfeld | Vorschau rot |
| Mit Mod gespeicherter Stand, neu geladen | Regeln gelten weiter |

## Leistung

Gemessen am 30.12.2026 im Einzelspieler, Kopie eines sehr großen Spielstands (Anzeige oben im Bild: 2,55 Millionen Einwohner), Testfassung mit Zählern:

| Lage | Aufrufe je 10 Sekunden | Anteil an einem Prozessorkern |
|---|---|---|
| Übliche Geschwindigkeit | 460.000 bis 760.000 | 0,6 bis 1,2 % |
| Höchster Einzelwert | 1.290.000 | 1,7 % |

Der eigene Code brauchte höchstens etwa 45 ms je 10 Sekunden. Der Rest ist der Aufruf über NativeModBase, außerhalb des Spiels mit rund 0,1 µs gemessen und hochgerechnet. Bildrate mit und ohne Mod wurde nicht verglichen.


Mehrspieler mit Upgrades, Bäumen und Schienen am 30.12.2026, zwei Rechner, getrennte Teams, Ubisoft, NativeModBase 0.18.0. Die ersten vier Zeilen liefen mit einer Testvariante ohne Menü- und Vorschaufilter, damit verbotene Befehle wirklich gesendet werden. Die übrigen liefen nach gemeinsamem Neuladen mit der normalen Fassung.

| Test | Ergebnis |
|---|---|
| Verbotener und erlaubter Baum, von beiden Rechnern | Verbotener auf beiden Rechnern abgelehnt, erlaubter auf beiden angenommen |
| Verbotene Schiene, von beiden Rechnern | Auf beiden Rechnern abgelehnt, nichts gebaut, kein Material verbraucht |
| Rückstufung von Wohnhäusern, von beiden Rechnern | Verbotene auf beiden Rechnern abgelehnt, erlaubte ausgeführt |
| Upgrade vom Bauern- zum Arbeiterhaus verboten, Kontor-Upgrade erlaubt | Verbotenes schon beim Absender abgelehnt, der andere Rechner bekam keinen Befehl zu sehen. Erlaubtes von beiden Rechnern ausgeführt |
| Partie mit geänderten Regeln gemeinsam neu laden | Beitritt ohne Mod-Hinweis, neue Regeln gelten |
| Nächste Kontorstufe verboten, von beiden Rechnern | Kein Upgrade |
| Schienen nur auf einer Insel erlaubt (`path=`) | Dort gebaut, auf der Insel des Mitspielers nicht auswählbar |

Viermal wurden alle Spielobjekte beider Rechner zur selben Spielzeit verglichen, zuletzt 6126. Es gab nie einen Unterschied, keine Desync-Meldung und `shared_faults=0`. Straßen und Schienen sind in diesem Vergleich nicht enthalten. Hochhaus-Upgrades blieben ohne Aussage, weil auch das erlaubte nicht ausgeführt wurde.

## Offen

- Steam-Version im Spiel
- Mehrspieler: längere Partien, Hochhäuser, Mitspieler im selben Team mit Upgrades, Bäumen und Schienen
- Der Spielstand merkt sich die Regeln nicht. Ohne Mod gilt wieder Vanilla
