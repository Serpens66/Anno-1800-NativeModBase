# Alle Objekte auflisten

**Stand 25.12.2026:** Im Einzelspieler und im Mehrspieler mit zwei Rechnern geprüft (Ubisoft-Version). Steam ist ungetestet.

Vorgesehen für Ubisoft und Steam. Die DLL liest die Objektlisten des Spiels nur aus. Sie ruft keine Spielfunktion auf und wechselt keine Session.

## Aufrufe

    local liste, fehler = ext.objects.list{SessionGUID = 180023, GUID = {100438, 100439}, Owner = 17}
    for _, o in ipairs(liste or {}) do
        print(o.OID, o.GUID, o.Owner)
    end

| Aufruf | Ergebnis |
| --- | --- |
| `ext.objects.list(filter)` | Liste, sortiert nach Session, Gebiet und ObjectID |
| `ext.objects.count(filter)` | nur die Anzahl |
| `ext.objects.sessions()` | geladene Sessions mit `SessionID`, `SessionGUID` und `Shown` (gerade angezeigt) |
| `ext.objects.oidText(oid)` | OID als Text für Textausdrücke |

Bei Fehlern kommt `nil` und ein Grund zurück, zum Beispiel wenn die Session nicht geladen ist. Ein unbekannter Filtername ist auch ein Fehler, damit Tippfehler auffallen.

Alle Filter sind optional:

| Filter | Bedeutung |
| --- | --- |
| `SessionGUID` | Session-GUID, ohne Angabe die angezeigte, `"all"` für alle geladenen |
| `GUID`, `Owner` | Zahl oder Liste. `Owner` ist die Teilnehmernummer |
| `AreaID` | AreaID |
| `Property` | Nummer oder Liste, wie bei `session.getObjectGroupByProperty`. Bei einer Liste reicht eine davon. Ab Version 14, im Spiel noch nicht geprüft |
| `AllStates` | `true` liefert auch Objekte, die `session.getObjectByID` nicht findet |

Felder je Objekt: `OID`, `GUID`, `Owner`, `SessionGUID`, `SessionID`, `AreaID`, `IslandID`, `AreaIndex`, `ObjectID`, `x`, `y`, `z`. `Owner` 65535 heißt vermutlich ohne Besitzer. Dazu `Kind` und `Flags` als rohe Zahlen, deren Bedeutung noch nicht geklärt ist.

`userdata` ist nicht dabei. Dafür bleibt `session.getObjectByID`, wie bisher nur in der eigenen Session.

## Was sich gegenüber heute ändert

| Heute | Dann |
| --- | --- |
| ObjectIDs bis 1 Million durchprobieren | nur vorhandene Objekte |
| Nur eigene Objekte der aktiven Session | alle Besitzer, alle geladenen Sessions |
| Kontor muss vorher bekannt sein | nicht nötig |
| Unbesiedelte Inseln und zweites Gebiet fehlen | sollten enthalten sein, weil alle Gebiete durchlaufen werden |
| Vorplatzierte Objekte fehlen | wahrscheinlich enthalten, im Spiel zu prüfen |
| Position nicht lesbar | dabei |

Offline dauert die Suche in 200.000 Objekten etwa 1 ms. Alle 200.000 als Lua-Liste zu holen dauert etwa 0,3 s, also möglichst filtern.

Der Hijack-Mod ist der härteste Testfall: alle Besitzer, eventuell fremde Session, bisher bis 1 Million Nummern.

Nicht in der ersten Fassung:

- **Inselbesitzer und Kontor** liefert [`ext.areas`](functions.md#inseln), **Buffs** `ext.objects.buffs(oid)`.
- **Objekte auf der Weltkarte.** Ihre Session 180039 ist geladen, die Liste fand dort im Spieltest vom 30.12.2026 kein Objekt. Der Spielcode dazu ist nicht untersucht.

## OID in Lua

Vorplatzierte Objekte haben das oberste Bit gesetzt. Als Dezimalzahl macht Lua daraus eine ungenaue Kommazahl, daher „zu groß“. Als Ganzzahl passt der Wert exakt, Lua zeigt ihn nur negativ an.

Der geprüfte Code von `ts.Objects.GetObject` nimmt alle 64 Bit an und wandelt sie ohne Vorzeichen in Text um. Die negative Zahl sollte dort also direkt funktionieren, `bint.lua` wäre dafür unnötig. Das ist im Spiel noch zu prüfen. Für Textausdrücke liefert `oidText` die positive Schreibweise.

## Sicherheit

Das Hauptrisiko ist, dass das Spiel die Listen ändert, während wir lesen. Sie haben keine Sperre.

- **Aus `system.start`:** Im Code läuft in dieser Phase keine Sessionsimulation parallel.
- **Aus Triggern (`ActionExecuteScript`):** wahrscheinlich dieselbe Phase, nicht jeder Weg ist geprüft.
- **Nicht bewiesen:** dass wirklich kein anderer Thread die Listen ändert.

Deshalb:

1. Vor jedem Lesen prüft die DLL, ob der aktuelle Thread laut Spiel gerade zuständig ist. Sonst kommt `nil` und ein Grund zurück.
2. Nur fertig geladene Sessions werden gelesen.
3. Alles wird in einem Zug kopiert, ohne Lua dazwischen und ohne gemerkte Zeiger.
4. Die Zahl der Schritte ist begrenzt, jede OID wird gegen das Objekt geprüft.
5. Unbekannte Spielversionen werden abgelehnt.

**Mehrspieler:** Lesen allein erzeugt keinen Desync. Alle Rechner bekommen dieselbe Reihenfolge, aber nur bei gleichem Tick denselben Stand. Nicht alle Rechner haben zwingend dieselben Sessions geladen. Für Folgeaktionen gelten die bisherigen Regeln.

## Schritte

1. **Bauen und offline testen:** erledigt. Geprüft sind auch beschädigte Listen, falscher Thread, ladende Session und OID mit gesetztem oberstem Bit.
2. **Einzelspieler, Ubisoft**, isoliertes Testprofil:
   - Prüfung des Threads aus Trigger, `system.start` und Konsole
   - Vergleich mit dem alten Durchprobieren in beide Richtungen
   - Liste einer nicht angezeigten Session, danach hinwechseln und vergleichen
   - vorplatzierte Objekte, unbesiedelte Inseln, Teilnehmer in der Neuen Welt
   - Bauvorschau und gerade abgerissene Gebäude
   - doppeltes Lesen über längere Zeit, während gebaut und gefahren wird
   - Dauer in einem großen Spielstand
3. **Steam**. Im Mehrspieler war die Liste aller Sessions auf beiden Rechnern im selben Tick gleich.

Wenn die Thread-Prüfung bei Triggern scheitert, wird die Liste nur aus `system.start` erlaubt.

Technische Belege: `Native/Documentation/reverse-engineering/object-enumeration.md`.
