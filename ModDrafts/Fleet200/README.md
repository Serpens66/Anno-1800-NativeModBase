# Fleet200LOS – Singleplayer-Test, 24.12.2026

Das Spielprofil Fleet200LOS wurde nach Abschluss am 30.12.2026 gelöscht. Zum Wiederholen die Kopie Fleet200LOSBase.a7s aus diesem Ordner in ein neues Testprofil legen und ausdrücklich laden. Fortsetzen lädt den letzten Ergebnisstand. SHA-256 3d8a32fb9c751c8e190af6810bb46ed6455b20a70483311567da066a8c30a78b. Das Spiel hat den Stand ohne Erzeugungsmod neu gespeichert und beide Male erfolgreich geladen. Die Mod-ID Serp_Fleet200Setup ist in den vier entpackten Teilen des Ausgangsstands nicht mehr enthalten. Bei abweichenden eigenen Mods die Modauswahl beachten.

Freies Spiel, Seed 1297, Archipel, aufgedeckte Karte, keine KI-Mitspieler, Händler aktiv, Piraten mittel, alle zwölf Gameplay-DLCs in der Auswahl aktiv. Die mitgelieferte Modvorlage Fleet200Setup ist nur zur Neuerzeugung nötig. Sie erweitert die Startliste Flaggschiff bzw. Kriegsflotte in DifficultySettings 2002450 und erhöht das große Startkapital auf 10 Millionen. Dieser Lauf verwendete Flaggschiff mit Standardkontor. Der Seed allein reproduziert weder die Positionen noch den laufenden Auftrag.

## Vergleich wiederholen

1. Eigene Mods getrennt halten. Für A ohne ASI-Loader starten. Für B NativeModBase 0.13.0 und NativeFixes 0.8.0 mit ausschließlich LineOfSight=1 verwenden. Nach jedem Wechsel ganz neu starten.
2. Dieselbe Base laden, Segel setzen, nach etwa zwei Sekunden Normal wählen. Die Schiffe haben schon ihren Angriffsbefehl. Keine weiteren Befehle erteilen. Kamera auf Calamity Cove belassen.
3. Bei 15, 30, 45 und 60 Sekunden nach dem Klick auf Segel setzen Bilder aufnehmen. Nach 65 Sekunden über Escape pausieren und unter einem neuen Namen speichern. Keine Ergebnisdatei als Ausgangsstand verwenden.
4. Zur lokalen Prüfung vom Workspace aus mit Python 3.12 und der benachbarten Anno Toolbox aufrufen. Das Skript ist auf den Aufbau dieser Teststände und die erste Session zugeschnitten.

    python -B Native/ModDrafts/Fleet200/tools/count.py <Spielstand.a7s> <Ergebnis.json>

## Befund

200 eindeutige Schiffs-IDs, davon 1 Flaggschiff, 99 Kanonenboote und 100 Fregatten. Alle 200 mit InvokedByHuman=1 und TargetObjectID 9224538352403873935. Startentfernung zum jeweils nächsten Geschütz 95 bis 187 Koordinateneinheiten. Anne Harlow besitzt 3 Puckle-Geschütze (102448), 6 Kanonentürme (102449) und 1 schweres Geschütz (102450). Der Zielbefehl betrifft ein Puckle-Geschütz.

| Nach 65 s | Vanilla | NativeFixes |
| --- | ---: | ---: |
| Flaggschiffe | 1 | 1 |
| Kanonenboote | 98 | 99 |
| Fregatten | 98 | 97 |
| Geschütze mit IsDead=1 | 5 | 5 |
| CPU-Sekunden des Spiels bis Sekunde 60 | 212,64 | 214,30 |

