# UniqueType im Einzelspieler, 24.12.2026

## Schnelle Einzelspielertests

Vor jedem Lauf mit voraussichtlich mehr als einer Minute Wartezeit die aktuelle [Anleitung für schnelle Spieltests](../../../SharedMods/Documentation/recipes/fast-ingame-tests.md) lesen. Für alle folgenden Versuche zuerst den [Profilschutz](out/profile-check/README.md) klären und prüfen. Keine zufällige Profilanlage. Nur stumm auf dem isolierten Hintergrunddesktop testen. Die älteren Abschnitte beschreiben bereits abgeschlossene Versuche.

1. Bevorzugt eine Kopie eines eindeutig getrennten Teststands mit passendem Zustand verwenden. Für die Elternauswahl genügt eine bestehende Plattform 962. Den direkten Bau von 964 ohne Vorauswahl und das Speichern und Neuladen selbst ausführen.
2. Für Radiuskategorien eine freie Fläche und zwei freigeschaltete Gebäude vorbereiten. Im Kreativmodus zuerst an einem Vanilla-Paar prüfen, ob die Platzierungsregel noch greift. Andernfalls einen normalen Teststand mit gezielten Freischaltungen verwenden. Gleiche und verschiedene Kategorien innerhalb der Radien sowie genau an der Grenze vergleichen.
3. Lua oder XML nur für die Vorbereitung einsetzen. Bei ItemAllocation darf ein direkt belegter Sockel den Zustand für einen Ladetest liefern. Für die Prüfung der Zulässigkeit das Einsetzen selbst über den normalen Spielpfad testen. Nach jeder Wartezeit die ts-Objekte neu abfragen.
4. Nach zwei wirkungslosen Befehlen den Weg wechseln. Falls nötig die Vorbereitung im Testmod verkürzen. Nur als letzte Möglichkeit bei höchster Geschwindigkeit warten und nach einer Minute den Fortschritt im isolierten Fenster prüfen.
5. Im Protokoll die beschleunigte Vorbereitung und die tatsächlich geprüften Spielaktionen getrennt benennen. Neue im Spiel bestätigte Befehle in der verlinkten Anleitung ergänzen.

Für GUIDRegionReplacements erst nach Freigabe des Spielpfads eine Kopie mit vorbereiteten Sitzungen und freigeschalteten Gebäuden verwenden. Die Testmod setzt unterscheidbare Texte und Ersatzgebäude für einen Vanilla-Fall, einen nur in der neuen Region vorhandenen Eintrag und einen leeren Eintrag. Alle drei Fälle im selben Lauf vergleichen. Den angezeigten Text und die tatsächliche Gebäudeauswahl vor und nach dem Neuladen getrennt prüfen. Weder den Zieltext direkt zuweisen noch das erwartete Ersatzgebäude per Lua erzeugen.

Für SocketExclusiveGroup nach Freischaltung einen Teststand mit leerem Gebäude und mindestens zwei geeigneten Sockeln kopieren. Drei verschiedene Items mit derselben zulässigen Allocation ins Lager legen. Zwei teilen eine neue Gruppe, das dritte gehört zu einer anderen. Die Gruppentexte müssen sich von den Allocation-Texten unterscheiden. Zuerst eine Vanilla-Gruppe mit verschiedenen GUIDs prüfen. Danach das erste Testitem einsetzen, das zweite und dritte nacheinander über die reguläre Oberfläche versuchen und die Texte vergleichen. Nach Speichern und Neuladen wiederholen. Keine direkte Sockelbelegung für diese Prüfung verwenden.

Für Region eine vorbereitete Kopie mit freigeschalteten Wegen und einer kurzen freien Strecke verwenden. Als Kontrolle denselben Weg zuerst in einer Vanilla-Region ziehen. Die Testmod darf Baumaterial und Freischaltungen vorbereiten. Region, Gebäudeauswahl und Wegbau müssen über die zu prüfenden Spielpfade laufen. Die gewählte Gebäude-GUID vor und nach erneutem Laden messen. Den Vergleich der zehn Listen und die Fehlerprobe vor dem Spielstart mit [dem regionalen Testhost](out/trial-host/README.md) ausführen. Die dortige Aktivierung gilt nur für isolierte Programmkopien.

## Dynamische Registrierung am 24.12.2026

