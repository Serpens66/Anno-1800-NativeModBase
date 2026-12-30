# NativeFixes Testlabor

Nur für ein isoliertes Wegwerfprofil. Der Testmod verändert globale Geschosse, Statuseffekte, Piraten, Fortschritt, Forschung und Gebäude. Keine normalen Spielstände öffnen oder überschreiben. Anno kann benannte Teststände in die Cloud übernehmen. Die privaten Messdateien und Spielstände bleiben lokal im Arbeitsordner.

## Lokale Nachprüfung am 24.12.2026

Alle sieben Hauptfunktionen wurden gezielt ausgelöst. Die folgenden drei Proben ergänzen die erste Runde. Getrennte Setups vermeiden, dass erhöhte Trefferpunkte oder andere Geschosse die Originalfälle verändern. Die neue Hauptversion enthält den geprüften Händlerweg (43 ModOps auf 44 Vanilla-Assets). Die alte Version liegt unter out/v1. Beide verwenden dieselbe ModID, deshalb immer nur eine einsetzen.

### Angriff auf Cartholme ohne XML-Mod

Quelle ist die lokale Kopie von „Bugs vanilla/AI flees from canon blueprints.zip“. Im Original [Vanilla AI attacks](out/bug26/Vanilla%20AI%20attacks.a7s) während des laufenden Angriffs über Arbeiter, Kleiner Hafen, Kanonenturm im Blaupausenmodus sechs Pläne neben dem Kontor setzen. [Positionen](out/bug26/plans.png). Wiederholbarer Einstieg für beide Vergleichsläufe ist [Plans.a7s](out/bug26/Plans.a7s). In getrennten Spielstarts allein Blueprint wechseln. Nach Segel setzen auf Normal etwa 45 Sekunden warten, pausieren und speichern. Die Zeitfenster sind vergleichbar, aber nicht tickgenau synchronisiert.

| Zustand | Auftrag der beiden Schiffe auf 36567351560766 | Trefferpunkte am Ziel |
|---|---|---|
| Ausgang | beide aktiv | 3.212 |
| [Blueprint aus](out/bug26/Off.a7s) | beide 0, zweites Schiff hat ein anderes automatisches Ziel | 2.880 |
| [Blueprint an](out/bug26/On.a7s) | beide aktiv | 1.047 |

Im aktiven Vergleich meldete Prozess 624 vor dem Verlassen 2.988 Ablehnungen der Zielberechtigung. Kein Veto bei Stärke oder Gefahr. Der Unterschied ist für diesen Fall belegt. Daraus folgt keine allgemeine Erklärung aller KI-Rückzüge.

### Automatische Zielwahl

Nur [RangeProbe](../Fleet200/RangeProbe/) als XML-Mod einsetzen. Lokale Kopie Fleet200LOSBase.a7s aus LabRange26 im [Profilarchiv](out/bug26/profiles.zip) laden, ohne neuen Befehl auf Normal laufen lassen. Prozess 56256, Schritt 7704, Fregatte 8589934796. Die Suche verwarf das blockierte Ziel 9227916052124403176, wählte 9225664252310716488 und bestätigte zweimal die Sicht. Die Variante für weit entfernte Inselgebäude wurde dabei nicht ausgelöst.

### Flak und Items

Mit dem Hauptmod den frühen Stand ItemsStart aus LabItems26 verwenden. [Händlerweg](out/items2.md). Bei Archibald beide Items kaufen. Beide landeten direkt in den Sockeln. Mörser per Rechtsklick aus dem Sockel nehmen. In der Fracht wirft Rechtsklick das Item über Bord. Flak und Kanonenboot gemeinsam am eigenen Hafen markieren und Piraten-Kanonenturm angreifen. [Passive.a7s](out/bug26/Passive.a7s) ist der direkte Wiedereinstieg. Beide haben den Auftrag auf 9227916052124403173, Abstand der Flak rund 17 Einheiten. Im Save liegt 111126 im SocketContainer, 192164 im SlotContainer. Beim Anflug stieg der Flak-Zähler von 0 auf 410. [Aufrührer](out/bug26/passive.png) und [Angriff](out/bug26/mixed.png).

