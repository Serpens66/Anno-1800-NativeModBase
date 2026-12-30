# Vorschläge für neue Funktionen

Stand 29.12.2026. Hintergrund zu den einzelnen Ideen. Reihenfolge und Stand stehen im [Arbeitsplan](plan.md). Es geht um Dinge, die weder das Lua noch das Python des Spiels bietet. Alle Namen sind Vorschläge und lägen direkt in `ext`.

Nummer 1 bis 5 sind inzwischen gebaut, siehe [Objektliste](object-list.md) und [Eigene Funktionen](functions.md). Dort steht, wie sie wirklich heißen und was getestet ist. Der Text hier beschreibt die Überlegungen davor. Die Spalte „Belegt“ nennt nur, was die vorhandene Dokumentation schon hergibt.

Welche Grenzen von Lua dahinterstehen, zeigt die [Übersicht der Grenzen](lua-limits.md).

## Übersicht

| Nr. | Vorschlag | Nutzen | Aufwand | Verändert das Spiel |
| --- | --- | --- | --- | --- |
| 1 | Alle Objekte auflisten | sehr hoch | mittel | nein |
| 2 | Textausdrücke direkt auslesen | hoch | klein bis mittel | nein, solange nur gelesen wird |
| 3 | Daten im Spielstand speichern | sehr hoch | mittel bis groß | ja, eigenes Feld im Spielstand |
| 4 | Eigenen Mitspieler erkennen | hoch, nur Mehrspieler | klein für die eigene Nummer, offen für den Rest | nein |
| 5 | Insel und Session bestimmen | mittel | klein | nein |

## 1. Alle Objekte auflisten

    ext.objects.list{SessionGUID = 180023, GUID = 1010371, Owner = 0}

- **Heute:** `session.getObjectGroupByProperty` liefert nach bisherigen Tests nur eigene Objekte der aktiven Session. ObjectFinder probiert deshalb Objektnummern durch. Das dauert lange, übersieht vorplatzierte Objekte und braucht für fremde Sessions vorher gemerkte Kontore.
- **Neu:** Liste mit OID, GUID und Besitzer, gefiltert, auch für andere geladene Sessions. Weitere Werte liest der Mod danach wie gewohnt über `ts`.
- **Ergebnis der Prüfung:** Machbar durch reines Lesen, in beiden Spielversionen. Auch Position und geladene Sessions sind lesbar.
- **Offen:** Test im Spiel, vor allem zur Thread-Sicherheit und zu vorplatzierten Objekten. Einzelheiten unter [Objektliste](object-list.md).

## 2. Textausdrücke direkt auslesen

    ext.text("[MetaObjects SessionGameObject(" .. oid .. ") Nameable Name]")

- **Heute:** `DoForSessionGameObject` schreibt das Ergebnis in den Firmennamen eines Hilfsteilnehmers (PID 120) und liest es dort wieder aus. Alle Mods teilen sich diesen einen Platz.
- **Neu:** Ergebnis direkt als Text, ohne Hilfsteilnehmer. Damit wären viele Werte aus anderen Sessions und Listen wie `GetCoopPeersAtMarker` einfacher erreichbar.
- **Belegt:** Die Funktionen zum Übersetzen und Auswerten solcher Ausdrücke sind bekannt, ebenso eine Form, in der Text zurückkommt.
- **Offen:** Vollständiger Aufruf, Freigabe des Ergebnisses, Zahlen und andere Ergebnisarten, Verhalten bei falschen Ausdrücken.
- **Mehrspieler:** Ausdrücke können auch Befehle enthalten. Dafür gelten dieselben Regeln wie heute.

## 3. Daten im Spielstand speichern

    ext.save.set("MeinMod", {version = 1, zaehler = 5})
    local daten = ext.save.get("MeinMod")