[Startmessung](out/loader/order2.log) und [beide Kontrollflussprüfungen](out/review/transition.py) belegen den zweiten Durchlauf. Vor dem Registry-Neustart nach bereits erfolgter Leerung gab es vier vorzeitig beendete Starts, auch mit kurzem Namen. Die [lokale Diagnose](out/dynamic/failed.log) zeigt den Nullzugriff bei 25E1A57. Diese Variante und der Diagnosebeobachter gehören nicht zur aktiven Lösung. Die Registrierung erfolgt jetzt beim Rücksprung A6B56 auf dem Loaderthread, während die bisherige Registry noch vorhanden ist.

1. Nur im Wegwerfprofil mit Reich der Lüfte testen. Serp_EnumLab mit [enums.xml](out/dynamic/enums.xml) im Hauptordner und [assets.xml](out/dynamic/assets.xml) unter data/config/export/main/asset betreiben. Der letzte Prozessabschnitt im [kumulativen Hostlog](out/dynamic/host.log) gehört zum erfolgreichen Test. Drei physische Hooks, zwei gültige Namen, drei abgelehnte Einträge. Nur [eine aktive Testmod](out/dynamic/mod-loader.log).
2. Im freien Spiel Normal die Plattform 962 errichten und über den direkten Baumenüeintrag 964 ohne Vorauswahl [die Zuordnung prüfen](out/dynamic/selected.jpg). Abbrechen, manuell speichern, [erneut laden](out/dynamic/reloaded.jpg) und das [Terminal anbauen](out/dynamic/built.jpg). Kein Vollausbau. Die manuelle Sicherung wurde in der Spieloberfläche als Cloud-Speicher angezeigt.
3. [Archivprüfung](out/dynamic/records.txt) mit read.py. Bei Groggi Gruggoz Objekt 36567351558146, Vanilla 41 und neuer Wert 68, im Sitzungsbackup zusätzlich 964 mit ID 43. Gleiche Modauswahl im gleichen Prozess. Kein gespeichertes Modverzeichnis in diesem Versuch. Drei Teststände lokal archiviert. Spielinstallation und 13 vorherige Mod-Einträge mit Zeitstempeln wiederhergestellt. Watcher idle ohne restorePending. Keine Änderung der Cloud-Einstellungen.

    NativeModBase.asi          09A32A46658BE0DDFFDAA3E4EE5247F76D4317A3F8105ECB693DDD1AED1D744F
    NativeEnumExtensions.dll  49C6F03CBB6C1A76C54EF77395332E0B2EDB28DCE56B6291C4123F77C7D43F12

## Automatische Elternauswahl, zweiter Build

Nur Ubisoft 34203 live. Steam 34201 mit beiden Originalfunktionen offline geprüft. Der [Profilvergleich](../../Documentation/reverse-engineering/enum-profile-comparison.md) und die lokalen Prüfungen zu [Loader](out/loader/A2.md) und [Spielstand](out/persistence/README.md) grenzen die dynamische Registrierung ein. Die folgenden Tests verwenden feste Werte.

1. Im isolierten Testordner [assets.xml](out/parent/assets.xml) statt der bisherigen Datei verwenden. Nur NativeEnumExtensions mit dem zugehörigen Host laden. Im [Hostprotokoll](out/parent/host.log) vor der ersten Nutzung beide aktiven Fähigkeiten, den frühen Tabellentausch und einen Hook kontrollieren. Die [Modliste](out/parent/mod-loader.log) muss das Testpaket enthalten.
2. Neues freies Spiel mit Reich der Lüfte, wenig Hilfe und normaler Schwierigkeit. Im Bauernmenü Plattform 962 bauen. Baumodus verlassen. Ohne manuelle Plattformauswahl direkt 964 auswählen. Die [Markierung](out/parent/direct.jpg) muss an der Plattform erscheinen. Abbrechen, manuell speichern und neu laden.
3. [Direktaufruf nach dem Laden](out/parent/reloaded.jpg) wiederholen und [Terminal 964 anbauen](out/parent/placed.jpg). Der Menüeintrag zeigt 1/1. Der [Vanilla-Aufruf für 966](out/parent/vanilla.jpg) findet dieselbe Plattform. Auch der [Kontrollbau](out/parent/control.jpg) erreichte 1/1. Achtung, beim Vollausbau zeigte Ubisoft Connect den Erfolg „DLC: Voll funktionstüchtig“ an. Künftig bei kontogebundenen Tests vor dem Vollausbau abbrechen, sofern dieser Effekt unerwünscht ist.
4. Über Speichern und Verlassen beenden. Im lokalen Profil Nellie Farquhar ergab [read.py](out/read.py) im manuellen Stand und im Sitzungsbackup [dieselben Werte](out/parent/records.txt) für 962 mit Objekt-ID 36842229465090 und den beiden WORD-IDs 41 und 65. Das Backup enthält zusätzlich 964 und 966 mit ihren eigenen IDs 43 und 42.
5. Alle drei lokalen Teststände nach Hashvergleich archiviert. Mod-Ordner mit 13 Einträgen und ursprünglichen Zeitstempeln wiederhergestellt. Watcher idle, restorePending false. Keine Änderung der EXE. Keine Aussage über die Entfernung von Cloud-Kopien oder Kontoeffekten.

    NativeModBase.asi          DEDF00CCF8A5E3506DB9FEE172F5846C429CA522167790875403E120881E4038
    NativeEnumExtensions.dll  DB592C5951B572A17C97942D84056FB82D84B9533EF28FC0205012B43DC85E5E

