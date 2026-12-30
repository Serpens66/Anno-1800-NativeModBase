# C2 / C3 · Vorbereitung für den Einzelspieler

Die beiden Kontrollmods verwenden vorhandene Vanilla-Werte. Sie entstanden vor der Integration von C2 und C3 und dienen weiterhin als Vergleich. Die Dateien in `offline/` sind keine installierbaren Mods. Nur in der isolierten Testumgebung verwenden, keine Veröffentlichung oder Installation im Nutzerprofil.

Die [Modder-Anleitung](../../../NativeEnumExtensions/modding.md) beschreibt alle neun regulären Kategorien. Für GenericPopup stehen Mod1 bis Mod60 bereit, für DifficultyCategory Mod1 bis Mod66. Bei C2 zählt die Position in der XML-Liste ab null. Neue Werte hinten anhängen, damit gespeicherte Auswahlen ihre Bedeutung behalten. Die Spielwirkung legt der jeweilige Lua-Mod fest.

Lokale Nachweise zum [Popup-Test](../out/C23/live/regular.md), zum [Startkapital der Vanilla-Option](../out/C23/live/capital.md) und zu [C2 mit Lua und Spielständen](../out/C23/live/integrated-c2.md) liegen im Testordner.

## XML-Audit und Prüfgrenze

Lokale Anno-1800-Extraktion unter `data/config/export/main/asset`, SHA-256 der geprüften Dateien

| Datei | SHA-256 |
| --- | --- |
| assets.xml | 08b6cc7023aa1d834f2e6c2042848a3b3e2f13fcc44735a6248f6b6622d42c6a |
| datasets.xml | 814e866f3bd38b271e0aa4fa91a1080e9e64121d54431d98c74d916739c30a48 |
| properties-toolone.xml | bf8b81d19a54ab1e7086bc7d47e0239857335422cec6e299b527ef77d462593b |
| templates.xml | 099e887c72f97e3a443944e90d45ea544a3d83dd3dd440bf1e420ed709a187f8 |

Geprüft sind die XML-Struktur, Vorgaben, Referenzen und ausgewählten deutschen und englischen Texte. Das Ablesen von Namen und IDs liefert keine Speicher- oder Kapazitätsgarantie. Native Leser, Speicherformate, Eingabeverarbeitung und tatsächliche Spielwirkung sind hier offen. Vor einer nativen Umsetzung den Audit für Ubisoft 34203 und Steam 34201 abschließen.

### C2 · Eigenständige Startoption mit messbarer Wirkung

`datasets.xml` ab Zeile 18322 enthält für DifficultyCategory (416) 33 Namen, keine Mod-Werte. `StartCredits` hat ID 2, `ConstructionCostRefund` ID 3 und der letzte Name `SkyscraperMaintentance` ID 46. Die Schreibweise weicht von `SkyscraperMaintenance` am Balancing-Feld ab. Die fünf Bindungen in `properties-toolone.xml` sind

| Zeile | Eigenschaft und Feld | Inhalt |
| --- | --- | --- |
| 27693 | DifficultySettings/Descriptions | Array mit Description und InfoTip als Assetverweisen |
| 27721 | DifficultySettings/OptionOrder | Array mit HasInvertedOptions |
| 27881 | DifficultySettings/FixedForCampaign | Array mit Fixed |
| 27928 | DifficultySettings/FixedForCreativeMode | Array mit Fixed |
| 34379 | DifficultySettingsScene/AdvancedPages/Item/Options/Item/DifficultySetting | Choice im Seiten- und Optionsvektor |

2002450 (DifficultyBalancing) und 500679 (DifficultySettingsScene) haben keine Basisassets. In 500679 enthält Seite 15121 nach StartShips und StartWithKontor die Choice StartCredits vor RevealedMap. Auf Seite 15122 hat eine Choice kein explizites DifficultySetting. Die Containervorgabe ist ConstructionCostRefund. OptionOrder gibt eine Umkehrung für Fertility, RawMaterial, StartSession und StartSessionIslandSize vor. Die Position auf der Seite stammt aus der Optionsliste. Bei StartShips ist Fixed für die Kampagne gesetzt, bei Revenue für den Kreativmodus. StartCredits fehlt in beiden Sperrlisten.