Aufrührer aus dem Sockel nehmen, [Mörser](out/bug26/mortar.png) per Drag-and-drop aus der Fracht in den Sockel ziehen. Anklicken und nahe Wasserfläche wählen. [Vor dem Einschlag](out/bug26/shot0.png), [Explosion](out/bug26/shot2.png), [Wasserfontäne](out/bug26/shot4.png). Die Aktion funktioniert. Schaden am Turm lässt sich bei gleichzeitigem Beschuss nicht isolieren. Ein positives reguläres Luftziel bleibt eine ergänzende Kontrolle.

### Auswertung und Multiplayer

Ab Workspace-Wurzel mit dem konfigurierten Python zuerst `python -B Native/ModDrafts/FixLab/tools/check.py` und dann `python -B Native/ModDrafts/FixLab/tools/compare.py`. Letzteres nutzt den lokalen Spielstandleser von Fleet200 und anno-toolbox. Die Originalarchive wurden nur gelesen. Testprofile und Messungen sind privat archiviert. Anno zeigte beim Itemtest Autosave 1 als Cloud-Speicherstand. Der Rückbau betrifft die lokale Installation.

Die drei Spielstände sind Singleplayer-Fälle. Für den gemeinsamen Test den Hauptmod auf beiden Rechnern verwenden und alle sieben Optionen einschalten. Eine neue Koop-Partie mit KI-Gegner und Piraten anlegen. Die Schritte für Module, Forschung, Items und Gefecht wie unten ausführen. Für die Blaupausen während eines echten KI-Angriffs speichern und Pläne setzen. Die 200er-Probe ist eine separate Geometriekontrolle. Kein Übertragen von Einzelspielerdateien als angebliche Koop-Stände. Für gleiche Ereignisse die Simulationsschritte und Objekt-IDs vergleichen. Eine pauschale Multiplayerfreigabe folgt aus den lokalen Läufen nicht.

## Aufbau der ersten Runde

Nur [Serp_FixLab](Serp_FixLab/) als XML-Mod einsetzen. Alle zwölf Gameplay-DLCs, neues freies Spiel, große Archipelkarte mit Seed 6172, Karte aufgedeckt, keine KI-Mitspieler, mittlere Piraten, Kontor, Flaggschiff und hohes Startkapital. Der Start enthält zusätzlich zwei Kanonenboote und einen Flakmonitor. Im beobachteten Lauf hieß die Startinsel Cazaux. Die höheren Trefferpunkte im Test-XML werden im Spiel auf 32.767 begrenzt. Keine Zeitprognosen aus den XML-Werten ableiten.

Lokaler Lauf vom 24.12.2026 mit Ubisoft, NativeFixes 0.8.0, allen sieben Optionen aktiv, privatem Messhost und 24 aktiven Hooks. Keine geänderten Release-Vorgaben. Der XML-Mod allein zeigt die Spielsituationen. Für die Zähler ist der private Messhost nötig.

## Erste Runde mit Version 1 und damalige Prüfgrenzen