- **Heute:** Lua-Variablen bleiben beim Laden eines anderen Spielstands stehen und fehlen nach einem Neustart. Ultra speichert Text im Namen eines Teilnehmers (PID 130) und wartet mehrere Sekunden.
- **Neu:** Je Mod ein eigener Bereich, der zum Spielstand gehört.
- **Belegt:** NativeModBase hat mit `session_data.v1` schon einen Speicher je Session, bis 1 MiB je Modul. Er ist offline getestet. Ein Speicher für den ganzen Spielstand ist vorbereitet, aber noch nicht freigegeben.
- **Offen:** Der Zugriff ist nur innerhalb bestimmter Spielaufrufe erlaubt, Lua läuft meist außerhalb. Alle Lua-Mods teilen sich zudem den Bereich dieses einen Moduls. Verhalten im echten Spiel und im Mehrspieler.
- **Risiko:** Der einzige Vorschlag, der Spielstände verändert. Wird ohne NativeModBase gespeichert, können die Daten verloren gehen.

## 4. Eigenen Mitspieler erkennen

    ext.mp.localPeer()

- **Heute:** Ultra braucht bei jedem Laden 5 bis 15 Sekunden, wechselt dafür teils die Session und hat bekannte Fehler. Bis zur Korrektur am 25.12.2026 startete die Erkennung gar nicht. CoopCount zählt über eine Hilfsware.
- **Neu:** Zuerst nur die Nummer des eigenen Rechners. Danach, falls machbar, die Liste der gerade verbundenen Mitspieler. Damit könnte genau ein Rechner eine Aktion auslösen.
- **Belegt:** Das Spiel hat eine eigene Abfrage für die lokale Nummer, in beiden Versionen gefunden.
- **Offen:** Sie liefert auch 0, wenn nichts gefunden wurde. 0 wäre also vom ersten Spieler zu unterscheiden. Wo steht, wer gerade verbunden ist, ist noch nicht untersucht.
- **Test:** Braucht zwei Rechner.

## 5. Insel und Session bestimmen

    ext.place.island(areaID)   -- Kartendatei und Label

- **Heute:** Ob es eine bestimmte Insel ist, lässt sich in Lua nur über Umwege erkennen.
- **Neu:** Kartendatei und Label einer Insel, dazu die Insel unter dem Mauszeiger.
- **Belegt:** `place.v1` in NativeModBase kann das schon und lief im Einzelspieler (Ubisoft).
- **Offen:** Wie bei Nummer 3 ist der Zugriff nur innerhalb bestimmter Spielaufrufe erlaubt.
- **Mehrspieler:** Der Mauszeiger ist nur lokal und darf keine Spielentscheidung auslösen.

## Zweite Runde (Vorschläge vom 29.12.2026)

Die Ideen, die hier früher unter „Später“ standen, sind bis auf den Besitzerwechsel von Gebäuden gebaut. Nummer 6 bis 9, 11 und 12 sind es inzwischen auch (Version 10 bis 13), 10 nicht. „Bekannt“ nennt, was die Dokumentation schon hergibt. Vor dem Bauen kommt jeweils die Prüfung des Spielcodes für beide Versionen.

| Nr. | Vorschlag | Nutzen | Aufwand | Verändert das Spiel |
| --- | --- | --- | --- | --- |
| 6 | Meldungen am Rand mit freiem Text | hoch | klein | nein |
| 7 | Objekt, Insel und Position unter dem Mauszeiger | mittel bis hoch | klein bis mittel | nein |
| 8 | Objekte erzeugen und die OID zurückbekommen | sehr hoch | groß | ja |
| 9 | Handelsrouten auflisten und ändern | mittel | mittel | nein |
| 10 | Ganze Insel den Besitzer wechseln lassen | mittel | groß | ja, mit hohem Risiko |
| 11 | Vanilla-Befehle ohne Netzweg auf allen Rechnern ausführen | hoch, nur Mehrspieler | klein bis mittel | ja, wie der Befehl selbst |
| 12 | Reine Anzeigebefehle ohne Desync | mittel, nur Mehrspieler | mittel | nein |

### 6. Meldungen am Rand (gebaut)