Beide Male wurden zwei Puckle-Geschütze und drei Kanonentürme zerstört, darunter das befohlene Ziel. Der ursprüngliche Befehl war am Ende bei keinem Schiff mehr vorhanden. Der exakte Zeitpunkt der Auftragsauflösung bleibt offen. Verbliebene Trefferpunkte und automatische Ziele unterscheiden sich. Die CPU-Werte umfassen das gesamte Spiel einschließlich Rendering und Laden nach dem Klick. Ein Durchlauf je Konfiguration nach Wanduhr ohne Abgleich der Simulationstakte erlaubt keine belastbare Zuordnung der Differenz zu NativeFixes. Die aktiven Hooks belegen keine bestimmte Zahl an Ausweichschüssen. Keine Multiplayer-Aussage.

Lokale Nachweise unter out mit host.log, je vier Bildern, CPU-Protokollen und den gefilterten Objektlisten Base, Vanilla und Native. Die Ergebnisstände Fleet200LOSVanilla und Fleet200LOSNative befinden sich im Spielprofil. Frühere Zwischenstände vor Base können den Erzeugungsmod anfordern. Das Spiel zeigte für den jeweils neuesten Stand die normale Cloud-Kennzeichnung an. Es wurde keine Cloud-Einstellung geändert.

## Messung blockierter Sichtlinien am 24.12.2026

Drei weitere Hintergrundläufe mit derselben Base und demselben 65-Sekunden-Ablauf. Nur die temporäre Hostkopie enthält Messcode. Trace misst die zusätzlichen Aufrufe von NativeFixes, Detail außerdem den letzten Vanilla-Sichttest der sekundären Zielsuche. Control leitet die beiden Entscheidungen unverändert an Vanilla und beobachtet nur den letzten Test. Das ist eine instrumentierte Kontrolle. Das ursprüngliche Vanilla-Experiment bleibt separat.

| Sekundäre Vanilla-Suche | Kontrolle | Mit Sichtfix |
| --- | ---: | ---: |
| Sichtprüfungen durch Schiffe | 177 | 302 |
| Davon erfolgreich | 126 | 137 |
| Sichtprüfungen durch Geschütze | 0 | 2935 |
| Davon erfolgreich | 0 | 21 |
| Summierte Zeit dieser Sichtprüfungen | 0,1633 ms | 26,0395 ms |

Ein Erfolg am Aufrufer CF68AD führt zu CF6911. Der Start einer Flugbahn oder ein Treffer ist damit nicht belegt. Die Differenz von 32 erfolgreichen Verzweigungen ist ein Vergleich der Gefechte. Einzelne Aufrufe sind keiner bestimmten vorherigen Freigabe zugeordnet. 25,8475 ms entfallen auf die Geschütze. In einem gleitenden Fenster von 10 ms nach Startzeit lagen maximal 104 Aufrufe beim höchsten Zeitbetrag von 1,6557 ms. Das ist keine Framezeit. Der Messwert umfasst weder die Suche vor dem Sichttest noch die eigentliche Schussabgabe.

Die 271 direkten Sichtprüfungen des Fixes kosteten im ersten Lauf zusammen 0,1419 ms und in Detail 0,1482 ms. Im ersten Lauf Median 0,1 µs, P95 0,9 µs, Maximum 28,1 µs. Bei 242 planmäßigen Prüfungen des Hauptziels war die Sicht 213-mal blockiert. 133 Freigaben betrafen Schiffe, 80 Geschütze. Bei 29 automatischen Erstwahlen waren zehn Sieger blockiert. Acht Listen hatten neun, zwei hatten acht Einträge. Keine andere Position lag im aktuellen Reichweitenkreis. Null Ersatzprüfungen und null dauerhafte Wechsel durch den Fix. Das Limit von 16 war hier irrelevant.

Die beiden Messläufe mit Fix stimmen für Ereignistyp, IDs, Ergebnis und Reihenfolge der gemeinsamen Messpunkte überein. Alle 207 gefilterten Objektberichte stimmen mit dem früheren NativeFixes-Lauf überein. Control hat dieselben IDs wie der frühere Vanilla-Lauf, jedoch 171 abweichende Positionen und je zwei Abweichungen bei Schusszeitfeldern, Trefferpunkten und letztem Schaden. Wanduhr statt identischer Simulationstakte. Kein Desync-Nachweis. Die Ergebnisse unterstützen keinen zeitbasierten Abbruch. Nächste Lastprüfung an Geschützen mit vielen Schiffen, zusätzlich Fälle mit mehreren tatsächlich in Reichweite liegenden Erstwahlkandidaten. [Technische Messnotizen](out/timing-notes.md).