1. **Blueprint**. Im Bauernmenü zwei Geschützstellungen (1010522) als Blaupausen und eine regulär bauen. Speichern und neu laden. Eine Blaupause über den Hausknopf ausbauen, die andere auswählen und Entf drücken. [Zwei Pläne](out/runs/TwoPlans.a7s) ist die lokale Kopie des Sitzungsspeichers vor dem Ausbau. Beim Laden zwei inaktive Anfragen mit Plan-Flag, beim Ausbau eine weitere und eine aktive ohne Plan-Flag, beim Löschen eine letzte inaktive. Kein Veto erwartet oder gemessen. Die separate Variante in out/siege mit identischer ModID und 555 Reichweite nur anstelle des Hauptmods nutzen. Sie lieferte keinen Angriffsnachweis gegen die Pläne. Ein echter Gegner muss die Blaupause zur Ziel- oder Stärkebewertung bringen. Den positiven Beleg liefert die Nachprüfung oben.
2. **ModuleParentSelection**. [Anleitung](out/parent.md). Itemtransfer 964 ohne Plattform aus dem Bauernmenü aufrufen. Dann 962 regulär bauen, abwählen, erneut 964 direkt aus dem Menü wählen und anbauen. Ein Treffer für Mod9 und erfolgreicher [Anbau](out/terminal.png). Neun Fehlversuche im gesamten Lauf sind nicht alle dem ersten Aufruf zuzuordnen. Post 966 dient als Vanilla-Kontrolle.
3. **FlakTargeting**. Bei Anne Harlow zuerst den Flakmonitor allein, dann zusammen mit einem Kanonenboot gegen einen Piraten-Kanonenturm 102449 befehlen. [Gemischte Auswahl](out/mixed.png). 338 Vetos, keine Aussage zur Schusszahl. Vor der Expedition durchführen. Die beim ersten Bauern vorgesehenen Items 111126 und 192164 waren im Frachtraum nicht sichtbar. Die Nachprüfung oben deckt beide Items ab.
4. **StatusChains**. Kanonenboot und Flaggschiff auf denselben Kanonenturm schießen lassen. [Phasen und Kontrollziele](out/effects.md). 121 Vetos und 121 abgeschlossene Entfernungen. Kein Beweis für jede einzelne Folgephase.
5. **LineOfSight**. Den gegenüberliegenden Turm hinter dem Inselrelief angreifen, dann auf die freie Seite fahren. Im Hauptlauf 290 sichtbare und 1.943 blockierte Prüfungen. Jede Blockierung hat eine Freigabeentscheidung mit gleicher Schrittzahl, Angreifer- und Ziel-ID. Kein automatischer Ersatzgewinner gemessen. Dafür separat ohne Auftrag ein verdecktes und ein freies Ziel gleichzeitig anbieten.
6. **NotificationIdentity**. Dasselbe Kanonenboot aus dem Gefecht ins offene Wasser schicken und innerhalb von 900 Sekunden Spielzeit einen anderen Turm angreifen. [Rückkehr](out/return.png). Ein Veto gemessen. Ton und Anzahl sichtbarer Meldungen separat prüfen.
7. **DlcSlotOrePersistence**. [Forschungsweg](out/ore.md). Marktplatz und Bauernhaus ans Kontor anschließen, Institut bauen, unter Naturbeherrschung die Änderung der Erzart erforschen. [Genehmigung](out/permit.png). Expedition in die Neue Welt abschließen und Caparaia besiedeln. [Vorher](out/runs/LabOreBefore.a7s) das [Heliumvorkommen](out/helium.png) wählen, Erzart anpassen, [Eisen](out/iron.png) bestätigen. [Danach](out/runs/LabOreAfter.a7s) getrennt speichern und laden. [Eisen nach dem Laden](out/reload.png), identischer Digest 17620925692508921063 und substitute 1386. Auch nach Neustart beobachtet. Das zweite Vorkommen dient als Kontrolle. Keine Objekt-ID aus dem Save belegt.

## Reproduktion der Messung

Alle Befehle ab Workspace-Wurzel mit dem konfigurierten Python und den lokalen Quelldaten. Keine automatische Installation.

- `python -B Native/ModDrafts/FixLab/tools/verify.py` setzt die fünf XML-Fragmente aus `src` zusammen und prüft das Ergebnis über xmltest auf 30 Vanilla-Assets. Mit `--siege` entsteht die optionale Reichweitenvariante. Der letzte Aufruf bestimmt den Inhalt von original.xml, patched.xml und xmltest.log.
- `python -B Native/ModDrafts/FixLab/tools/instrument.py` erzeugt eine private Quellkopie im zuvor freien Ordner Native/Documentation/out/fleet200-measure. Danach `./Native/ModDrafts/Fleet200/tools/build-measure.ps1`. Das Skript benötigt die vorbereiteten lokalen Abhängigkeiten und Native/ModDrafts/AnnoLos/tools/paired.py. Der Host zählt bestehende Entscheidungen. Keine Zähler fließen in die Simulation ein. Nur für isolierte Tests. Für jeden Lauf eine leere Messablage vorsehen, da die Dateien pro Prozess exklusiv neu angelegt werden.
- `python -B Native/ModDrafts/FixLab/tools/report.py Native/ModDrafts/FixLab/out/runs/lab-37416.bin` liest die 128 Byte der Hauptmessung. 42380 ist die Reichweitenvariante. Erst 52992 zählt die Gefahr getrennt nach Zustand. Gleichnamige Momentaufnahmen dieses Prozesses liegen in load und built. Option `--before` für Differenzen innerhalb desselben Prozesses. Die Daten sind kumulativ, beim Lesen im laufenden Spiel sind Zwischenstände möglich.
- `python -B Native/ModDrafts/FixLab/tools/check.py` prüft die gesicherten lokalen Nachweise einschließlich traces.zip und host.log-Auszug. [CTest](out/ctest.log) deckt separat 14 automatisierte Tests ab. Kein automatisches Ingame-Replay. Der erste Host liegt unter out/runs/first.asi, die erweiterte Fassung unter out/NativeModBase.asi.