Jetzt [`ext.notify`](functions.md#meldungen-extnotify). Die Überlegung davor:

- **Heute:** je Meldung ein Asset und ein Trigger. Freier Text geht nur über Firmennamen.
- **Bekannt:** Lua hat `ui.showNotification(guid)` und `ui.showCharacterNotification(guid, zahl, zahl)`. Freien Text kann `ext.text.setLabel` schon setzen. Vielleicht reicht also Lua mit ein paar eigenen Assets.
- **Offen:** Bedeutung der beiden Zahlen, ob mehrere Meldungen gleichzeitig verschiedene Texte behalten.
- **Ergebnis der Prüfung:** `ui.showNotification` löst einen Desync aus, weil es jede Meldung in das zwischen den Rechnern verglichene Protokoll einträgt. Die Anzeige selbst ist lokal. Für Text und Aussehen bleibt es bei Assets.

### 7. Mauszeiger (gebaut)

Jetzt [`ext.mouse`](functions.md#mauszeiger-extmouse). Die Überlegung davor:

- **Nutzen:** mit `OnKeyPressed` eigene Werkzeuge: Taste drücken und auf ein Objekt oder eine Stelle wirken, ohne es vorher auszuwählen.
- **Bekannt:** `place.v1` in NativeModBase liest das Gebiet unter dem Zeiger schon.
- **Offen:** Objekt unter dem Zeiger, Position auf offenem Wasser.
- **Mehrspieler:** nur lokal. Wirkung auf das Spiel über `ext.mp.send`.

### 8. Objekte erzeugen (gebaut)

Version 13, im Spiel getestet. Angaben und Beschränkungen stehen unter [Schiffe und Gebäude erzeugen](functions.md#schiffe-und-gebäude-erzeugen-extobjectsspawn).

- **Vorher:** `ActionSpawnObjects` in einem Trigger je Fall oder ein Projektil mit `SpawnImpactObject`, die OID musste man danach suchen.
- **Schiffe:** `ext.mp` ruft auf allen Rechnern im selben Tick zuerst die Suche nach einer freien Stelle auf, dann die Spielfunktion, die auch Startschiffe erzeugt.
- **Gebäude:** erst die gewünschten Prüfungen, dann der Baubefehl des Spiels ohne Kosten. Anders als das Projektil belegt er Bauplätze, setzt Module an und meldet „Objekt gebaut“.
- **Desync:** Die OID kommt aus einem Zähler je Gebiet, ohne Zufall. Im selben Tick ausgeführt, müssen alle Rechner dieselbe bekommen. Der Entwurf vergleicht sie nicht selbst, das Spiel tut es über sein Protokoll.
- **Im Spiel geprüft:** Speichern und Laden, Folgen fremder Gebäude bei Arbeitskraft, Einfluss und Übernahme. **Offen:** Schiffslimit, Quests und Statistiken, Überschneidungen bei `Check = false`.
- **Quelle:** `Native/Documentation/reverse-engineering/object-spawning-20261230.md`

### 9. Handelsrouten auflisten und ändern (gebaut)

Jetzt [`ext.tradeRoutes`](functions.md#handelsrouten). Die Überlegung davor:

- **Heute:** `ts` liefert eine Route nur über ihre Nummer. Die gültigen Nummern muss man durchprobieren.
- **Ändern:** Das Spiel kopiert eine Route, ändert die Kopie und ersetzt damit die alte Fassung. Die Erweiterung macht dasselbe, auf allen Rechnern im selben Tick.
- Besitzer, Menge, Plätze, Waren und Schiffe prüft die Erweiterung selbst, das Spiel tut es an dieser Stelle nicht.
- Das externe „Goods Min Max Tool“ ist keine Vorlage: Es ändert keine Routen, sondern überschreibt den Lagerbestand im Speicher.

### 10. Ganze Insel übergeben

- **Heute:** nur Schiffe mit `ext.objects.setOwner`, Inseln über Übernahme oder Anteile.
- **Bekannt:** Die Funktion für den Besitzerwechsel eines Gebiets ist bekannt, `OnAreaOwnerChanged` hängt daran.
- **Risiko:** Gebäude, Lager, Bewohner und Handelsrouten müssen mitziehen. Fehler landen im Spielstand.

### 11. Vanilla-Befehle gemeinsam ausführen (gebaut)

Jetzt [`ext.mp.call`](functions.md#vanilla-befehle-auf-allen-rechnern-extmpcall), mit der Liste der erlaubten Befehle. Die Überlegung davor:

    ext.mp.call("ts.Participants.SetChangeParticipantReputationTo", { 0, 17, 5 })
    ext.mp.call("Object.addUpgrade", { 191146 }, { OID = oid })

- **Warum eine Funktion statt vieler „Net“-Fassungen:** Ein Weg für alle Befehle. Die Vanilla-Befehle selbst bleiben unverändert, sonst verhalten sich fremde Mods plötzlich anders.
- **Heute:** geht schon mit `ext.mp.receiver` und `ext.inContext`, braucht aber je Befehl einen eigenen Empfänger.
- **Schutz, der eigentliche Gewinn:** 238 Befehle verschicken sich selbst, 177 davon ohne „Net“ im Namen ([Liste](../../Documentation/reverse-engineering/lua-multiplayer-synced.tsv)). Auf allen Rechnern ausgeführt, wirken sie mehrfach, `AddAmount` zum Beispiel. `call` lehnt sie mit Grund ab.
- **Ergebnis der Prüfung:** Dazugekommen sind `moveTo`, `kill`, `SetDecreeTier` und `SetMinistryType`. Weggefallen sind `setStance` (hängt an der Auswahl) und `unloadSession` (Absturzgefahr).
- **Nicht dabei:** alles, was von der Auswahl abhängt (`changeOwnerOfSelected`), sie ist auf jedem Rechner anders. Dafür gibt es `ext.objects.setOwner`. Für `SetUnlock` und `SetRelock` gibt es die Vanilla-Fassungen mit `Net`.
- **Offen:** der Beweis im Spiel. Bisher liefen nur `addUpgrade`, `removeUpgrade` und `moveTo` an einem Schiff gemeinsam auf zwei Rechnern.

### 12. Reine Anzeigebefehle ohne Desync (gebaut)

Jetzt [`ext.mp.callLocal`](functions.md#kamerabefehle-nur-auf-diesem-rechner-extmpcalllocal). Die Überlegung davor:

- **Ursache:** Das Spiel vergleicht zwischen den Rechnern ein Protokoll. Lokale Ereignisse hält es mit einem Schalter heraus. `ui.showNotification` beachtet ihn nicht.
- **Ergebnis der Suche:** Direkt in der Lua-Schicht tun das nur `ui.showNotification` und `game.gainAchievement`. Für das erste gibt es `ext.notify`, das zweite ist keine Anzeige und soll keinen Ersatz bekommen.
- **Zweite Gruppe:** Kamerasteuerung wechseln und Ansicht wiederherstellen. Sie beachten den Schalter. Aus einem Skript, das auf allen Rechnern läuft, aber nur auf einem davon aufgerufen, können sie trotzdem einen Desync auslösen. Für sie gibt es jetzt eine eigene Fassung.
- **Kein Ersatz nötig:** Kamerafahrten startet das Spiel im Mehrspieler gar nicht. Meldungen mitten im Bild stellen den Schalter schon selbst um.
- **Nicht vorgeschlagen:** eine allgemeine Hülle „führe irgendetwas ohne Protokoll aus“. Sie würde bei Befehlen, die doch etwas ändern, den Desync nur verstecken und später auslösen.
- **Offen:** Test im Spiel, weitere Wirkungen des Schalters, und Bedingungen, die auf ein solches Ereignis warten.

### Nicht empfohlen

- **Beliebige XML-Werte eines Assets lesen:** Jede Property ist im Speicher anders aufgebaut, der Aufwand wäre sehr groß. Einzelne wichtige Werte gehen bei Bedarf.
- **Eigene Funktion für Wartezeiten und Threads:** gibt es schon in den Light-Tools.

## Nicht nötig

- **Ereignis für neue und zerstörte Objekte:** gibt es schon in `ext.event`.

## Quellen

- Umwege: `SharedMods/Documentation/lua/objectfinder-and-coopcount.md`, `shared-medium-and-ultra.md`, `shared-light.md`, `SharedMods/Documentation/multiplayer/synchronization.md`
- Objekte: `Native/Documentation/reverse-engineering/object-component-foundations.md`, `combat-danger-load-rebuild-20261216.md`
- Textausdrücke: `condition-evaluate-textsource.md`, `object-component-foundations.md` (Common path compilation)
- Spielstand: `native-save-data.md`, `save-provider.md`, `Native/NativeModBase/docs/session-data.md`
- Mitspieler: `enum-profile-comparison.md` (lokale Nummer, Zeile 347)
- Insel: `Native/NativeModBase/docs/place.md`