2002450 referenziert für StartCredits den Text 11026 und das InfoTip 500792 (lokale 500792.json mit Text 11610). Die konkreten Auswahlwerte gehören zum separaten Dataset DCStartCredits (411). `DifficultySettings/StartCredits` enthält je Wert ein Feld ValueName, die Punkte und den Vektor StartProducts. Dessen Schlüssel für Münzen ist das Produkt 1010017. Das Ganzzahlfeld heißt `amount` mit kleinem a. Die Choice SetupStartCredits im DifficultySetup hat die Vorgabe Plenty. Das einfache Preset 141148 lässt das Feld aus, Normal 141149 nennt Medium, Hard 141150 Spare. Der Kreativmodus 9107 erbt über 141470 von 141148. Im Feld DifficultyStartCredits von ConditionCorporationDifficulty werden Flags desselben separaten Datasets verwendet (Beispiel assets.xml Zeile 2344798). Keine Änderung am Erfolgs- oder Profilcode.

Die lokale Mod QuestTimelimit StartOption (Serp) 1.001 macht die vorhandene OptionalQuestTimeout auf Seite 15121 sichtbar. Sie warnt selbst vor Auswirkungen auf interne Quests. Für eine isolierte Kontrolle genügt die Änderung des mittleren Startkapitals. Eine eigene Kategorie braucht zusätzlich einen überprüfbaren Verbraucher für ihre konkreten Auswahlwerte. Die fünf Bindungen allein definieren keinen neuen Spieleffekt.

### C3 · Zwei unterscheidbare Aufrufer und Antworten

`datasets.xml` ab Zeile 5771 enthält für GenericPopup (307) 67 Namen ohne Mod-Werte. Quit hat ID 0, NotImplemented ID 2, ResetConsoleOptionsConfirmation ID 78 und ModdedFailure ID 94. Die fünf Bindungen in `properties-toolone.xml` sind

| Zeile | Eigenschaft und Feld | Vanilla-Beleg |
| --- | --- | --- |
| 40490 | GenericPopup/Popups | 500115 mit 67 Zeilen, getrennt von ErrorPopups |
| 7431 | ActionTriggerPopup/PopupType | Quest 124134 mit SessionStorytellingSpear |
| 8746 | Building/MoveConfirmationPopup | 24829 mit MoveWaterPumpConfirmation, leere Auswahl erlaubt |
| 29004 | QuestConfig/InvitationCancelPopupConfirmation/Item/GenericPopup | 140496 für 119871, 127732 und 135710 mit DontMissStoryQuest, UnificationPrompt und DLC09StoryPopup |
| 67046 | ScenarioMetaInfo/ScenarioResetPopupType | 650, 24719, 1583 und 5858 mit den ResetScenarioConfirmation-Werten GGJ, ElNino, Postman und ExportMaster |

500115 (GenericPopup) hat kein Basisasset. Die Popup-Zeilen enthalten HeaderText und MainText als Assetverweise sowie einen Buttons-Vektor. Pro Button sind Text, Command, Actions, ShortcutIdentifier, HideOnConsole und GamepadAction definiert. Actions nimmt das eingebettete Template Actions mit ActionList auf. TutorialHappiness verwendet beim zweiten Button Benachrichtigungsaktionen. Command ist ein eigenes Stringfeld. Die Vorgabe für ActionTriggerPopup/PopupType und für die Quest-Zeile ist Quit. Unbekannte Werte deshalb ausschließlich offline prüfen. Keine Vermutung über den nativen Rückfall bei ungültigen Werten.