## Koop mit allen sieben Optionen am 24.12.2026

Privater Ubisoft-Lauf mit zwei Rechnern, einem Spielstart je Rechner und derselben Testfassung. Die Einzelspielerprofile wurden im Mehrspielerfilter nicht angeboten. Deshalb neue gemeinsame Partie Die Furien (181C), beide Spieler in Team 1, Seed 6172, Archipel, Beryl und Piraten. Originale unverändert. Messungen unter [out/coop](out/coop/), lokaler Nachtest über `python -B Native/ModDrafts/FixLab/tools/coop_check.py beforeLoad`. [LabKoopErz](out/coop/LabKoopErz.a7s) erfordert denselben Testmod, die DLCs und NativeFixes. Der Stand ist nach dem Gefecht entstanden. Anno zeigte Autosave 7 als Cloud-Speicherstand.

- Cazaux. Plattform und Item-Terminal per Baumenü gebaut. Der Client sah das Limit von einem Terminal pro Insel. Nach Abriss allein des Anbaus am Host konnte der Client über 964 die Plattform automatisch auswählen und das Terminal wieder anbauen. Je ein Treffer, sieben weitere erfolglose Suchvorgänge am Host, null beim Client.
- Vier Geschützpläne am Hafen führten je Rechner zu vier inaktiven Anfragen. Weder der Krieg mit Beryl noch ein eigener Mörserschuss auf die Pläne belegte einen Ausschluss. Der positive KI-Vergleich bleibt ein lokaler Test.
- Calamity Cove. Drei Schiffe mit Auftrag auf Turm 9227914127979054564 in Autosave 2. Der Flakmonitor mit Aufrührer erreichte 112 Vetos. Nach Umrüstung war eine Mörseraktion mit sichtbarem Einschlag möglich. Nach Rückzug und Wiedereintritt je ein Veto für Benachrichtigungen. Je 99 Kettenvetos und 99 Löschungen. Keine Aussage zu einzelnen Treffern oder Ton.
- Vor dem Laden exakt 3688 identische Einträge einschließlich Schritt und IDs. 1703 blockierte und 282 freie Primärprüfungen, 1703 Freigabeentscheidungen. Keine erfasste alternative Zielwahl. Zwischenstand newworld mit 2974 gegenüber 2978 vollständig in beiden späteren Reihen enthalten. Die kumulativen Zähler werden getrennt ausgelesen. Lokale UI-Aufrufe müssen nicht gleich sein.
- Neue Welt. Auf Don Galoche den Heliumeinschluss nach Forschung auf Eisen ändern. Beide Ansichten zeigten Eisen. Beide Logs enthielten einen Eintrag beim Speichern mit snapshot_digest 4994433364592694302 im MP-Modus. Vor dem Laden je null Desync- und Fatal-Meldungen, je 23 Fehler einschließlich je einer Verbindungsfehlermeldung. Ein Statusabruf am Lenovo scheiterte kurzzeitig, die anschließende Abfrage gelang. Die Ergebnisse sind auf diesen Lauf begrenzt.

### Gemeinsames Neuladen von LabKoopErz

Beide Prozesse blieben aktiv. Nach der erneuten Einladung meldeten beide read_digest 4994433364592694302 und substitute 1386. [Host](out/coop/reloadIron-H.png) und [Client](out/coop/reloadIron-C.png) zeigten Eisen an derselben Stelle. Inaktive Plananfragen kumulativ jeweils 4 vor Laden, 12 nach Wiedereinstieg, 13 nach Ausbau und 14 nach Löschen des Nachbarplans. Beim Ausbau stieg der Zähler aktiver Anfragen ohne Planflag in der Kategorie other auf beiden Seiten von 552 auf 553. Andere inaktive Anfragen unterschieden sich nach dem Wiedereinstieg um sechs. Ursache offen.

Keine Desync- oder Fatal-Meldung. 27 Fehler am Host, 30 am Client einschließlich vier neuer OnBigDataFractionMessage-Einträge. Gleicher Zuwachs in der früheren Messung all-seven, genaue Meldungen im Watcher nicht enthalten. Die 3688 Kampfereignisse stammen aus der ersten Sitzung. Nachprüfung mit check.py beforeLoad afterLoad. Alle Rohspuren in records.zip. Spiele beendet, Testinstallation zurückgebaut und Lenovo-Fensterprofil wiederhergestellt.