## Frühere Bereichstests, erster Build

Lokaler Versuch zum [Modul und Prüfbericht](../../NativeEnumExtensions/README.md). Nur Wegwerfprofile verwenden. Anno zeigte beim ersten Profil das Sitzungsbackup als Cloud-Speicher an. Die beiden lokalen Profile liegen unter out. Keine Kontoeinstellungen ändern. Keine Spielstände veröffentlichen.

1. Mit dem konfigurierten Python und -B out/audit.py ausführen. Die EXE und sechs Datenquellen müssen mit dem Ubisoft-Audit übereinstimmen.
2. Nur die geprüften nativen Dateien, den Loader und Serp_EnumLab installieren. Vor dem Spielen im aktuellen Prozess die frühe Registrierung aller 14 Stellen in host.log prüfen. Freies Spiel, weniger Hilfe, Normal, neue Partie. Die beiden ergänzten Bauernmenü-Einträge kosten je 100 Münzen.
3. Handelskammer und Rathaus platzieren. Die Inselbegrenzung für jedes Gebäude prüfen. Speichern, laden und erneut beide Einträge prüfen. Handelskammer entfernen und neu errichten. Speichern und beenden. Im ersten Profil Qudri Qudrihoven wechselte die Objekt-ID der Kammer von 37117107372034 zu 37117107372036. Das Rathaus behielt 37117107372035.
4. Bei geschlossenem Spiel in der Testinstallation assets.xml durch out/scopes.xml ersetzen. Neue Partie mit eigenem Profil. Der frühe Autosave des ersten Profils öffnete eine Ansicht ohne Baumenü, deshalb wurde Finn Sedgewick neu angelegt. Beide Gebäude errichten, speichern, laden und erneut speichern. Die zwei Area-Kontrollen und die Session- und Game-Einträge müssen in beiden Dateien erhalten sein.
5. Mit dem lokalen Hilfsprogramm out/read.py die jeweiligen .a7s-Dateien als Argumente übergeben. Es benötigt den vorhandenen lokalen FileDB-Leser aus Native/Documentation/out/dlc-mine-followup-20261213. Die Reihenfolge der Area-Einträge kann sich ändern. Die Zuordnung pro Objekt vergleichen.
6. Nach dem Beenden temporäre Dateien entfernen und ursprünglichen Mod-Ordner sowie Fensterkonfiguration wiederherstellen. Die unveränderte EXE, 13 ursprüngliche Einträge samt Zeitstempeln und Watcher idle ohne restorePending wurden geprüft.

## Lokale Belege

- [Host](out/host.log), [Modloader](out/mod-loader.log), [Archivwerte](out/records.txt), [Host-Tests](out/ctest.log)
- [Handelskammer nach Laden](out/reload-guild.jpg), [Rathaus nach Laden](out/reload-town.jpg), [Wiederaufbau](out/rebuilt.jpg)
- [Zweiter Lauf Handelskammer](out/scopes-guild.jpg), [Zweiter Lauf Rathaus](out/scopes-town.jpg)

Getestete SHA-256-Werte

    NativeModBase.asi          07E1B2D679F122824C0A843746A336B36350F234366DAB9C1970C2FA229E33F4
    NativeEnumExtensions.dll  60D871DFD0246CDA0505CAADBE37577C362E7966006BFF429F42187A9CABB134