Die Schemabeschreibung zu CloseOnSelectionChange nennt Schließen ohne Aktion bei Auswahlwechsel oder neuem Popup. Diesen Fall von CancelPopup und einer expliziten Schließen-Schaltfläche trennen. IsModal, PauseGame, HideDuringPause und IsUnique separat beobachten. Das Vanilla-Fenster NotImplemented ordnet ConfirmPopup und CancelPopup ursprünglich demselben Button zu. ResetConsoleOptionsConfirmation verwendet zwei Buttons. Die lokale Mod shared_IncompatibleModsPopUp 1.023 ersetzt bereits die Konsolenzeile. Die unfertige shared_PopUp_Serp 1.0 verzichtet bewusst auf Tastenkürzel. Keines dieser Beispiele belegt zuverlässige Rückleitung einer Antwort an einen neuen Aufrufer.

Für die Vergleichsprobe werden nur diese beiden Zeilen testweise ersetzt. Zwei getrennte ActionDelayedActions hängen an der ResetTrigger-Liste des vorhandenen FeatureUnlock 1500004636. Die lokale Abhängigkeit shared_EventOnGameLoaded_Serp 1.02 registriert über SessionEnter einen Ladeereignis-Handler, sperrt das Feature und schaltet es durch den Trigger erneut frei. Die zwei eingebetteten ActionTriggerPopup-Aufrufe erhalten feste Namen. Jeder Button schreibt eine eigene Kennung. Ob Command und der Datei-Zugriff im Spiel funktionieren, muss die Kontrolle erst zeigen. Keine neuen Asset-GUIDs, keine Änderung an den Daten der Abhängigkeit auf dem Datenträger.

## So werden die Kontrollen verwendet

Nur auf stummem, isoliertem Ubisoft-Hintergrunddesktop im Einzelspieler. Vorab laufende Tests, Launcher, vorhandene Installation, Loader und Modliste prüfen. Kontodateien, Profile, Mods und Einstellungen sichern und inventarisieren. Einen freien Testnamen vor dem ersten Start festlegen und prüfen. Für C3 eine unkritische Kopie ohne offene Ereignisse verwenden. Nur die jeweils genannte Mod und ihre benötigte Abhängigkeit aktivieren. Nach jedem Durchgang die Testinstallation zurückbauen, die Belege im Auftragsordner sichern und den Ausgangszustand einschließlich Spielständen und Einstellungen vergleichen. Keine echten Speicherstände überschreiben.

### C2 · Messreihe

1. Im freien Spiel ohne Testmod dieselbe Kartennummer und dasselbe Preset wählen. Auf „Startbedingungen“ (15121) die Reihenfolge, die drei Auswahltexte und die Erklärung zu „Startkapital“ erfassen. Im frischen Spiel unmittelbar bei Übernahme pausieren und den Kontostand vor jeder Kauf- oder Bauaktion erfassen. Einen identischen Zeitpunkt oder nachvollziehbare Zwischenbuchungen verwenden.
2. Mit [Serp_EnumC2Capital](Serp_EnumC2Capital/data/config/export/main/asset/assets.xml) wiederholen. Die einzige Änderung ist die Münzmenge für Mittel. Je Variante die Anzeige beim Wechsel zum nächsten Reiter und zurück, den tatsächlichen Betrag sowie die Auswahl nach manuellem Speichern und nach Autosave überprüfen. Den gespeicherten Auswahlwert anhand eines unabhängig identifizierten Feldes kontrollieren. Der laufende Kontostand allein belegt die gespeicherte Auswahl nicht.
3. Ohne Inhaltsmod erneut laden, separat speichern und mit reaktivierter Mod laden. Die Startgutschrift darf beim Laden nicht erneut anfallen. Bei abweichendem Verhalten erst die Baseline vergleichen. Keine Testvariante darf einen fremden Spielstand oder eine fremde Menüwahl ändern.

| Auswahl | Ohne Testmod | Mit Testmod | Erwartete Differenz vor anderen Buchungen |
| --- | ---: | ---: | ---: |
| Groß (Plenty) | 75000 | 75000 | 0 |
| Mittel (Medium) | 50000 | 51234 | +1234 |
| Klein (Spare) | 25000 | 25000 | 0 |

