-- Example for Serp_LuaExtension. Copy what you need and use your own names, ModID and GUIDs.
-- The trigger in assets.xml starts this script on ALL computers of a multiplayer game, whenever a session is entered.
-- Lua variables survive loading another save, so everything below is set up only once per start of the program.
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
-- Beginning and end of a game. "islands" belongs to one game: without this part it would still
-- hold the islands of the old game after the player has loaded another save.
----------------------------------------------------------------------
local islands = {}                -- AreaID -> name of the owner, for the window of Alt+1

local function read_islands()
    local list = {}
    for _, area in ipairs(ext.areas.list() or {}) do
        if area.Owner then list[area.AreaID] = company(area.Owner) end
    end
    islands = list
end

-- Runs once for every game, also for the one that is running already. It is a thread, so it may wait.
ext.game.onStart(MOD, function(e)            -- e.NewGame: true for a new game, false for a loaded one
    system.waitForGameTimeDelta(1000)        -- the clock starts after "Set sail"
    read_islands()
    ext.game.thread(function()               -- like system.start, but it ends with the game
        while true do
            system.waitForGameTimeDelta(60000)
            read_islands()
        end
    end)
end)

-- Runs when the player leaves the game or loads another one. Only tidy up Lua here.
ext.game.onEnd(MOD, function() islands = {} end)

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

    local owner = mouse.AreaID and islands[mouse.AreaID]   -- kept up to date above
    if owner then lines[#lines + 1] = ext.text.label(1500009972) .. " " .. owner end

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
    -- info.save writes at once on this computer. All computers run this line, so all store the same.
    info.save.add(MOD, "ships", 1)
    -- Without Participant the notification appears on the computer that runs this line, here on all of them.
    -- 1500009985 is the text the notification shows, 1500009975 is the template with %s for the name.
    ext.text.setLabel(NOTE_SHIP, ext.text.label(1500009975):format(company(info.participant)))
    ext.notify{ GUID = NOTE_SHIP, OID = data.oid }
end)

----------------------------------------------------------------------
-- Event: an island gets a new owner. Fires on all computers.
----------------------------------------------------------------------
table.insert(ext.event.OnAreaOwnerChanged, function(e)
    read_islands()
    -- Only the new owner sees it. Showing something on one computer is fine, changing the game there is not.
    if e.NewOwner == ts.Participants.GetGetCurrentParticipantID() then ext.notify{ GUID = NOTE_ISLAND } end
end)