## Nachprüfung vom 24.12.2026 mit 1.000 Schiffen

[Fleet1000LOSBase.a7s](Fleet1000LOSBase.a7s) hat SHA-256 `c8d4fa31b1d9b0cd566f7c25d714cd8286d02c58f2b2721e9291bdc7eb08955a`. Lokaler Einzelspieler, Seed 1297, aufgedeckte Karte, keine KI-Mitspieler. [Fleet1000Setup](Fleet1000Setup) nur zur Erzeugung mit Startflotte OneShip und erhöhtem Startkapital. Alle Schiffe gemeinsam auf Harlows Puckle-Geschütz 9224538352403873935 angesetzt. Vor dem Gefecht RouteE ohne Setup-Mod geladen, fortgesetzt und als Base neu gespeichert. Kein Setup-Mod-ID-Text in den vier entpackten Teilen. Base hat 500 Fregatten, 499 Kanonenboote und ein Flaggschiff. Alle 1.000 haben InvokedByHuman=1 und dasselbe Ziel in TargetObjectID und AutoAttackID. Noch keine Treffer, nächste Entfernung rund 395. Die Insel hat drei Puckle-Geschütze, sechs Kanonentürme und ein schweres Geschütz.

Zum Nachspielen Base mit unveränderten Waffenwerten laden und ohne neue Befehle bis über die Zerstörung des gemeinsamen Ziels hinaus laufen lassen. Die folgende Messung stammt vom ursprünglichen Anmarsch mit Setup, vor der Neuerstellung von Base. Messaufbau wie Detail, ASI SHA-256 `cb5a27f3a0a100a72062c489c10253ad793658affd67addd9696f61e248eb739`. WaveC.trace ist kumulativ, inklusive Anmarsch und mehrerer Phasen mit verschiedenen Geschwindigkeiten und Speicherpausen. Keine 65-Sekunden-Vergleichsmessung. Lokale Auswertung mit `python tools/fleet_stats.py WaveC LargeOrder` bzw. `python tools/fleet_stats.py Detail Base`. Für Teilintervalle als drittes Argument den früheren Trace-Namen angeben, das Skript prüft den gemeinsamen Anfang.

Die Formation verteilt die Schiffe sehr weit. Bei Entry war erst eine Fregatte innerhalb von 100 Einheiten. Bei Large65 waren es noch 999 Schiffe mit demselben Befehl. Bei Wave war das Ziel zerstört, 994 Schiffe übrig, davon 93 innerhalb von 100 Einheiten. WaveB hatte 989 Schiffe, WaveC noch 965 und vier zerstörte Geschütze. Die Entfernung dient als Maß für die Dichte, nicht als Waffenprüfung. Die 1.000 gleichzeitigen Befehle ergaben keine 1.000 gleichzeitigen Schützen.

### Was die Geschütze tatsächlich prüfen

Von 5.811 Ereignissen bis WaveC waren 490 direkte Sichtabfragen des Fixes (0,4015 ms zusammen), darunter 448 beim Feuern mit 412 Freigaben, 41 automatische Erstziele und eine Alternative. Ein Erstzieltest kam von einem anderen Angreifer außerhalb der gefilterten Objektliste. Von neun blockierten Erstzielen hatten acht keine Alternative im Reichweitenkreis. Zwischen Wave und WaveB prüfte Fregatte 8589935211 zuerst Kanonenturm 9227916052124403172 ohne Sicht, dann 9227916052124403175 mit Sicht. Ereignis 5 bestätigt die Rückgabe des zweiten Ziels nach zwei Prüfungen. Die Dauer der anschließenden Bindung und ein Treffer sind offen.

