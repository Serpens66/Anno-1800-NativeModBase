# Native Module aus normalen Mods laden (Entwurf)

Stand: 25.12.2026. **Umgesetzt und mit lokalen Mods sowie einem echten mod.io-Abo auf Ubisoft 34203 im Spiel getestet.** Maßgeblich ist die [Beschreibung in NativeModBase](../../NativeModBase/docs/mod-modules.md), auch für Dateiformate und offene Tests. Dieser Entwurf bleibt als Begründung. Für andere Modder: [Leitfaden](../../NativeModBase/docs/native-mod-guide.md). Für den Test mit mod.io: [Anleitung](modio-test.md).

Abweichungen vom Entwurf unten:

- Die Listen heißen `mods.txt` und `approved.txt`.
- Der Absturzschutz fragt erst nach drei unvollständigen Starts, weil das Spiel seinen Prozess beim Start selbst einmal ersetzt.
- Mit abgeschaltetem Modloader gilt die Auswahl als leer.
- Hinweis auf den Neustart: das Vanilla-Fenster „Neustart erforderlich“ in der Spielsprache mit den Modnamen.
- Nach jeder Änderung der Moduldateien wird neu gefragt.

## Ziel

Der Spieler installiert ASI Loader und NativeModBase einmal von Hand. Weitere native Module kommen über normale Mods, egal von welchem Autor und egal ob manuell oder über mod.io installiert. Geladen werden nur DLLs mit der NativeModBase-Schnittstelle (`NativeModDescribe`), keine beliebigen ASIs.

## Ergebnis des Audits

