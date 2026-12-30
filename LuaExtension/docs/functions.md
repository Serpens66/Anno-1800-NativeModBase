# Eigene Funktionen

Alles hier ist neu gebaut und liegt direkt in `g_LuaExt_Serp`, in den Beispielen `ext`. Was vom Python des Spiels kommt, steht in der [Python-Liste](python-functions.md), die Objektliste hat eine [eigene Seite](object-list.md).

Der Teststand steht am [Ende](#teststand).

## Einbinden

In der `modinfo.json` des eigenen Mods `Serp_LuaExtension` bei `ModDependencies` eintragen. Das Skript beginnt dann so:

    if g_LuaExt_Serp == nil then console.startScript("data/scripts_serp/luaext.lua") end
    local ext = g_LuaExt_Serp

    local ok, grund = ext.available()
    if not ok then
        ext.on_error("Meine_ModID", grund)
        return
    end

Eine vollständige Vorlage mit XML ist der Mod `Serp_LuaExtensionExample`.

- **Im Mehrspieler muss das Skript auf allen Rechnern laufen,** zum Beispiel über `ActionExecuteScript`. Sonst fehlen dort Ereignisse und Nachrichten.
- `ext.available()` liefert `true`, oder `nil` und den Grund, etwa eine fehlende NativeModBase. Als zweiter Wert kommt nach `true`, ob die Objekt-Ereignisse gehen.
- `ext.version` ist die Nummer der geladenen Fassung, zurzeit 17. Braucht der Mod etwas Neueres, vorher vergleichen: `if ext.version < 17 then ... end`. „Ab Version“ in dieser Anleitung meint diese Nummer.

**Was nur einmal und was öfter laufen darf.** Startet das Skript bei jedem `SessionEnter`, gilt:

| Aufruf | Mehrfach |
| --- | --- |
| `ext.game.onStart`, `ext.game.onEnd`, `ext.mp.receiver` | erlaubt, derselbe Name ersetzt die alte Funktion |
| `table.insert(ext.event...., f)` | nur einmal je Programmstart, sonst läuft `f` mehrfach. Dafür eine eigene globale Variable prüfen |

**Fehler.** Geht etwas nicht, kommt `nil` und ein Text mit dem Grund zurück. Falsche Arten von Angaben, etwa eine Zahl statt einer Funktion, können einen Lua-Fehler auslösen. Was erst später schiefgeht, zum Beispiel in einem Callback, landet in `ext.on_error(ort, text)`. Ohne eigene Funktion schreibt es die Meldung mit `print`. Es gilt für alle Mods gemeinsam, deshalb die alte Funktion weiter aufrufen:

    local vorher = ext.on_error
    ext.on_error = function(ort, text)
        vorher(ort, text)
        mein_log("LuaExt " .. ort .. ": " .. tostring(text))      -- eigene Funktion
    end

**Nicht selbst aufrufen:** `ext.start`, `ext.poll`, `ext.frame`, `ext.popup.pressed`, `ext.mp.receive` und `ext.mp.newRandom` braucht die Erweiterung selbst. `ext.lost` zählt Ereignisse, die verloren gingen, weil mehr als 4096 warteten.

## Welcher Rechner ruft auf

Im Einzelspieler ist es egal. Im Mehrspieler führt der falsche Weg dazu, dass etwas mehrfach passiert oder ein Desync entsteht:

| Aufrufe | Wer ruft auf | Wo es wirkt |
| --- | --- | --- |
| Lesen: `ext.text.get` und ähnliche, `ext.ts`, `list`-Funktionen, `ext.save.get`, `ext.mouse` | jeder, wie er will | ändert nichts |
| `ext.objects.spawn`, `ext.objects.setOwner`, `ext.tradeRoutes.set`, `create`, `remove`, `ext.save.set`, `change`, `add`, `ext.mp.send`, `ext.mp.call` | **genau ein Rechner** | nächster Tick, auf allen |
| `ext.notify` mit `Participant` oder `Peer` | **genau ein Rechner** | nächster Tick, nur beim Empfänger |
| `info.save`, Änderungen in `ext.inContext`, Vanilla-Befehle, die sich nicht selbst verschicken | **alle im selben Tick**, am besten in einem Empfänger von `ext.mp` | auf jedem Rechner selbst |
| `ext.popup.show`, `ext.notify` ohne Empfänger, `ext.text.setLabel`, `ext.mp.callLocal` | wer es sehen soll | nur auf diesem Rechner |

Ein Tastendruck oder ein Knopf läuft schon auf genau einem Rechner. Läuft ein Skript auf allen, einen auswählen, zum Beispiel den Host:

    local function bin_host()
        if not ext.mp.isMultiplayer() then return true end
        for _, p in ipairs(ext.mp.peers() or {}) do
            if p.Host then return p.Peer == ext.mp.localPeer() end
        end
        return false
    end

    if bin_host() then ext.save.add("Meine_ModID", "durchlauf", 1) end

## Übersicht

| Aufgabe | Funktion |
| --- | --- |
| Alle Objekte auflisten und filtern, auch fremde und in anderen Sessions | [`ext.objects.list`](object-list.md) |
| Objekte aus `ts` aufheben und später weiterbenutzen | [`ext.ts`](#objekte-aus-ts-aufheben-extts) |
| Werte des Spiels als Text lesen | [`ext.text`](#werte-lesen-exttext) |
| Properties und Buffs eines Objekts | [`ext.objects.properties`, `ext.objects.buffs`](#objekte) |
| Template, Properties und Pools eines Assets | [`ext.assets`](#assets-und-pools) |
| Laufende Quests | [`ext.quests.list`](#quests) |
| Inselbesitzer, Kontor, Kartendatei | [`ext.areas`](#inseln) |
| Position, Insel und Objekt unter dem Mauszeiger | [`ext.mouse`](#mauszeiger-extmouse) |
| Handelsrouten auflisten, ändern, anlegen, löschen | [`ext.tradeRoutes`](#handelsrouten) |
| Aktive Mods | [`ext.mods`](#aktive-mods) |
| Daten im Spielstand | [`ext.save`](#daten-im-spielstand-extsave) |
| Mitspieler, Daten an alle Rechner | [`ext.mp`](#mehrspieler-extmp) |
| Meldung am Rand für einen Spieler oder Rechner, mit Sprungziel | [`ext.notify`](#meldungen-extnotify) |
| Meldung mit Porträt, freiem Text und Knöpfen, die Lua aufrufen | [`ext.notify`](#charakter-meldungen-mit-lua-knöpfen) |
| Welcher Spieler und welcher Trigger das Skript gestartet hat | [`ext.trigger`](#spieler-des-triggers-exttrigger) |
| Fenster mit freiem Text und Knöpfen | [`ext.popup`](#fenster-extpopup) |
| Texte des Spiels lesen und ändern | [`ext.text.label`, `ext.text.setLabel`](#texte-ändern) |
| Vanilla-Befehle ohne Netzweg auf allen Rechnern ausführen | [`ext.mp.call`](#vanilla-befehle-auf-allen-rechnern-extmpcall) |
| Kamerabefehle nur auf diesem Rechner, ohne Desync | [`ext.mp.callLocal`](#kamerabefehle-nur-auf-diesem-rechner-extmpcalllocal) |
| Schiffe und Gebäude erzeugen, mit OID zurück | [`ext.objects.spawn`](#schiffe-und-gebäude-erzeugen-extobjectsspawn) |
| Schiff den Besitzer wechseln lassen | [`ext.objects.setOwner`](#besitzer-eines-schiffs-ändern) |
| In fremden Sessions oder für andere Teilnehmer arbeiten | [`ext.inContext`](#andere-session-oder-anderer-teilnehmer-extincontext) |
| Mitbekommen, dass ein Spiel beginnt oder verlassen wird | [`ext.game`](#beginn-und-ende-eines-spiels-extgame) |
| Besitzerwechsel, Handel, Tasten, Spielstand geladen, Zeitgeber | [Ereignisse](#ereignisse) |
| Funktionen aus dem Python des Spiels | [`ext.python`](python-functions.md) |

## Werte lesen: ext.text

Liest dieselben Ausdrücke, die in Texten und Infotips stehen, direkt und ohne Umweg. Das geht auch für Objekte in Sessions, die gerade nicht angezeigt werden.

    ext.text.get("Participants Participant(0) Profile CompanyName")   -- immer Text
    ext.text.value(ext.text.object(oid) .. " Owner")                  -- Zahl, true/false oder Text
    ext.text.exists(ext.text.object(oid) .. " GUID")                  -- true, false oder nil und Grund
    ext.text.list(ext.text.object(oid) .. " ItemContainer Cargo", { "Guid", "Value" })

- Die äußeren eckigen Klammern dürfen fehlen.
- `object(oid)` baut den Anfang für ein Objekt, auch bei negativen OIDs.
- `list` liest alles, was `Count` und `At(n)` hat. Ohne die zweite Angabe ist `At(n)` selbst der Wert.
- Ob ein Objekt existiert, immer mit `GUID` prüfen. `object(oid)` allein oder nur ein Property-Name gilt nie als vorhanden.
- **Nur zum Lesen.** Ausdrücke mit `Set...` oder `...Net` ändern das Spiel wirklich.
- Enthält das Ergebnis selbst `[...]`, etwa in einem Firmennamen, wertet das Spiel auch das aus.

Einige Daten sind keine Listen, sondern durchnummerierte Werte mit eigener Anzahl, zum Beispiel bei Items. Dafür eine Schleife mit [`ext.ts`](#objekte-aus-ts-aufheben-extts):

    local item = ext.ts.GetItemAssetData(guid)
    for i = 0, item.GetAdditionalOutputCount() - 1 do
        print(item.GetAdditionalOutputProduct(i), item.GetAdditionalOutputAmount(i))
    end

## Objekte aus ts aufheben: ext.ts

In Vanilla antwortet ein gemerktes Objekt aus `ts` für das, was zuletzt abgefragt wurde. `ext.ts` funktioniert wie `ts`, aber jedes Objekt daraus darf man behalten. Ab Version 16.

    local a, b = ts.GetAssetData(1010343), ts.GetAssetData(1010517)
    print(a.Text)                    -- falsch: der Text von 1010517

    local a, b = ext.ts.GetAssetData(1010343), ext.ts.GetAssetData(1010517)
    print(a.Text, b.Text, a.Text)    -- immer richtig, auch viel später

- **Für ganze Skripte:** `local ts = g_LuaExt_Serp.ts` an den Anfang der Datei setzen, der Rest bleibt gleich.
- **Der Grund:** Das Spiel hat für alle Objekte aus `ts` nur einen gemeinsamen Weg. `ext.ts` merkt sich zu jedem Objekt seinen eigenen und geht ihn bei jedem Zugriff neu, von `ts` an.
- **Gelesen wird immer der aktuelle Stand**, nicht der vom Zeitpunkt des Merkens. Werte wie Zahlen und Texte bleiben normale Lua-Werte.
- **Session und Teilnehmer** gelten wie beim Zugriff, nicht wie beim Merken. Das betrifft Ausdrücke wie `Area.Current`, auch in [`ext.inContext`](#andere-session-oder-anderer-teilnehmer-extincontext).
- **Etwas langsamer als `ts`:** Jeder Zugriff wiederholt den ganzen Weg. In Schleifen über Tausende Werte den Wert in einer lokalen Variable merken.
- Aufrufe immer mit Punkt schreiben, nicht mit Doppelpunkt.
- `session.getObjectByID` gehört nicht zu `ts`. Dort weiterhin die OID merken und das Objekt neu holen.

## Texte ändern

    ext.text.label(1010372)                        -- "Marktplatz"
    ext.text.setLabel(1010372, "Mein Marktplatz")  -- überall, wo das Spiel den Text neu aufbaut
    ext.text.setLabel(1010372)                     -- Original zurück

- Die Nummer ist die GUID aus den `texts_*.xml`. Sie muss dort schon einen Text haben, für eigene Texte also einen Platzhalter anlegen.
- Der Text darf Formatierung und Ausdrücke wie `[AssetData(1010017) Text]` enthalten. Eckige Klammern müssen aufgehen. Eingaben von Spielern deshalb vorher von `[` und `]` befreien.
- Gilt nur auf diesem Rechner, bis ein Spielstand geladen, Anno beendet oder die Sprache gewechselt wird. Nach dem Laden neu setzen, am einfachsten in [`ext.game.onStart`](#beginn-und-ende-eines-spiels-extgame).
- Schon angezeigte Beschriftungen können bis zum nächsten Aufbau alt bleiben.
- Höchstens 4000 Bytes, ein Umlaut zählt zwei.

## Beginn und Ende eines Spiels: ext.game

Lua gehört zum laufenden Programm, nicht zum Spielstand. Lädt der Spieler ein anderes Spiel, ohne Anno zu beenden, bleiben alle Variablen, Ereignisfunktionen und mit `system.start` gestarteten Threads erhalten. `OnSessionEnter` hilft nicht weiter, es kommt bei jedem Sessionwechsel.

    local stand = {}                                       -- gehört zu einem Spiel

    ext.game.onStart("Meine_ModID", function(e)            -- bei jedem Betreten, auch für das gerade laufende Spiel
        stand = ext.save.get("Meine_ModID") or {}
        if e.NewGame then print("neues Spiel") end
        system.waitForGameTimeDelta(700)                   -- warten ist erlaubt
        print("die Uhr läuft")
    end)

    ext.game.onEnd("Meine_ModID", function() stand = {} end)

    ext.game.thread(function(pause)                        -- wie system.start, endet aber mit dem Spiel
        while true do
            print("noch im selben Spiel")
            system.waitForGameTimeDelta(pause)
        end
    end, 60000)

    ext.game.isRunning()                                   -- true, false oder nil und Grund

- **`onStart` und `onEnd` dürfen bei jedem Skriptstart aufgerufen werden**, auch bei jedem `SessionEnter`. Derselbe Name ersetzt die Funktion, sie läuft dadurch nicht noch einmal.
- **`onStart` läuft, sobald das Spiel geladen ist**, also schon vor „Segel setzen“ und vor `OnSessionEnter`. Was erst danach geht, zum Beispiel Freischaltungen, hinter ein `waitForGameTimeDelta`.
- **Titelbildschirm und „Fortsetzen“:** Im Einzelspieler lädt das Spiel dabei nicht neu, derselbe Stand läuft weiter. `onEnd` läuft trotzdem beim Verlassen und `onStart` beim Fortsetzen erneut, dann mit `e.Resumed = true`. Was nur einmal je Spielstand passieren soll, deshalb in [`ext.save`](#daten-im-spielstand-extsave) vermerken.
- `onStart` läuft auf jedem Rechner. Änderungen am Spiel wie sonst auch nur über `ext.mp.send` oder in einem Skript, das auf allen Rechnern läuft.
- **In `onEnd` nur Lua aufräumen.** Die Spielwelt verschwindet gerade, kein `ext.mp.send` und kein `ext.save`. Es darf dort nicht gewartet werden.
- `thread` läuft sofort bis zum ersten Warten und dann mit den Ticks des Spiels. Fehler darin gehen an `ext.on_error`, statt still zu verschwinden.
- **Die Erweiterung räumt selbst auf:** offene und wartende Fenster, Meldungen, die `done`-Funktionen von `tradeRoutes` und `spawn` und noch nicht gemeldete Ereignisse des alten Spiels. Ihre Funktionen laufen im nächsten Spiel nicht mehr.
- Ob derselbe Spielstand noch einmal geladen wurde oder ein anderer, sagt `ext.game` nicht.
- Neben `shared_LuaMedium` geht es auch. Dessen `StopAllThreads` beendet beim Verlassen dieselben Threads.

Das Ende erkennt die Erweiterung daran, dass das Spiel seine Oberfläche schließt (`OnLeaveUIState` 63, dann 170). Bleibt das einmal aus, laufen `onEnd` und das Aufräumen direkt vor dem nächsten `onStart`. Ab Version 17.

## Fenster: ext.popup

    ext.popup.show{
        Header = "Handel",
        Text = "Angebot annehmen?\n<b>500</b> [AssetData(1010017) Text]",
        Buttons = { "Ja", "Nein" },
        OnClose = function(knopf)
            if knopf == 1 then ext.mp.send("Meine_ModID_handel", { annehmen = true }) end
        end,
    }

- Höchstens drei Knöpfe, mehr zeigt das Spiel nicht an. Für mehr Auswahl weitere Fenster nacheinander öffnen. Ohne `Buttons` gibt es einen Knopf „OK“.
- `OnClose` bekommt die Nummer des Knopfs. `nil` heißt, das Fenster verschwand ohne Knopf, zum Beispiel durch einen Sessionwechsel.
- Wird das Spiel verlassen oder ein anderes geladen, sind offene und wartende Fenster weg. `OnClose` läuft dann nicht mehr.
- Mehrere Fenster warten aufeinander, auch die von verschiedenen Mods.
- Es geht auch in der Pause.
- Das Fenster erscheint nur auf dem Rechner, der `show` aufruft. Auch `OnClose` läuft nur dort. Änderungen am Spiel deshalb über `ext.mp.send`.
- Der Mod muss mit seiner `assets.xml` aktiv sein. Er benutzt den Fenstertyp `NotImplemented`, den das Spiel selbst nicht öffnet. `shared_PopUp` nimmt einen anderen, beide gehen nebeneinander.

## Meldungen: ext.notify

Zeigt die normalen Sidenotifications des Spiels. Aussehen, Symbol, Ton und Text kommen wie immer aus einem Asset mit dem Template `Notification`, darin als `NotificationType` das Template `SideNotification`.

    ext.notify{ GUID = 500694 }                            -- nur auf diesem Rechner, sofort
    ext.notify{ GUID = 500694, Participant = 1 }           -- bei Teilnehmer 1, im Koop bei allen Partnern
    ext.notify{ GUID = 500694, Peer = 2 }                  -- nur auf Rechner 2

Mit Sprungziel, in beliebiger geladener Session:

    ext.notify{ GUID = 500694, OID = oid, Participant = 1 }
    ext.notify{ GUID = 500694, SessionGUID = 180023, x = 500, z = 700 }

- **Kein Desync zu erwarten:** `ui.showNotification` trägt jede Meldung in ein Protokoll ein, das das Spiel zwischen den Rechnern vergleicht. Zeigt nur ein Rechner sie an, unterscheiden sich die Einträge. `ext.notify` nimmt den Weg, den das Spiel für seine Angriffswarnungen nutzt. Der schreibt dort nichts hinein.
- **Mit `Participant` oder `Peer`** ruft es genau ein Rechner auf, es erscheint mit dem nächsten Tick. `true` heißt dann nur „verschickt“. Echte Fehler meldet der Zielrechner über `ext.on_error`, eine bloße Ablehnung nicht. Läuft das Skript ohnehin auf allen Rechnern, stattdessen selbst prüfen, ob dieser gemeint ist, und ohne `Participant` und `Peer` aufrufen.
- **Sprungknopf:** Er hängt an `HasJumpLocation` im Asset (Standard ist 1). Ohne Ziel im Aufruf führt er nirgendwohin, solche Assets also mit `<HasJumpLocation>0</HasJumpLocation>` anlegen. Ein Ziel geht nur bei `SideNotification`.
- **Sperrzeit:** `NotificationBlockingTime` steht in Millisekunden. Das Beispiel 500694 (Schiff wird angegriffen) sperrt sich für 15 Minuten, für eigene Meldungen also besser ein eigenes Asset mit kleinem Wert.
- **Freier Text:** vorher auf dem jeweiligen Rechner mit [`ext.text.setLabel`](#texte-ändern) den Text ändern, den das Asset verwendet.
- **Abgelehnt** wird eine Meldung zum Beispiel, wenn dieselbe noch steht oder ihre `NotificationBlockingTime` läuft, in den ersten Sekunden des Spiels oder wenn sie gesperrt ist. Beim direkten Aufruf kommt dann `nil` und, wenn vorhanden, der Grund des Spiels.
- **Vorsicht mit XML-Bedingungen:** Bedingungen wie `NotificationTriggered` reagieren vermutlich auch hierauf, dann aber nur auf diesem Rechner. Daran keine Aktion hängen, die das Spiel verändert.

### Charakter-Meldungen mit Lua-Knöpfen

Die Meldung mit Porträt, wie bei den Angeboten der Händler (`CharacterNotification` mit `ThirdpartyNotificationButtons`). Ab Version 15.

    local m = ext.notify{
        Text = "Die Piraten verlangen 10.000 Münzen.",
        Profile = 73,                                          -- GUID des Charakters
        Buttons = {
            { Icon = 500109, OnClick = function() ext.mp.send("Meine_ModID_tribut", { zahlen = true }) end },
            { Icon = 500108 },                                 -- schließt nur
        },
        OnClose = function() end,                              -- verschwunden, ohne dass jemand einen Knopf gedrückt hat
        CloseIf = function() return krieg_begonnen end,        -- wird laufend gefragt, true schließt die Meldung
    }
    m.isOpen()   m.close()

| Feld | Bedeutung |
| --- | --- |
| `Text` | freier Text wie bei [`setLabel`](#texte-ändern) oder die GUID eines Textes |
| `Profile` | Charakter für Porträt und Name |
| `Buttons` | bis zu drei, mehr zeigt das Spiel nicht an: `Icon` (Pflicht), `Infotip` (GUID), `OnClick`, `StaysOpen = true` lässt die Meldung nach dem Klick offen |
| `OnClose` | läuft auch bei Zeitablauf (im Test 30 Sekunden nach dem Erscheinen) und nach `m.close()`, aber nicht nach einem schließenden Knopf |
| `CloseIf` | nach einem Fehler darin wird sie nicht mehr gefragt |
| `GUID` | eigenes `Notification`-Asset als Vorlage, zum Beispiel für andere Anzeigedauer, anderen Ton oder Untertitel. Dann sind `Text` und `Profile` freiwillig. Es braucht mindestens so viele Knöpfe, wie `Buttons` hat. Ohne `Buttons` bleiben seine eigenen |

- **Kein Trigger, keine Freischaltung und kein XML je Kombination nötig.** Der Mod bringt eine Vorlage mit.
- **Die Funktionen laufen nur auf dem Rechner, der `ext.notify` aufruft.** Änderungen am Spiel deshalb über `ext.mp.send`.
- **`Participant` und `Peer`** gehen mit `Text` und `Profile`, aber nicht mit Funktionen, denn die lassen sich nicht verschicken. Dann eine Nachricht mit `ext.mp.send` schicken und `ext.notify` in ihrem Empfänger aufrufen. Im Koop bekommt so jeder Partner seine eigene Meldung, und beide können drücken. Der Empfänger der Antwort muss also damit rechnen, dass sie zweimal kommt.
- **Höchstens acht Meldungen mit freiem Text gleichzeitig**, für alle Mods zusammen. Mit der GUID eines Textes gibt es diese Grenze nicht.
- **In der Pause** blendet das Spiel seine Oberfläche samt Meldung aus. Danach ist sie wieder da.
- **Drei Knöpfe** ragen seitlich etwas über die Meldung hinaus, lassen sich aber normal drücken.
- **Mehrere Meldungen** zeigt das Spiel nacheinander. Eine wartende gilt schon als offen.
- **Laden bei offener Meldung:** Das Spiel speichert sie mit, aber ohne den freien Text. Die Erweiterung schließt sie deshalb nach dem Laden (ab 0.16.1). `OnClose` läuft dabei nicht (ab Version 17).
- **Bestehende Mods** mit Trigger und Firmennamen laufen unverändert weiter.

## Spieler des Triggers: ext.trigger

Startet ein Trigger oder eine Quest ein Skript mit `ActionExecuteScript`, sagt `ext.trigger()`, für wen. Ein Skript reicht damit für alle Spieler, auch im Mehrspieler. An der XML ändert sich nichts. Ab Version 15.

    local t = ext.trigger()          -- ganz am Anfang des Skripts, vor dem ersten coroutine.yield()
    if t then
        print(t.Participant)         -- Teilnehmer, für den der Trigger ausgelöst hat
        print(t.GUID)                -- GUID des Triggers
        print(t.QuestID)             -- laufende Nummer der Quest, falls es eine war
    end

- Das Skript läuft weiterhin auf allen Rechnern, und überall kommt derselbe Wert. Für „nur beim betroffenen Spieler“ mit dem Teilnehmer dieses Rechners vergleichen.
- Felder ohne Wert fehlen. `nil` und der Grund kommen, wenn kein Trigger das Skript gestartet hat.
- Nach dem ersten `coroutine.yield()` gibt es die Angaben nicht mehr. Die Tabelle vorher in einer lokalen Variable merken.
- `g_LuaExt_Serp` muss schon geladen sein. Bei einem Trigger, der gleich beim Start auslöst, das Laden an den Anfang desselben Skripts setzen.

## Andere Session oder anderer Teilnehmer: ext.inContext

Das Spiel startet jedes Skript mit der angezeigten Session und dem eigenen Teilnehmer. Beides ist auf jedem Rechner anders. `inContext` legt es für einen Aufruf fest:

    ext.inContext({ OID = oid }, function()
        session.getObjectByID(oid):addUpgrade(191146)     -- geht auch, wenn die Session nicht angezeigt wird
    end)
    ext.inContext({ Participant = 26 }, function() return ts.Unlock.GetIsUnlocked(100438) end)

- Angaben: `OID` oder `AreaID`, dazu oder allein `Participant`.
- `ts.Area.Current` bleibt auch mit `AreaID` die Insel, die dieser Rechner gerade zeigt. Für Lagerbestände einer bestimmten Insel mit `{ Participant = Besitzer }` lesen: `ext.text.get("Area Area(8514) Economy StorageAmount(1010196)")`. Mit einem anderen Teilnehmer kam im Test `nil`.
- Zurück kommen `true` und die Ergebnisse der Funktion, oder `nil` und der Grund.
- Die Funktion darf nicht warten (`coroutine.yield`).

**Änderungen im Mehrspieler** müssen auf allen Rechnern im selben Tick passieren. Für einzelne Buffs, Fahrbefehle und einige andere gibt es [`ext.mp.call`](#vanilla-befehle-auf-allen-rechnern-extmpcall). Für alles andere, auch mehrere Schritte zusammen, beides verbinden:

    ext.mp.receiver("Meine_ModID_buff", function(d)
        ext.inContext({ OID = d.oid }, function() session.getObjectByID(d.oid):addUpgrade(d.buff) end)
    end)
    ext.mp.send("Meine_ModID_buff", { oid = oid, buff = 191146 })

- Ausnahme: `debugStop` und `setDebugInvincible` verschicken sich selbst. Im Empfänger nur ausführen, wenn `info.mine` gilt.
- Nur Freischaltungen setzen, die je Teilnehmer gelten. Andere können dauerhaft im Ubisoft-Konto landen.
- Das Ergebnis danach mit `ts.Unlock.GetIsUnlocked` prüfen. Im Test ließ sich GUID 100441 bei Teilnehmer 26 nicht sperren, ohne Fehlermeldung.

## Besitzer eines Schiffs ändern

    ext.objects.setOwner(oid, 17)

- Auf einem Rechner aufrufen, es wirkt mit dem nächsten Tick auf allen. Geld und Handelsrechte sind nicht nötig, das Schiff darf in jeder geladenen Session sein.
- Gebäude werden abgelehnt, weil ihre Insel sonst beim alten Besitzer bliebe.
- Gibt ein Mensch sein einziges Flaggschiff an eine KI ab, erschien im Test jedes Mal ein zusätzliches Flaggschiff (GUID 101121), auf beiden Rechnern gleich.

## Schiffe und Gebäude erzeugen: ext.objects.spawn

    -- Schiff, höchstens 20 Felder von der Stelle entfernt
    ext.objects.spawn({ GUID = 100438, SessionGUID = 180023, x = 500, z = 700, Owner = 17, Radius = 20 },
        function(oid, grund) print(oid, grund) end)

    -- Gebäude auf einer fremden Insel
    ext.objects.spawn{ GUID = 1010343, SessionGUID = 180023, x = 500, z = 700, Owner = 25, Rotation = 90,
        Check = { IslandOwner = false } }

- Auf **einem** Rechner aufrufen. Das Objekt entsteht mit dem nächsten Tick auf allen.
- Rückgabe: `true`, wenn der Auftrag geprüft und verschickt ist, sonst `nil` und der Grund.
- Letzte Angabe, optional: eine Funktion, die danach nur auf dem aufrufenden Rechner läuft. Sie bekommt die OID, oder `nil` und den Grund. Ohne sie meldet `ext.on_error` einen späten Fehler.
- Freischaltung, Region und Baukosten werden nie geprüft, Geld und Waren bleiben unverändert.
- Vorher einen Spielstand sichern.
- Direkt an einem Hafen rückt das Spiel ein neues Schiff ins freie Wasser, im Test bis zu 11 Felder weit, auch bei `Radius` 0. Die genaue Stelle danach über die OID lesen.
- Ein fremdes Gebäude zählt im Baumenü bei „Auf dieser Insel“ mit.
- **Fremde Gebäude auf einer Insel:** Ein fremder Betrieb verbraucht die Arbeitskraft der Insel, auf der er steht. Der Einfluss des Inselbesitzers ändert sich nicht.
- **Inselübernahme:** Bei „Insel erobern“ verschwinden nur die Gebäude des Verlierers. Gebäude aller anderen Teilnehmer bleiben mit OID und Besitzer stehen. Bei „Anteile beanspruchen“ bleibt alles, wie es ist.

| Feld | Bedeutung |
| --- | --- |
| `GUID`, `SessionGUID`, `x`, `z`, `Owner` | Pflicht. Die Session muss geladen sein, die GUID darf kein Pool sein |
| `Radius` | 0 (ohne Angabe) bis 100. 0 heißt: genau dort oder gar nicht |
| `Rotation` | 0, 90, 180 oder 270, nur Gebäude |
| `Variation` | ab 0, nur Gebäude |
| `MainBuilding` | OID des Hauptgebäudes, nur für Module wie Felder. Es muss auf derselben Insel stehen |
| `Check` | abschaltbare Beschränkungen, nur Gebäude |

**Beschränkungen.** Ohne `Check` gelten alle. Einzelne schaltet `false` ab, `Check = false` schaltet alle ab:

| Feld in `Check` | Wenn eingeschaltet |
| --- | --- |
| `Island` | Das Gebäude liegt ganz auf einer Insel, in einer erlaubten Zone. `false` schaltet auch `IslandOwner` ab |
| `IslandOwner` | Die Insel gehört `Owner` |
| `Ground` | Gelände, Straßen und Hindernisse passen. Minen und Ähnliches brauchen einen freien Bauplatz im Umkreis von 5 Feldern und übernehmen dessen Stelle und Richtung |
| `Unique` | Grenzen wie „nur einmal je Insel“ gelten. Steht dasselbe begrenzte Gebäude schon auf der Insel, zählt es mit, auch wenn es einem anderen Teilnehmer gehört |
| `Module` | Module brauchen ein `MainBuilding`, das sie annimmt und noch Platz hat |

- Ob andere Objekte im Weg stehen, prüft das Spiel immer mit. Das entfällt nur mit `Check = false`. Dann landet das Gebäude auf der nächsten Rasterstelle.
- Nur wenn alle Beschränkungen gelten, wiederholt das Spiel seine eigene vollständige Bauprüfung.
- Ein Bauplatz wird nur belegt, wenn die Insel demselben Teilnehmer gehört wie das Gebäude. Ein fremdes Gebäude steht also nur auf dem Platz, ohne ihn zu belegen.
- Nicht möglich: Straßen, Schienen, Brücken, reine Deko ohne Gebäude-Eigenschaft und Positionen außerhalb der Karte.

## Objekte

    local p = ext.objects.properties(oid)[289]    -- true oder nil, Nummern wie bei getObjectGroupByProperty
    local b = ext.objects.buffs(oid)              -- { 191146, ... } Buffs des Objekts, {} wenn keine

`ext.objects.buffs` nennt jeden Buff am Objekt, egal woher er kommt:

| Woher | Was in der Liste steht |
| --- | --- |
| Item in Gildenhaus, Rathaus oder Schiff | die GUID des Items |
| Item-Set, zum Beispiel im Museum | die GUID aus `SetBuff` am Ziel, dazu die Items selbst am Museum |
| Fest | die GUID des Festeffekts, solange das Fest läuft |
| Aktiviertes Item | die GUID aus `ActiveBuff`, solange es wirkt, zum Beispiel 192174 bei der Piratenflagge |
| Statuseffekt eines Geschosses | die gerade laufende Stufe, einmal je Treffer |
| `addUpgrade` | die GUID des Buffs |

- **Doppelte Einträge:** Zwei Gildenhäuser mit demselben Item ergeben zwei Einträge. Ohne `AllowStacking` wirkt der Buff trotzdem nur einmal.
- **Mörser:** Das Schiff, das ihn benutzt, bekam im Test keinen Buff, obwohl das Item einen `ActiveBuff` hat. Das Benutzen meldet `OnItemActionCompleted`.
- **Ganze Kette abfragen:** Ob ein Objekt irgendeine Stufe einer Kette hat, sagt `Attackable.GetIsPartOfActiveStatusEffectChain(guid)`. Pro Tick nur eine GUID fragen: Im Test bekamen alle weiteren GUIDs im selben Tick die Antwort der ersten.

## Assets und Pools

    ext.assets.template(1010371)        -- "Warehouse"
    ext.assets.properties(1010371)      -- { [3] = true, ... }
    ext.assets.pool(192951)             -- { { GUID = ..., Weight = ... }, ... } direkte Einträge
    ext.assets.poolContent(192951)      -- { guid, ... } mit allen Pools darin, jede GUID einmal

- Gezeigt wird der Stand im laufenden Spiel, also mit allen Änderungen durch Mods.
- Erkannt werden AssetPool, ItemEffectTargetPool, RewardPool, RewardItemPool, die Pools je Region, QuestPool, TextPool und QuestLine.
- `Weight` gibt es bei AssetPools, QuestPools und Textpools. Ein AudioText in einem Textpool hat keins.
- **Gruppen:** QuestPools und Textpools nennen oft eine ganze Gruppe aus `assets.xml`. Dann kommen alle passenden Assets daraus, auch aus Untergruppen. Bei ihnen steht die Nummer der Gruppe in `Group`, und `Weight` gilt für die Gruppe als Ganzes.
- Wie im Spiel zählen bei QuestPools nur Quests und Questlines aus der Gruppe. Eine Gruppe, die es nicht gibt, wird übergangen.
- `poolContent` öffnet auch Questlines und liefert deren Quests. Ob eine Quest gerade starten darf, sagt die Liste nicht.
- Hat ein Textpool Unterpools, wählt das Spiel bei Sprachausgabe nur zwischen ihnen und beachtet seine eigenen Texte nicht. Die Liste enthält beides.

Bei Pools je Region (RegionRewardPool) kommen nur die Einträge der acht Regionen des Originalspiels. Einträge für zusätzliche Regionen durch native Mods fehlen.

## Quests

    for _, q in ipairs(ext.quests.list{ GUID = 153179, Participant = 0 }) do
        print(q.QuestID, q.State)
    end

- Filter: `GUID`, `Participant`, `State`, alle optional.
- Felder: `QuestID` (für `ts.Quests.GetQuest`), `GUID`, `State`, `Participant`, `GiverGUID`, `SessionGUID`, `StartTime`, `ActiveTime`, `EndTime`.
- `State` ist `Triggered`, `Active`, `Reachable`, `Reached`, `Failed`, `AbortedAutomatically` oder `AbortedManually`.

## Inseln

    for _, a in ipairs(ext.areas.list()) do
        local insel = ext.areas.island(a.AreaID)
        print(a.AreaID, a.Owner, a.KontorOID, insel.MapFilePath, insel.Label)
    end

- `list` liefert alle Gebiete aller geladenen Sessions: `AreaID`, `IslandID`, `SessionID`, `SessionGUID`, `Owner`, `KontorOID`, `WasEverOwned`. `Owner` und `KontorOID` sind `nil`, wenn niemand dort siedelt.
- AreaID und IslandID gelten nur in einem Spiel. Um eine Insel in jedem Spiel wiederzuerkennen, Session-GUID und `MapFilePath` nehmen. `Label` haben nur wenige Inseln, zum Beispiel Crown Falls.

## Mauszeiger: ext.mouse

    local m = ext.mouse()
    print(m.x, m.z, m.AreaID, m.OID)

- Felder: `SessionID`, `SessionGUID`, `x`, `y`, `z`, `AreaID`, `IslandID`, `OID`. `AreaID` und `IslandID` sind außerhalb von Inseln `nil`, `OID` ohne Objekt unter dem Zeiger.
- Auf der Weltkarte kommt `nil` und der Grund, dort ist keine Session zu sehen.
- Mit dem Ereignis `OnKeyPressed` lassen sich so eigene Werkzeuge bauen.
- Jeder Rechner hat seinen eigenen Zeiger. Soll daraus etwas im Spiel folgen, die Werte mit `ext.mp.send` verschicken.

## Handelsrouten

    for _, r in ipairs(ext.tradeRoutes.list{ Participant = 0 }) do
        print(r.RouteID, r.Name, #r.Ships, table.concat(r.Errors, ", "))
        for _, s in ipairs(r.Stations) do
            for _, w in ipairs(s.Goods) do print(s.AreaID, w.GUID, w.Amount, w.Loading) end
        end
    end

- Filter: `Participant` und `RouteID`, beide optional.
- Route: `RouteID`, `Name`, `Participant`, `Type` (`Normal`, `Charter`, `Oil`, `Mail`), `FolderID`, `Ships` (OIDs), `Stations`, `Errors`.
- Station: `StationID`, `AreaID`, `Goods`, `WaitUntilFull`, `WaitUntilEmpty`, `ThrowOverboard`, `HasTradeRights`.
- Ware: `GUID`, `Amount`, `Loading` (`true` lädt ein, `false` aus), `Slot`.
- `Errors` nennt die zuletzt gemeldeten Fehler mit den Namen aus dem Datensatz `TradeRouteError`, zum Beispiel `NoShips` oder `StorageFull`. Für Nummer 13 hat das Spiel keinen Namen, sie bleibt eine Zahl. Im Test stand sie immer neben Fehlern, wegen denen das Schiff pausierte.
- **`Errors` ist im Mehrspieler nicht auf allen Rechnern gleich.** Jeder Rechner kannte im Test nur die Fehler der Routen seines eigenen Teilnehmers, bei fremden Routen war die Liste leer. Davon nichts abhängig machen, was auf allen Rechnern gleich laufen muss. Alles andere an den Routen war gleich.
- Hat eine Station keine Handelsrechte oder keinen passenden Anleger, pausiert das Schiff, bis das behoben ist.

### Routen ändern, anlegen und löschen

    -- eine Menge ändern: Route lesen, Wert ändern, Stationen zurückgeben
    local route = ext.tradeRoutes.list{ RouteID = 9 }[1]
    route.Stations[1].Goods[1].Amount = 20
    ext.tradeRoutes.set(9, { Stations = route.Stations })

    ext.tradeRoutes.set(9, { Name = "Holz", Ships = { oid1, oid2 } })

    ext.tradeRoutes.create({
        Participant = 0, Name = "Neu", Ships = { oid1 },
        Stations = {
            { AreaID = 9730, Goods = { { GUID = 1010196, Loading = true, Amount = 40 } } },
            { AreaID = 9731, Goods = { { GUID = 1010196, Loading = false } } },
        },
    }, function(id, grund) print(id, grund) end)

    ext.tradeRoutes.remove(9)

- Auf **einem** Rechner aufrufen. Die Änderung passiert mit dem nächsten Tick auf allen Rechnern.
- Rückgabe: `true`, wenn der Auftrag geprüft und verschickt ist, sonst `nil` und der Grund.
- Letzte Angabe, optional: eine Funktion, die danach nur auf dem aufrufenden Rechner läuft. Sie bekommt die RouteID, oder `nil` und den Grund. Ohne sie meldet `ext.on_error` einen späten Fehler. Die anderen Rechner melden ihn immer über `ext.on_error`, auch eine normale Ablehnung wie ein unpassendes Schiff.
- Ändern zwei Rechner dieselbe Route im selben Tick, gilt auf allen die zuletzt ausgeführte Änderung. Löschen beide, bekommt der zweite `trade route does not exist`.
- Bei `set` bleibt alles, was fehlt. Eine angegebene Liste (`Stations`, `Ships`, `Goods`) ersetzt die alte ganz.
- Bestehende Stationen mit ihrer `StationID` angeben. Dann fahren Schiffe dorthin weiter. Ohne `StationID` entsteht eine neue Station.
- `Amount` darf fehlen, dann gilt die übliche Menge. `Slot` zählt ab 0, für Laden und Entladen getrennt, und wird sonst selbst vergeben.
- `Type` ist `Normal` (ohne Angabe), `Oil` oder `Mail`. Mengen, Plätze und erlaubte Waren kommen aus den Einstellungen des laufenden Spiels, also auch aus Mods. Ohne Mods: `Normal` und `Mail` 1 bis 50 und 8 Plätze, `Oil` 1 bis 400 und 1 Platz.
- `Name` hat höchstens 64 Zeichen, Emojis zählen doppelt. Ein leerer Name (`""`) stellt den Standardnamen wieder her.
- Ein Schiff, das gerade zwischen zwei Sessions fährt, fehlt in `Ships` von `list`, bleibt bei `set` aber auf der Route.
- Ein Schiff, das schon eine andere Route hat, wechselt. Es muss dem Besitzer der Route gehören und für sie geeignet sein.
- Beim Löschen bleiben die Schiffe erhalten und sind danach ohne Route.
- Ganz oder gar nicht: Ist eine Angabe falsch, ändert sich nichts.
- Nicht möglich: Charterrouten und Routen, die nicht normal einem Teilnehmer gehören.
- Ob ein Hafen Handelsrechte gewährt, prüft die Funktion nicht. Das Spiel meldet es wie sonst als Fehler der Route.
- Hat ein Spieler dieselbe Route gerade im Menü offen, arbeitet er dort an einer Kopie. Bestätigt er danach, überschreibt er die Änderung. Wird die Route gelöscht, schließt das Spiel die Bearbeitung von selbst.

## Aktive Mods

    for _, m in ipairs(ext.mods()) do print(m.ModID, m.Name, m.Version, m.Path) end

Liest das Protokoll des Modloaders. Es zeigt die Mods, die beim Spielstart geladen wurden, in Ladereihenfolge. `Version` kann fehlen.

## Daten im Spielstand: ext.save

    ext.save.set("Meine_ModID", { stufe = 3, inseln = { 8642, 8770 } })
    local daten = ext.save.get("Meine_ModID")      -- nil, wenn nichts gespeichert ist

- Als Name die eigene ModID nehmen, damit sich Mods nicht überschreiben.
- Erlaubt sind Text, Zahlen, `true`/`false` und Tabellen daraus. `nil` löscht den Eintrag.
- Der Wert gilt ab dem nächsten Tick und bleibt dauerhaft, sobald der Spieler speichert.
- `get` liefert immer eine Kopie. Änderungen daran zählen erst nach `set` oder `change`.
- Ein Aufruf fasst etwa 50.000 einfache Zeichen, alle Mods zusammen höchstens 1 Million. Umlaute und Sonderzeichen brauchen das Dreifache.
- Nicht jeden Tick schreiben. Jedes `set` geht im Mehrspieler an alle Rechner.

### Nur einzelne Felder ändern

`set` ersetzt alles unter diesem Namen. Schreiben zwei Rechner im selben Tick, geht eine der Änderungen verloren. `change` und `add` lassen alles andere stehen. Ab Version 16.

    ext.save.change("Meine_ModID", { stufe = 4 })              -- nur dieses Feld
    ext.save.change("Meine_ModID", { stufe = 5 }, { "alt" })   -- dazu das Feld alt löschen
    ext.save.add("Meine_ModID", "schiffe", 1)                  -- hochzählen, ein fehlendes Feld beginnt bei 0

- Felder sind die Einträge der gespeicherten Tabelle. Eine Tabelle in einem Feld wird ganz ersetzt.
- Ist unter dem Namen etwas anderes als eine Tabelle gespeichert, meldet `ext.on_error` den Fehler.
- **Daten je Objekt:** die OID als Feld nehmen, am besten unter einem eigenen Namen, zum Beispiel `ext.save.change("Meine_ModID_schiffe", { [oid] = { ziel = 5 } })`. Einträge zerstörter Objekte löscht das Skript selbst.

### Sofort schreiben: info.save

In einem Empfänger von [`ext.mp`](#mehrspieler-extmp) läuft der Code schon auf allen Rechnern. Dort gibt es `info.save` mit `set`, `change`, `add` und `get`. Es wirkt sofort und verschickt nichts:

    ext.mp.receiver("Meine_ModID_schiff", function(daten, info)
        info.save.add("Meine_ModID", "schiffe", 1)
        local n = info.save.get("Meine_ModID").schiffe         -- schon der neue Wert
    end)

- **Nie innerhalb von `if info.mine`** oder mit Werten, die je Rechner verschieden sind. Sonst steht auf jedem Rechner etwas anderes im Spielstand.
- `ext.save.set` geht im Empfänger weiterhin, dann aber nur mit `info.mine`.

### Gespeicherte Werte in Infotips zeigen

XML kann die Daten nicht lesen. Einen Text mit eigener GUID anlegen, im Infotip mit `[AssetData(GUID) Text]` anzeigen und ihn nach dem Laden und nach jeder Änderung setzen:

    local function zeigen()
        local d = ext.save.get("Meine_ModID") or {}
        ext.text.setLabel(MEINE_TEXT_GUID, "Stufe " .. (d.stufe or 0))
    end
    ext.game.onStart("Meine_ModID", zeigen)

Die Daten liegen im Firmennamen von Teilnehmer 130. Den zeigt das normale Spiel nirgends an. Mods, die diesen Namen selbst benutzen, vertragen sich nicht damit.

## Mehrspieler: ext.mp

    ext.mp.localPeer()        -- Nummer dieses Rechners, auch zwischen Koop-Partnern verschieden
    ext.mp.isMultiplayer()
    ext.mp.peers()            -- { { Peer, Participant, Host, Name }, ... }, nur Menschen, keine KI-Spieler

Etwas auf allen Rechnern im selben Tick ausführen:

    ext.mp.receiver("Meine_ModID_bonus", function(daten, info)
        local zufall = info.random(1, 6)          -- auf allen Rechnern gleich
        print(info.participant, info.mine, daten.guid, zufall)
    end)
    ext.mp.send("Meine_ModID_bonus", { guid = 1010017 })

- `receiver` muss auf allen Rechnern angemeldet sein, am besten beim Start des Skripts. Je Name gibt es einen Empfänger.
- `send` ruft nur ein Rechner auf. Die Daten kommen im nächsten Tick überall an, auch beim Absender.
- `info` enthält `peer`, `participant`, `mine` (kam von diesem Rechner), `random` und [`save`](#sofort-schreiben-infosave).
- `math.random` ist auf jedem Rechner anders. Für gemeinsame Entscheidungen `info.random` nehmen.
- Im Empfänger keine Funktionen mit `Net` am Ende aufrufen, sonst passiert es einmal je Rechner. Dafür vorher `info.mine` prüfen.
- Es werden nur Daten verschickt, nie fremder Code.
- Im Einzelspieler funktioniert alles genauso.

### Vanilla-Befehle auf allen Rechnern: ext.mp.call

Viele Vanilla-Befehle ändern das Spiel nur auf dem Rechner, der sie ausführt, und lösen so einen Desync aus. `call` führt sie mit dem nächsten Tick auf allen aus:

    ext.mp.call("Object.addUpgrade", { 191146 }, { OID = oid })
    ext.mp.call("ts.Participants.SetChangeParticipantReputationTo", { 0, 17, 5 })

- **Nur ein Rechner ruft es auf.** Läuft das Skript ohnehin auf allen, zum Beispiel über `ActionExecuteScript`, den Vanilla-Befehl direkt verwenden.
- `true` heißt geprüft und verschickt, nicht schon ausgeführt. Sonst kommen `nil` und der Grund.
- Gibt es das Objekt bei der Ausführung nicht mehr, passiert nichts. Andere Fehler landen in `ext.on_error`.
- Der Befehl läuft für den Teilnehmer des Rechners, der `call` aufruft.
- Ist ein Objekt noch nicht fertig aufgebaut, verschicken sich `addUpgrade` und `removeUpgrade` selbst. `call` lässt sie dann nur auf dem aufrufenden Rechner laufen, damit der Buff nicht mehrfach ankommt.

| Befehl | Argumente | Angabe |
| --- | --- | --- |
| `Object.addUpgrade`, `Object.removeUpgrade` | GUID des Buffs | `OID` |
| `Object.moveTo` | x, z (werden abgerundet), nur bewegliche Objekte | `OID` |
| `Object.kill` | keine | `OID` |
| `Object.SetMove` | x, y, z, versetzt das Objekt sofort | `OID` |
| `Object.ItemContainer.SetClearSlot` | Platz | `OID` |
| `Object.ItemContainer.SetCheatItemInSocket` | GUID des Items, Platz | `OID` |
| `Object.PalaceMinistry.SetMinistryType`, `Object.PalaceMinistry.SetDecreeTier` | Zahl | `OID` |
| `ts.Participants.SetChangeParticipantReputationTo` | zwei Teilnehmer, Änderung (-1000 bis 1000) | |
| `ts.SessionParticipants.GetParticipant.Trader.ForceBuild` | Teilnehmer | `AreaID` irgendeiner Insel der Session |

Die Liste ist absichtlich fest. Abgelehnt werden:

- **Befehle, die sich selbst verschicken**, etwa `debugStop`, `setDebugInvincible`, `addDamagePercent`, `addHealPercent` und `changeGUID`. Sie auf einem Rechner direkt aufrufen, sonst wirken sie einmal je Rechner.
- **`setStance` und `changeOwnerOfSelected`:** Sie hängen an der Auswahl, die auf jedem Rechner anders ist.
- **`SetUnlock` und `SetRelock`:** Dafür gibt es `SetUnlockNet` und `SetRelockNet`.
- **`unloadSession`:** Zeigt ein Rechner die Session gerade an, droht dort ein Absturz. Besser `ActionUnloadSession` in XML.
- **Die Befehle mit `ts` dahinter** (`SetMove`, `ItemContainer`, `PalaceMinistry`) für Objekte mit negativer OID, also schon auf der Karte platzierte.

### Kamerabefehle nur auf diesem Rechner: ext.mp.callLocal

Läuft ein Skript auf allen Rechnern, soll die Kamera aber nur bei einem etwas tun, kann schon das einen Desync auslösen: Das Spiel trägt den Wechsel in das Protokoll ein, das es zwischen den Rechnern vergleicht. `callLocal` hält ihn dort heraus, so wie das Spiel es bei seinen Meldungen macht.

    if ext.mp.localPeer() == 2 then ext.mp.callLocal("session.switchCameraControl", { 5 }) end

| Befehl | Argumente |
| --- | --- |
| `session.switchCameraControl` | Kameraart 0 bis 6 |
| `session.toggleResidentView`, `session.togglePostcardView` | keine |
| `game.restoreCameraView` | Speicherplatz 0 bis 9 |

- Es wirkt sofort und verschickt nichts. Zurück kommen `true` oder `nil` und der Grund.
- **Kamerafahrten** (`startSequence` und ähnliche) gehen im Mehrspieler nicht: Das Spiel startet dort keine. Im Einzelspieler den Vanilla-Befehl nehmen.
- **Direkt erlaubt**, weil sie laut Spielcode keinen vergleichbaren Eintrag hinterlassen: `showCharacterNotification`, `playAudioText`, `playCharacterAudioMessage` und `showDebugOnScreenText`. Für `ui.showNotification` gibt es [`ext.notify`](#meldungen-extnotify).
- **Vorsicht mit XML-Bedingungen**, die auf einen Kamerawechsel warten: Sie können trotzdem nur auf diesem Rechner weiterlaufen.

## Ereignisse

    table.insert(ext.event.OnObjectOwnerChanged, function(e) print(e.OID, e.OldOwner, e.NewOwner) end)

| Ereignis | Felder | Wann |
| --- | --- | --- |
| `OnObjectOwnerChanged` | `OID`, `OldOwner`, `NewOwner`, `GUID` | ein Objekt wechselt den Besitzer |
| `OnAreaOwnerChanged` | `AreaID`, `OldOwner`, `NewOwner` | eine Insel wechselt den Besitzer, 65535 heißt niemand |
| `OnGameLoaded` | `NewGame` | ein Spielstand ist fertig geladen oder ein neues Spiel gestartet |
| `OnItemActionCompleted` | `ItemGUID`, `Participant`, `OID`, `GUID`, `TargetOID`, `TargetGUID` | eine Item-Aktion wurde ausgeführt. `OID` und `GUID` sind das Objekt, das das Item benutzt. Das Ziel ist `nil`, wenn es keins gab |
| `OnTradeFinished` | `Participant`, `Partner`, `AreaID`, `OID`, `Money1`, `Money2`, `Goods` | ein Handel ist abgeschlossen, Vorzeichen siehe unten |
| `OnKeyPressed` | `Key` | eine Taste wird gedrückt, zum Beispiel `"K"`, `"F9"`, `"Escape"`, `"Digit1"` |
| `OnFrame` | keine | etwa 16-mal je Sekunde in echter Zeit |
| `OnQuestStateChanged` | `GUID`, `QuestID`, `Participant`, `OldState`, `State` | eine Quest wird angeboten, startet oder endet. Zustände: `"Triggered"`, `"Active"`, `"Reachable"`, `"Reached"`, `"Failed"`, `"AbortedAutomatically"`, `"AbortedManually"`. `OldState` ist 65535, wenn es vorher keinen gab |
| `OnDiplomacyChanged` | `Participant`, `Partner`, `Added`, `Removed` | eine Beziehung ändert sich, 65535 heißt nichts. 0 Krieg, 1 Frieden, 2 Handelsrechte, 3 Allianz, 5 Waffenstillstand, 8 Nichtangriffspakt |
| `OnReputationChanged` | `Participant`, `Partner`, `Value` | die Meinung von `Participant` über `Partner` ändert sich um `Value` |
| `OnObjectDamaged` | `OID`, `GUID`, `Owner`, `Attacker`, `Damage`, `HitPoints`, `MaxHitPoints` | ein Objekt bekommt Schaden. Bei Feuer ist `Attacker` der Besitzer selbst |
| `OnItemEquipped`, `OnItemUnequipped` | `OID`, `GUID`, `ItemGUID`, `Slot` | ein Item kommt in einen Sockel oder heraus. Der erste Sockel ist 0 |
| `OnObjectSold` | `OID`, `GUID`, `Participant` | ein Objekt soll verkauft werden, `Participant` ist der Käufer. Kommt auch, wenn das Spiel den Verkauf dann ablehnt. Sicher ist erst `OnObjectOwnerChanged` |
| `OnObjectTransferChanged` | `OID`, `GUID`, `TransferID`, `State` | ein Schiff reist zwischen zwei Sessions: 2 abgefahren, 4 angekommen, 5 abgeschlossen |
| `OnExpeditionChanged` | `GUID`, `Participant`, `State` | eine Expedition wechselt den Zustand: 0 Vorbereitung, 1 Anreise, 2 unterwegs, 3 Ereignis wartet, 4 Ereignis vorbei, 5 Rückreise, 6 beendet, 7 Zielsession |
| `OnIncidentStarted` | `IncidentID`, `Type`, `AreaID`, `OID`, `GUID` | ein Vorfall beginnt: 0 Feuer, 1 Aufstand, 2 Krankheit, 5 Explosion, 6 arktische Krankheit |
| `OnIncidentResolved` | `IncidentID`, `Type`, `AreaID` | ein Vorfall ist vorbei |
| `OnObjectPauseChanged` | `OID`, `GUID`, `Reason`, `Paused` | ein Gebäude hält an oder läuft weiter, je Grund einzeln. Die Bedeutung der Gründe ist nicht geklärt |
| `OnGUIDLocked` | `GUID`, `Selector` | etwas wird wieder gesperrt, Gegenstück zu `OnGUIDUnlocked`. Beim Start einer neuen Partie kommen tausende auf einmal, ein Teil geht dann verloren und `ext.on_error` meldet es |
| `OnShareTraded` | `AreaID`, `Owner`, `Share`, `OldHolder`, `NewHolder` | ein Inselanteil wechselt den Halter. Vor 0.17.1 kam es nur beim Verkauf, nicht beim Kauf. 15 steht für keinen Halter |
| `OnIslandWarStarted` | `AreaID`, `Owner`, `Attacker` | der Kampf um eine Insel beginnt, siehe unten |
| `OnIslandWarEnded` | `AreaID` | er ist vorbei, durch Zeitablauf oder weil die Insel gefallen ist |
| `OnNewspaperPublished` | `Participant` | eine Zeitung erscheint |
| `OnResearchFinished` | `GUID`, `Participant` | das Forschungsinstitut hat ein Item fertig. `GUID` ist das Item. Entdeckte Merkmale meldet es nicht |
| `OnIslandDiscovered` | `Participant`, `IslandID`, `SessionID` | ein Teilnehmer entdeckt eine Insel, auch KI-Spieler. `IslandID` ist keine `AreaID` |

`ext.hasEvent(name)` liefert `true`, oder `nil` und den Grund. Ein unbekannter Name in `ext.event` oder eine fehlende NativeModBase löst dagegen einen Lua-Fehler aus.

**Für die Einrichtung eines Mods [`ext.game.onStart`](#beginn-und-ende-eines-spiels-extgame) nehmen, nicht `OnGameLoaded`.** Nach einem Neustart von Anno startet das Skript erst mit dem Spielstand und verpasst dieses eine Ereignis.

Bei einem neuen Spiel meldet `OnAreaOwnerChanged` kurz davor auch alle Startinseln.

**`OnTradeFinished` beschreibt den Handel aus Sicht von `Participant`.** `Goods` ist `{ { GUID, Amount }, ... }`. Erhaltene Waren sind positiv, abgegebene negativ. `Money1` sind seine Einnahmen, `Money2` ist negativ, was er bezahlt hat:

| Fall | `Money1` | `Money2` | `Amount` |
| --- | --- | --- | --- |
| Spieler verkauft ein Item an Blake | 6000 | 0 | -1 |
| Spieler kauft eine Tonne Bretter bei Blake | 0 | -10 | 1 |
| Blake holt selbst 22 Tonnen bei einer KI | -352 | 0 | 22 |

Der letzte Fall zeigt: Bei Händlern steht auch eine Ausgabe in `Money1`. Für die gesamte Änderung beide Werte addieren.

**`OnItemActionCompleted` meldet das Benutzen, nicht die Wirkung.** Beim Mörser kommt es mit dem Schuss und ohne Ziel, weil er auf eine Fläche schießt. Ob er etwas trifft, zeigt `OnObjectDamaged`. Das gilt auch, wenn du direkt auf ein Kontor klickst. `TargetOID` und `TargetGUID` kommen nur, wenn der Zieltyp des Items (`ActionTarget`) ein Objekt verlangt. Geprüft mit einem Testitem mit Zieltyp 2001748, angewendet auf ein beschädigtes eigenes Schiff.

**Bei einer Reise zwischen Sessions bekommt das Schiff eine neue `OID`.** State 2 nennt noch die alte, State 4 und 5 nennen die neue. `TransferID` bleibt gleich und verbindet beide.

**`OnIslandWarStarted` kommt nicht mit der Kriegserklärung,** sondern wenn der Beschuss eines Kontors oder anderer Gebäude mit Moralwert die Moral der Insel um mehr als 5 % senkt. Schaden ohne Angreifer, etwa per `AddDamagePercent`, zählt nicht. `OnIslandWarEnded` kommt in zwei Fällen:

- **Zeitablauf:** etwa 5 Minuten lang kam kein Schaden dazu. Danach ist die Insel laut Spieldaten 30 Minuten gesperrt.
- **Insel gefallen:** sofort, wenn die Moral verbraucht ist, also noch bevor der Sieger zwischen „Insel erobern“ und „Anteile beanspruchen“ wählt. Erst nach „Insel erobern“ folgen zwei `OnAreaOwnerChanged`: alter Besitzer auf 65535, dann 65535 auf den Sieger.

Das Ereignis allein sagt also nicht, wer gewonnen hat. Eine Eroberung erkennst du an `OnAreaOwnerChanged`. Nach „Anteile beanspruchen“ kommt kein weiteres Ereignis, auch nicht `OnShareTraded`.

**`OnDiplomacyChanged` kommt für beide Richtungen,** also je Änderung zweimal mit vertauschten Teilnehmern. Bei einem Wechsel der Grundbeziehung kommt vorher ein Ereignis mit `Removed` 6, das man übergehen kann.

**Viele Ereignisse kommen oft.** `OnObjectDamaged` meldet jeden einzelnen Treffer aller Teilnehmer, neue Beziehungen zwischen allen Teilnehmern erzeugen sehr viele `OnDiplomacyChanged`. Im Callback zuerst nach `Owner` oder `Participant` filtern.

**Eine abgebrochene Expedition meldet kein Ende.** Nach „Heimkehren“ kamen 5 und 7, aber nach dem Bestätigen kein weiteres Ereignis.

**`OnKeyPressed` meldet nur Tasten, die das Spiel nicht vorher verbraucht hat,** und nur auf dem Rechner mit der Tastatur. Eine belegte Taste kann zusätzlich ihre normale Wirkung haben. Soll der Spieler die Taste selbst umlegen können, ist eine [Tastenbelegung](#ohne-neue-funktion-lösbar) besser.

**`OnFrame` läuft auch in der Pause, in Menüs und bei langsamem Tempo gleichmäßig weiter.** Normale Coroutinen stehen dann oder werden sehr langsam. Lesen geht darin wie sonst auch. Zu beachten:

- Kurz halten, der Code läuft im Hauptdurchlauf des Spiels.
- Im Mehrspieler läuft es auf jedem Rechner unterschiedlich oft. Von hier aus nichts am Spiel ändern, sondern `ext.mp.send` nehmen.
- `coroutine.yield()` geht darin nicht.
- Löst eine Funktion einen Fehler aus, den Lua nicht abfangen kann, wird sie entfernt und `ext.on_error` gemeldet. Ohne das würden nach kurzer Zeit alle Lua-Skripte stehen bleiben.

## Ohne neue Funktion lösbar

| Aufgabe | Weg |
| --- | --- |
| Schiff anhalten | `session.getObjectByID(oid):debugStop()` stoppt sofort und verwirft den Fahrbefehl |
| Besitzer per XML wechseln | Trigger mit `ActionChangeParticipant`. Braucht keine Handelsrechte. Der Filter `ObjectParticipantID` wirkte im Test nicht: Es wechselten alle Objekte mit der GUID, egal wem sie gehörten |
| Taste mit Lua belegen | In GUID 2001271 unter `/Values/GUIConfig/KeyBindings` einen Eintrag mit Lua in `<Command>` ergänzen, Vorbild ist der Mod „Cheat Keybinds (Serp)“. Jeden Command-Text nur einmal verwenden |
| Skript schon beim Laden starten | Trigger mit `ConditionAlwaysTrue` und `ActionExecuteScript`. Er läuft einmal je Spielstand, bevor die Sessions fertig sind. Die Objektliste ist dann noch nicht verfügbar |

`debugStop` verschickt sich selbst an alle Rechner. Im Mehrspieler reicht es, wenn ein Rechner es aufruft.

## Teststand

Stand 30.12.2026, Ubisoft-Version. Bis Version 13 geprüft im Einzelspieler und Mehrspieler mit zwei Rechnern (einmal Koop im selben Team, einmal getrennte Teams). Version 14 bis 17 im Einzelspieler und mit zwei Rechnern in getrennten Teams, nicht im Koop:

| Bereich | Im Spiel geprüft | Offen |
| --- | --- | --- |
| `ext.text` | Werte, Listen, fremde Objekte, Texte bis 30.000 Zeichen | |
| `ext.objects` | Properties, Buffs aus Gildenhaus, Rathaus und Schiffs-Items, von einem aktivierten Item, von Geschossen und per `addUpgrade`, von einem Item-Set und von Festen, alle auch nach Speichern und Laden (Statuseffekte ausgenommen). Filter `Property` mit 367: 565 Objekte, wie einzeln abgefragt | Buffs durch Forschung, Statuseffekte nach dem Laden |
| `ext.assets` | alle 194 ItemEffectTargetPools und alle 1.269 QuestPools, Textpools und Questlines stimmen mit den Spieldaten überein, dazu einzelne RewardPools und Templates | die übrigen Pool-Arten nur einzeln oder offline |
| `ext.quests` | 3 laufende Quests | andere Zustände als aktiv |
| `ext.areas` | 22 Gebiete, Besitzer und Kontor wie im Spiel | Inseln mit Label |
| `ext.mods` | mit einem Mod | große Modlisten |
| `ext.save` | 20.000 Zeichen nach Speichern, Neustart und Laden unverändert. Im Koop nach dem Laden auf beiden Rechnern gleich. `change`, `add` und `info.save` auch nach Neustart und Laden. Im Mehrspieler haben beide Rechner kurz nacheinander verschiedene Felder geändert und je sechsmal dasselbe Feld erhöht: nichts ging verloren, beide gleich, auch nach gemeinsamem Laden. Ebenso, wenn beide nachweislich im selben Tick schreiben | |
| `ext.mp` | eigene Nummer, Mitspieler mit Name und Host, gleichzeitiges Senden von beiden Seiten, bis 9.600 Zeichen, gleicher Zufall, auch nach dem Laden | mehr als zwei Rechner, Verbindungsabbruch |
| `ext.text.setLabel` | Gebäudename im Baumenü geändert | |
| `ext.popup` | 1 bis 3 Knöpfe, Sonderzeichen, fett, Ausdrücke, Warteschlange, Pause, Schließen durch Sessionwechsel. Im Koop hat jeder Rechner sein eigenes Fenster | Laden bei offenem Fenster |
| `ext.inContext` | Objekte, Freischaltungen, Buffs und Fahrbefehle, auch wenn ein Rechner die Session gerade nicht anzeigt | |
| `ext.objects.setOwner` | hin und zurück, auch in einer nicht angezeigten Session, im Mehrspieler auch zwischen zwei Menschen | |
| Ereignisse | alle im Einzelspieler. Im Mehrspieler auf beiden Rechnern gleich oft: Besitzer, Quest, Diplomatie, Ruf, Schaden, Pause, Item eingesetzt und entfernt, Verkauf, Vorfall mit Ende, Sperre, entdeckte Insel, Inselanteil bei Kauf und Verkauf. `OnGameLoaded` nach einer Änderung nur noch einmal beim Laden | im Mehrspieler `OnObjectTransferChanged`, `OnExpeditionChanged`, `OnResearchFinished`, `OnNewspaperPublished`, `OnIslandWarStarted`, `OnIslandWarEnded` |
| `ext.notify` | ohne Ziel, mit Objekt, mit Stelle, Sperre bei Wiederholung. Im Koop sehen beide Partner eine Meldung an den `Participant`, eine an den `Peer` nur dieser Rechner | Sprung des Knopfes in eine andere Session |
| `ext.notify` mit `Text` und `Buttons` | im Einzelspieler: Text, Porträt, 1 bis 3 Knöpfe, `StaysOpen`, X, `CloseIf`, `close()`, Zeitablauf, Warteschlange, die neunte abgelehnt, Laden bei offener Meldung. Im Mehrspieler aus einem Empfänger auf beiden Rechnern gezeigt, der Knopf lief nur auf dem Rechner, auf dem er gedrückt wurde. Im Koop ebenso | `Infotip`, eigene Vorlage mit `GUID` |
| `ext.ts` | im Einzelspieler: Assets, Teilnehmer und 60 Objekte abwechselnd gelesen, immer wie direkt gelesen. Firmenname über ein gemerktes `Profile` zweimal geändert. 10.000 Zugriffe dauern so lange wie mit `ts` (0,016 s). Im Mehrspieler nur gemerkte Assets gelesen | Teilnehmer und Objekte im Mehrspieler |
| `ext.game` | im Einzelspieler: Anno starten und laden, aus dem laufenden Spiel einen anderen Stand laden, Titelbildschirm mit „Fortsetzen“ und mit anderem Stand. Jedes Mal genau ein Ende und ein Beginn, auch neben `shared_LuaMedium`. Offene Meldung und wartende Fenster waren danach weg. Kein Ende bei Weltkarte, Sessionwechsel, Handelsrouten, Optionen, Pausenmenü und Postkartenansicht. Im Mehrspieler: neues Spiel, gemeinsames Laden (auch im Koop), ein Rechner verlässt und der andere spielt weiter | neues Spiel im Einzelspieler, Expedition, Szenario |
| `ext.trigger` | im Einzelspieler: ein Trigger für mehrere Teilnehmer nennt jeden einzeln, Trigger mit Unterbedingungen, Quest. Im Mehrspieler nannte der Trigger auf beiden Rechnern dieselben Teilnehmer in derselben Reihenfolge, auch im Koop | |
| `ext.mouse` | liefert Werte an einer Stelle der Karte | verschiedene Stellen, über der Oberfläche |
| `ext.tradeRoutes` | anlegen, ändern, löschen, Schiff übernehmen und tauschen, Ablehnungen, Speichern und Laden, im Mehrspieler von beiden Rechnern gleichzeitig, auch dieselbe Route. Holz, Öl und Post wurden geladen, gefahren und abgeliefert. Nur im Einzelspieler: Charterroute lesen, Änderung bei fahrendem Schiff und bei offenem Menü | Schiff zwischen zwei Sessions |
| `ext.mp.call` | `addUpgrade`, `removeUpgrade`, `moveTo`, `kill`, Items setzen und leeren, Ruf ändern, `SetMove`. Ein Buff direkt nach dem Bauen wirkt genau einmal. `ForceBuild` gab Anne Harlow genau ein Schiff, bei den Teilnehmern 16, 18 und 29 änderte es nichts. `SetMinistryType` und `SetDecreeTier` stehen danach im Spielstand (Ministerium 2, Stufe 3) | Wirkung der beiden Palast-Befehle auf Gebäude |
| `ext.mp.callLocal` | alle vier Befehle, nur auf einem Rechner ausgeführt | |
| `ext.objects.spawn` | Schiffe, Wohnhäuser, Betriebe, Felder, Rathaus, Minen, vier Drehungen, jede Beschränkung einzeln abgeschaltet, alle zusammen auch, fremde Gebäude auf eigener und KI-Insel, Speichern und Laden. Im Mehrspieler von beiden Rechnern gleichzeitig dieselben OIDs, auch in einer nicht angezeigten Session, ebenso fremde Gebäude auf KI-Inseln samt Übernahme der Insel | Straßenanschluss fremder Gebäude |

Im Mehrspieler wurde nach jedem Eingriff eine Prüfsumme über alle Objekte aller Sessions verglichen (Besitzer, Positionen, Geld). Sie war immer auf beiden Rechnern gleich, es gab keinen Desync. Die Partien dauerten nur wenige Minuten, ohne größere Städte.

Steam ist nur im Code geprüft.