**Spätere C2-Abnahme.** Die Datei [C2-Mod1.xml](offline/C2-Mod1.xml) ist ausschließlich eine Loader-Probe. Sie fügt Mod1 in allen fünf XML-Bindungen ein, übernimmt zu Vergleichszwecken Text und Infotip der Kontrolle und definiert keinen eigenen Wertevorrat. Vor einem Spieltest eigene, klar unterscheidbare Beschriftung sowie einen tatsächlich geprüften Werte- und Wirkungspfad festlegen. Beispielsweise bei identischem StartCredits-Wert Medium einmal 0 und einmal +1234 durch die neue Einstellung anfordern, falls ein solcher Pfad verfügbar ist. Die Kontrollmod dabei deaktivieren. Zeile allein, invertierte Reihenfolge oder veränderte bestehende Auswahl genügen nicht. Wenn zusätzliche Spiellogik benötigt wird, vor Umsetzung gesondert abstimmen.

Für die erste und höchste bestätigte Mod-Nummer die Anzeige auf genau einer Seite, Reihenfolge, Punkte, Änderung und Rückkehr zur Seite, Voreinstellung, Kampagnen- und Kreativsperre sowie die reale Wirkung der gewählten Alternative getrennt belegen. Die benachbarten Vanilla-Optionen müssen unabhängig bleiben. Einstellungen A → B → A ohne Neustart aus manuellen Ständen und Autosaves miteinander vergleichen. Bei entfernter und wieder aktiver Inhaltsmod die feste Nummer, gespeicherte Wahl und Zuordnung prüfen. Grenzüberschreitungen und beschädigte Felder zuerst offline auf beiden EXEs gegen die Vanilla-Kontrolle testen.

### C3 · Eingaben und Zuordnung

