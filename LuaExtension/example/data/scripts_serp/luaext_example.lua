-- Example for Serp_LuaExtension. Copy what you need and use your own names, ModID and GUIDs.
-- The trigger in assets.xml starts this script on ALL computers of a multiplayer game, whenever a session is entered.
-- Lua variables survive loading another save, so everything below is set up only once per game start.
if g_LuaExtExample_Serp then return end

if g_LuaExt_Serp == nil then console.startScript("data/scripts_serp/luaext.lua") end
local ext = g_LuaExt_Serp
local ok, why = ext.available()   -- nil and the reason, for example if NativeModBase is missing
if not ok then
    ext.on_error("LuaExtExample", why)
    return
end

g_LuaExtExample_Serp = {}         -- the keys in assets.xml call the functions in here
local MOD = "Serp_LuaExtensionExample"
local SHIP = 100438               -- Schooner
local NOTE_SHIP, NOTE_ISLAND = 1500009985, 1500009986   -- notifications, assets.xml

-- Names typed by players may contain square brackets. The game would run them as an expression.
local function company(participant)
    local name = ext.text.get("Participants Participant(" .. participant .. ") Profile CompanyName")
    return ((name or "?"):gsub("[%[%]]", ""))
end

----------------------------------------------------------------------
-- Alt+1: read something and show it in a window. Changes nothing in the game.
----------------------------------------------------------------------
function g_LuaExtExample_Serp.look()
    local mouse, reason = ext.mouse()
    if not mouse then return ext.on_error("LuaExtExample", reason) end
    local lines = {}

    if mouse.OID then
        local object = ext.text.object(mouse.OID)
        local guid = ext.text.value(object .. " GUID")
        if guid then lines[#lines + 1] = "<b>[AssetData(" .. guid .. ") Text]</b> (GUID " .. guid .. ")" end
    end

    for _, area in ipairs(ext.areas.list() or {}) do
        if area.SessionID == mouse.SessionID and area.AreaID == mouse.AreaID and area.Owner then
            lines[#lines + 1] = ext.text.label(1500009972) .. " " .. company(area.Owner)
        end
    end

    local saved = ext.save.get(MOD) or {}
    lines[#lines + 1] = ext.text.label(1500009973) .. " " .. (saved.ships or 0)
    ext.popup.show{ Header = ext.text.label(1500009971), Text = table.concat(lines, "\n") }
end

----------------------------------------------------------------------
-- Alt+2: change the game. Only this computer calls it, the ship appears on all of them.
----------------------------------------------------------------------
function g_LuaExtExample_Serp.ship()
    local mouse, reason = ext.mouse()
    if not mouse then return ext.on_error("LuaExtExample", reason) end
    local me = ts.Participants.GetGetCurrentParticipantID()

    local function done(oid, problem)   -- runs later and only on this computer
        if not oid then return ext.popup.show{ Header = ext.text.label(1500009974), Text = (tostring(problem):gsub("[%[%]]", "")) } end
        ext.mp.send(MOD .. "_ship", { oid = oid })
    end
    local sent, problem = ext.objects.spawn({ GUID = SHIP, SessionGUID = mouse.SessionGUID, x = mouse.x, z = mouse.z, Owner = me, Radius = 20 }, done)
    if not sent then done(nil, problem) end
end

-- Runs on all computers in the same tick, also on the one that called ext.mp.send.
ext.mp.receiver(MOD .. "_ship", function(data, info)
    -- The savegame sends its data to everyone by itself, so only one computer may write it.
    if info.mine then
        local saved = ext.save.get(MOD) or {}
        saved.ships = (saved.ships or 0) + 1
        ext.save.set(MOD, saved)
    end
    -- Without Participant the notification appears on the computer that runs this line, here on all of them.
    -- 1500009985 is the text the notification shows, 1500009975 is the template with %s for the name.
    ext.text.setLabel(NOTE_SHIP, ext.text.label(1500009975):format(company(info.participant)))
    ext.notify{ GUID = NOTE_SHIP, OID = data.oid }
end)

----------------------------------------------------------------------
-- Event: an island gets a new owner. Fires on all computers.
----------------------------------------------------------------------
table.insert(ext.event.OnAreaOwnerChanged, function(e)
    -- Only the new owner sees it. Showing something on one computer is fine, changing the game there is not.
    if e.NewOwner == ts.Participants.GetGetCurrentParticipantID() then ext.notify{ GUID = NOTE_ISLAND } end
end)