| Vanilla-Ausweichfeuer | Detail mit 200 | Bis WaveC mit 1.000 |
| --- | ---: | ---: |
| Geschützprüfungen / freie Sicht | 2935 / 21 | 4695 / 99 |
| Geschütze / gerichtete Paare | 7 / 331 | 9 / 317 |
| Paare mit wechselndem Ergebnis / zunächst blockiert, später frei | 8 / 6 | 14 / 8 |
| Sichtzeit Geschütze | 25,8475 ms | 29,1607 ms |
| Davon Abfragen ab 10 µs | 1227 in 23,9189 ms | 1320 in 26,2155 ms |
| Schiffsprüfungen / freie Sicht | 302 / 137 | 205 / 101 |

Im großen Lauf summierten sich die 4.900 Vanilla-Sichtprüfungen auf 29,2980 ms. Im teuersten gleitenden 10-ms-Fenster nach Startzeit lagen 73 Aufrufe mit zusammen 1,5053 ms. Das ist weder die Framezeit noch der Aufwand für die komplette Zielsuche. Bei Detail entfielen 1568 und 1033 Geschützprüfungen auf nur zwei Schützen. Unmittelbar auf eine Freigabe folgende Sichtprüfungen desselben Geschütz-Ziel-Paares kosteten bei Detail insgesamt 0,0026 ms (17), bis WaveC 0,0313 ms (155). Benachbarte Aufzeichnungen belegen keinen gemeinsamen Simulationstakt.

[Native Analyse der beiden ausführbaren Dateien](../../Documentation/reverse-engineering/secondary-sight-20261224.md). Die Vanilla-Schleife geht bis zum ersten Erfolg oder Listenende. Der Sichtcache gehört dem Ziel. Ein fahrendes Schiff kann seine Rasterzelle wechseln. Ob tatsächlich expandiert wurde, verraten die Messzeiten allein nicht. Keine negative Liste über mehrere Takte, keine Kürzung oder Umsortierung der Ausweichziele und kein Abbruch nach lokaler Laufzeit. Für die MP-Bewertung fehlen zeitlich abgeglichene Simulationstakte und Ergebnisfolgen auf beiden Rechnern.

### Kontrollierter Reichweitentest mit 200 Schiffen

Nur [RangeProbe](RangeProbe) zusätzlich zu Detail aktivieren. Der Test ändert AttackRange der Fregatte 100439 von 55 auf 95. Fleet200LOSBase laden und denselben 65-Sekunden-Ablauf verwenden. Auswertung mit `python tools/fleet_stats.py Range Base`. Die Änderung betrifft auch den Kampfverlauf. Der Test soll Alternativen erzeugen, er eignet sich nicht als Vanilla-Leistungsvergleich.

296 automatische Erstzielprüfungen, davon 247 blockiert. In 168 dieser Folgen wurden mindestens zwei Alternativen geprüft, maximal sechs. Von 583 Alternativprüfungen waren 582 blockiert. Drei Listen ohne Alternative im Radius, einmal fehlte die Attackable-Auflösung einer Alternative und der ursprüngliche Sieger blieb erhalten. Fregatte 8589934796 wechselte vom verdeckten Puckle-Geschütz 9227916052124403176 zum sichtbaren Kanonenturm 9225664252310716488. Die nächsten zwei planmäßigen Hauptzielprüfungen derselben Fregatte bestätigten dasselbe sichtbare Ziel. Kein Nachweis für die Wahl unter mehreren gleichzeitig sichtbaren Alternativen, für das Verhalten am Limit von 16 oder für den Fernzweig.

1.954 direkte Sichtprüfungen in 0,7814 ms zusammen. 7.696 sekundäre Vanilla-Prüfungen in 36,1999 ms, davon 34,9413 ms durch Geschütze. Höchste Summe in 10 ms war 1,7874 ms bei 120 Aufrufen. Alle drei Messungen blieben deutlich unter der Puffergröße. Die Testinstallation wurde entfernt und der ursprüngliche Mods-Ordner mit 13 Einträgen wiederhergestellt. Die Testprofile und Spielstände blieben erhalten.