1. [Serp_EnumC3Dialogs](Serp_EnumC3Dialogs/data/config/export/main/asset/assets.xml) zusammen mit [shared_EventOnGameLoaded](../../../../SharedMods/shared_EventOnGameLoaded/modinfo.json) aus [SharedMods](https://github.com/Serpens66/Anno-1800-SharedMods-for-Modders-) aktivieren. Keine anderen Popup-Mods, keine konkurrierende Variante des Ladeereignisses. Die lokale Testfassung der Abhängigkeit hat die Version 1.02. Vor dem Start prüfen, dass im Arbeitsverzeichnis des Spiels keine Datei `Serp_EnumC3.log` existiert. Bei Kollision abbrechen oder einen nachweislich freien Dateinamen für alle sechs Befehle in der Testkopie verwenden.
2. Auf normaler Geschwindigkeit das Ladeereignis auslösen. Die XML-Verzögerungen betragen 7000 und 17000 ms ab dem ResetTrigger. Bei A „Startbedingungen / Startkapital“ und bei B „Merkmale / Einkommen“ sowie jeweils „Bestätigen“, „Abbrechen“ und „Schließen“ erwarten. Zeitpunkt, Screenshot, Pause, Eingabe, sichtbares Schließen, fortgesetzte Simulation und neue Logzeilen getrennt protokollieren. Die Anzeige allein belegt keine Antwort.
3. Für jede Tabellenzeile dieselbe saubere Kopie laden. Je einzelner Betätigung genau die angegebene Zeile in der richtigen Reihenfolge verlangen. Das Log wird angehängt. Zwischen zwei Eingaben auf verspätete oder doppelte Zeilen prüfen. Bleibt die Datei aus, zunächst Command-Ausführung und Schreibzugriff getrennt prüfen. Aus einem fehlenden Log allein keinen Eingabefehler ableiten.

| Durchlauf | A | B | Erwartete neue Zeilen in Reihenfolge |
| --- | --- | --- | --- |
| 1 | Bestätigen | Abbrechen | A.confirm, B.cancel |
| 2 | Abbrechen | Schließen | A.cancel, B.close |
| 3 | Schließen | Bestätigen | A.close, B.confirm |
| 4 | ConfirmPopup | CancelPopup | A.confirm, B.cancel |
| 5 | CancelPopup | ConfirmPopup | A.cancel, B.confirm |

4. Für die Tastaturdurchläufe die tatsächliche Belegung prüfen und ausschließlich fenstergerichtete Eingaben auf dem isolierten Testdesktop nutzen. Eine zusätzliche sichtbare Fenster-Schließen-Funktion separat untersuchen. ESC als CancelPopup und der explizite Button „Schließen“ sind unterschiedliche Fälle. Bei fehlender Schließen-Funktion den Fall als nicht angeboten dokumentieren.
5. Als gesonderte Folgeprobe A ohne Pause mit CloseOnSelectionChange öffnen und ohne Antwort B anfordern. Für die laut Schema stumme Schließung darf kein Button-Marker von A entstehen. Den Lebenszyklus von A unabhängig verfolgen. B muss einmal reagieren. Bei Tastaturwiederholung, schnellem Doppelklick und erneutem Laden darf kein früherer Aufruf eine spätere Eingabe erhalten. Nach Spielende das nur für diesen Versuch erzeugte Log in die Belegablage übernehmen und den Installationszustand wiederherstellen.

**Spätere C3-Abnahme.** [C3-Mod1-Mod2.xml](offline/C3-Mod1-Mod2.xml) fügt zwei separate Zeilen hinzu und ändert die zwei Aufrufe entsprechend. Nur als Offline-XML verwenden, solange beide Mod-Plätze nicht nativ bestätigt sind. Beide alten Popup-Zeilen bleiben in dieser Probe erhalten. Nach Freigabe mit erster und höchster bestätigter Nummer, vertauschten Aufrufreihenfolgen sowie mit einer Vanilla-Zeile als Gegenprobe wiederholen. Das Command-Protokoll belegt den gewählten Button, jedoch noch keine native Antwortzustellung. Für beide Empfänger Anforderung, eindeutige Aufrufinstanz, tatsächlich zugestellte Antwort bzw. Schließereignis und Abschluss separat beobachten. Veraltete, doppelte und an den jeweils anderen Empfänger gerichtete Antworten ausschließen. Die vier Auslöser Aktion, Gebäudeumzug, Questabbruch und Szenario-Neustart getrennt prüfen. Potenziell verändernde Abläufe ausschließlich mit Wegwerfkopien, unveränderte Originale zum Vergleich. Fehler bei gleichen Eingaben auch mit Vanilla-Zeilen als eigenen Befund führen.

## Lokale Offline-Prüfung

Aus dem Workspace mit dem in SharedMods konfigurierten Python und lxml ausführen

    python -B Native/ModDrafts/EnumLab/out/C23/check.py

Der Prüfer nutzt die lokale SharedMods-Konfiguration und Annomod 3.3.0 mit Loader 10.2. Er vergleicht Vorher und Nachher von `diff 1800` für die beiden Mod-Ordner und die zwei XML-Proben. Bei C3 lädt er die genannte Abhängigkeit über `--prepatch`. Er prüft Werte, Aufrufer, Reihenfolge, Buttons und die unveränderten übrigen XML-Felder. Für `check` den konkreten Abhängigkeitsordner an `--mods` übergeben. Mit dem gesamten SharedMods-Sammelordner wurde der Patch im ersten Versuch übersprungen.

Am 29.12.2026 alle vier Diff-Vergleiche bestanden. `check` für beide Kontrollmods jeweils 1 von 1 Patches, keine Fehler oder Warnungen. `complete=false` wegen `--no-guidranges`, keine Online-Registerprüfung. Die sechs extrahierten Command-Ausdrücke ergaben in einem separaten Lua-5.3-Lauf mit simuliertem Dateizugriff die sechs verschiedenen Marker. Kein Spielstart, keine Prüfung einer tatsächlichen Antwort, eines Spielstands oder einer nativen Erweiterung in diesem Paket. Die Testdateien sind lokale Entwürfe. Der Ordner `offline` enthält keine installierbare Mod.
