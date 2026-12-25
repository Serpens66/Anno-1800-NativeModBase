# ASI-Mods für Anno 1800

[English](README.md) · [Ultimate ASI Loader für Windows x64 herunterladen](https://github.com/ThirteenAG/Ultimate-ASI-Loader/releases/download/x64-latest/version-x64.zip) · [Offizielle Releases](https://github.com/ThirteenAG/Ultimate-ASI-Loader/releases)

## Loader einmalig installieren

1. Schließe das Spiel. Öffne den Ordner, der `Anno1800.exe` enthält. Alle folgenden Pfade beginnen dort.
2. **Prüfe vor dem Entpacken, ob schon eine `version.dll` vorhanden ist.** Falls dein ASI-Loader bereits funktioniert, behalte ihn und folge seiner Anleitung. Gehört die Datei zu einem anderen Tool oder ist ihre Herkunft unklar, lass sie unverändert und kläre zuerst, ob das Tool ASI-Mods unterstützt. Zwei gleichnamige Dateien können hier nicht nebeneinander liegen.
3. Entpacke bei einer Neuinstallation die `version.dll` aus der [offiziellen Win64-ZIP](https://github.com/ThirteenAG/Ultimate-ASI-Loader/releases/download/x64-latest/version-x64.zip) direkt neben `Anno1800.exe`. Die Datei hat bereits den richtigen Namen.
4. Lege neben `Anno1800.exe` den Ordner `scripts` an, falls er fehlt. Mit den [Standardeinstellungen](https://github.com/ThirteenAG/Ultimate-ASI-Loader#usage) lädt der Loader ASI-Mods aus diesem Ordner. Eine zusätzliche INI ist dafür nicht nötig.

## Eine Mod hinzufügen

Lege eigenständige ASI-Dateien bei geschlossenem Spiel in `scripts/` ab, zum Beispiel `scripts/MyMod.asi`. Enthält das Mod-Archiv bereits den Ordner `scripts/`, entpacke es direkt neben `Anno1800.exe`. So vermeidest du `scripts/scripts/`. Übernimm Begleitdateien wie vom Mod-Autor angegeben. Starte danach das Spiel.

**Ein Ordner pro Mod.** Mit der Standardeinstellung `LoadRecursively=1` durchsucht der [Loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader/blob/v10.1.4/source/loader/plugins/plugins.cpp#L109-L144) den Ordner `scripts/` und seine direkten Unterordner. Sowohl `scripts/MyMod.asi` als auch `scripts/MyMod/MyMod.asi` funktionieren. Wähle nur einen der beiden Orte. Tiefer liegende Dateien wie `scripts/MyMod/bin/MyMod.asi` findet diese Suche nicht. Fehlt eine Mod, prüfe die Einstellungen in einer eventuell vorhandenen `global.ini` oder `version.ini`.

INI-Dateien und weitere Ressourcen können neben der ASI liegen, wenn die Mod sie dort sucht. Mod-Autoren sollten die Pfade vom Speicherort der eigenen ASI ableiten. Der Loader wechselt das Arbeitsverzeichnis beim Laden nur vorübergehend.

Nur Mods, die [NativeModBase](../NativeModBase/README.md) voraussetzen, benötigen zusätzlich `scripts/NativeModBase.asi`. Die zugehörigen Module gehören nach `NativeModBase/modules/`. Ausnahme: Normale Mods aus dem Mod-Browser können ihr [Modul selbst mitbringen](../NativeModBase/docs/mod-modules.md). Dafür musst du nur den Loader und NativeModBase ab 0.14.0 installieren. Das Beispiel zeigt eine eigenständige Mod zusammen mit NativeModBase und NativeFixes. Für MyMod allein entfallen die beiden NativeModBase-Einträge.

```text
Anno1800.exe
version.dll
scripts/
    MyMod/
        MyMod.asi
        MyMod.ini
    NativeModBase.asi
NativeModBase/
    modules/
        NativeFixes.dll
        NativeFixes.ini
```

## Updates und Deinstallation

- Behalte einen funktionierenden Loader beim Hinzufügen weiterer Mods. Der Download liefert die jeweils aktuelle x64-Version. Prüfe bei einem erforderlichen Update die Versionshinweise. Beim [Starttest mit Anno 1800 18.4](../Documentation/reverse-engineering/README.md#live-prototype-test-on-184) lud v10.1.2 einen Prototyp. Der Test deckt spätere Versionen nicht ab.
- Schließe das Spiel und entferne nur die Dateien der jeweiligen Mod. Behalte NativeModBase, solange ein Modul darauf angewiesen ist. Entferne die von dir installierte `version.dll` erst, wenn keine Mod sie mehr benötigt. Lass gemeinsam genutzte Ordner und Dateien anderer Tools bestehen.

## Für Mod-Autoren

Packe die eigenen Dateien mit ihren Pfaden relativ zu `Anno1800.exe` ins Archiv. Lass den Loader und gemeinsame Konfigurationsdateien weg. Für eine eigenständige ASI-Mod kannst du diesen Markdown-Text übernehmen und `MyMod.asi` durch deinen Dateinamen ersetzen.

```markdown
Benötigt den [Ultimate ASI Loader für Windows x64](https://github.com/ThirteenAG/Ultimate-ASI-Loader/releases/download/x64-latest/version-x64.zip).
Schließe Anno 1800. Falls noch kein ASI-Loader installiert ist und version.dll fehlt, entpacke version.dll einmalig neben Anno1800.exe.
Lass eine vorhandene version.dll unverändert und prüfe zuerst ihre Herkunft.
Entpacke das Mod-Archiv neben Anno1800.exe, sodass scripts/MyMod/MyMod.asi und die zugehörigen Dateien zusammenbleiben.
```