Geprüft an Ubisoft `b02b7b98…` und Steam `c323fd6b…`. Einzelheiten und Grenzen stehen in [modloader-startup.md](../../Documentation/reverse-engineering/modloader-startup.md#mod-selection-pass-on-both-builds).

1. **Das Spiel nennt uns die aktiven Mods selbst.** Es gibt genau einen Mod-Durchlauf im Programm, und nur eine Stelle darin nimmt jeden ausgewählten Mod endgültig an. NativeModBase liest dort für `enums.xml` bereits Ordner und ModID. Wir müssen also keine Mod-Ordner erraten.
2. **Zu diesem Zeitpunkt ist es für neue Module zu spät:**
   - Die Spieldaten wurden schon einmal geladen. Die Tabellenänderung für NativeEnumExtensions verlangt aber, dass das noch nicht passiert ist.
   - NativeModBase friert Anmeldungen ein, bevor es Hooks aktiviert, und aktiviert alle Hooks in einem Schritt. Eine zweite Runde ist nicht vorgesehen und müsste Code ändern, während andere Threads des Spiels laufen.
3. **Der Durchlauf kann sich wiederholen**, zum Beispiel nach dem Mod-Browser. Ein geladenes Modul lässt sich nicht sicher entladen.

## Lösung: beim Start merken, beim nächsten Start laden

Eine zweite Anmelderunde wäre ein großer Umbau mit neuem Risiko. Stattdessen:

**Während das Spiel läuft**

1. Der Modloader nimmt einen Mod an. NativeModBase merkt sich Ordner und ModID, sofern der Mod `NativeModBase/modules/*.dll` enthält.
2. Nach einem vollständigen Durchlauf schreibt es die Liste nach `Bin/Win64/NativeModBase/mods.json`. Erst eine temporäre Datei, dann umbenennen. Nach einem unvollständigen Durchlauf bleibt die alte Liste.

**Beim nächsten Spielstart, vor allen Spieldaten**

1. Fest installierte Module aus `NativeModBase/modules/` zuerst laden, wie bisher.
2. Für jeden Eintrag der Liste prüfen: Ordner und `modinfo.json` vorhanden, ModID gleich, DLLs vorhanden. Sonst überspringen.
3. Neue oder geänderte Dateien vom Spieler bestätigen lassen.
4. Den Modulordner nach `NativeModBase/staged/<Prüfsumme>/` kopieren, die Prüfsumme der Kopie kontrollieren und von dort laden.
5. Danach Anmeldung, Prüfung und Aktivierung unverändert wie heute.

Folgen:

- **Nach dem Installieren oder Aktivieren eines nativen Mods ist ein Neustart nötig.**
- Updates wirken ohne zusätzlichen Neustart, denn der Mod-Ordner wird bei jedem Start neu gelesen.
- Alle Module laufen von Anfang an, auch NativeEnumExtensions und `DlcSlotOrePersistence`. Der Lobby-Abgleich erfasst sie wie fest installierte.
- Wird ein Mod im laufenden Spiel deaktiviert, bleibt sein Modul bis zum Beenden aktiv. Das Host-Log weist darauf hin.
- Wird ein Mod außerhalb des Spiels nur über `activations.json` deaktiviert, lädt sein Modul noch ein letztes Mal.

### Warum eine Kopie

Windows sperrt eine geladene DLL. Läge sie im Mod-Ordner, könnte mod.io den Mod bei laufendem Spiel nicht aktualisieren oder löschen. Außerdem wird so genau die Datei geladen, die bestätigt wurde. Alte Kopien löscht der nächste Start.

## Zustimmung des Spielers

Nativer Code darf alles, was der Spieler darf. Ein mod.io-Abo allein soll ihn deshalb nicht starten.

- Vor dem Spielfenster fragt ein einfacher Dialog: Modname, ModID, Ordner und Dateien. „Nein“ ist vorausgewählt.
- Gespeichert wird je ModID **und Prüfsumme aller Dateien im Modulordner**. Nach einem Update wird also erneut gefragt.
- „Nein“ gilt für genau diese Fassung. Zurücksetzen durch Löschen des Eintrags in `NativeModBase/approved.json`.
- Der Mehrspieler-Abgleich zeigt fehlende Module beim Beitritt an.
- Für isolierte Tests erlaubt ein Schalter in `NativeModBase.ini` alles ohne Dialog. Standard aus.

Die Zustimmung schützt vor Überraschungen, nicht vor bösartigen Modulen.

## Absturzschutz

Ein Modul, das beim Start abstürzt, würde das Spiel sonst dauerhaft unstartbar machen.

- Vor dem Laden schreibt NativeModBase eine Markierung `starting`, nach dem ersten vollständigen Mod-Durchlauf entfernt es sie.
- Ist sie beim nächsten Start noch da, fragt es, ob ohne Module aus Mods gestartet werden soll. Fest installierte Module sind nicht betroffen.
- Wer das Spiel vorher selbst beendet, sieht die Frage ebenfalls. Sie sperrt deshalb nichts dauerhaft.

## Einstellungen

NativeFixes und SessionBuildMenu lesen ihre INI neben der eigenen DLL. Das funktioniert auch in der Kopie. Ein mod.io-Update würde Änderungen des Spielers im Mod-Ordner aber überschreiben. Deshalb legt der Host zuletzt Dateien aus `NativeModBase/config/<ModID>/` darüber. Dort stehen die Einstellungen des Spielers. Die Prüfsumme für die Zustimmung umfasst nur den Mod-Ordner, und in `config` werden DLLs ignoriert.

## Sonderfälle

| Fall | Verhalten |
| --- | --- |
| Gleiche Modul-ID fest installiert und im Mod | Die fest installierte Fassung gewinnt, die andere steht als abgelehnt im Log. |
| Gleiche Modul-ID in zwei Mods | Nur die zuerst geladene wird angenommen, sortiert nach ModID. |
| Gleicher Mod mehrfach installiert | Es zählt die Fassung, die der Modloader ausgewählt hat. |
| Mod als ZIP | Nicht unterstützt, Hinweis im Log. |
| Modul passt nicht zu Spiel- oder Hostversion | Abgelehnt, das Spiel startet normal. |
| Durchlauf nie fertig | Die letzte Liste bleibt gültig. |
| DLL ohne `NativeModDescribe` im Modulordner | Abgelehnt. Hilfs-DLLs gehören in einen Unterordner und werden vom Modul selbst geladen. |

**Erster Start nach der Installation:** Die XML-Teile des Mods sind schon aktiv, das native Modul noch nicht. Mods mit neuen Enum-Namen dürfen in diesem Lauf keinen Spielstand laden oder speichern. Eine Lognotiz reicht dafür nicht, siehe offene Entscheidungen.

## Nötige Änderungen in NativeModBase

1. **Mod-Quellen vom Enum-Teil trennen.** Das Erfassen in `enum_sources.h` läuft heute nur, wenn ein Modul Enum-Quellen anfordert. Die beiden vorhandenen Hooks bleiben die einzigen an dieser Stelle und bedienen beide Empfänger.
2. **Die beiden Hooks immer installieren.** Ohne angemeldetes Modul installiert der Host heute gar keine Hooks. Der erste Mod würde dann nie gefunden.
3. **Hook-Fehler eingrenzen.** Einige Fehler beim Anlegen der Hooks verwerfen heute die ganze Aktivierung. Bei Modulen fremder Autoren muss vor der Umsetzung geprüft werden, welche davon ein einzelnes Modul auslösen kann.
4. `LoadModules` um eine Liste geprüfter Kopien erweitern, dazu Liste, Zustimmung, Kopie und Absturzmarkierung als eigene Datei.

Die Modulschnittstelle (ABI 4) bleibt unverändert. Vorhandene Module laufen ohne Neubau.

## Tests vor einer Freigabe

- Offline, ohne NativeFixes: Liste schreiben und lesen, beschädigte Liste, unvollständiger Durchlauf, geänderte DLL zwischen Prüfung und Laden, doppelte IDs, Pfade mit Umlauten, Absturzmarkierung, abgelehnte Zustimmung.
- Vorhandene Enum-Tests unverändert bestanden, mit und ohne NativeEnumExtensions.
- Im Spiel: erster und zweiter Start, Mod in Dokumente, im Spielordner und als echtes mod.io-Abo, Deaktivieren im Mod-Menü, Update bei laufendem Spiel.
- Dialog vor dem Spielfenster, auch mit dem Ubisoft-Overlay.
- Mehrspieler mit gleichem und mit fehlendem Modul. Steam getrennt.
