-- Live test, started by a Trigger. Writes result.txt and then runs every new cmd.lua in the mod folder.
if PROBE_RUNNING then return end   -- one trigger starts it early, another one after loading
PROBE_RUNNING = true
local dir = os.getenv("USERPROFILE") .. "\\Documents\\Anno 1800\\mods\\Serp_LuaExtTest\\"
local function show(v, d)
    if type(v) ~= "table" or getmetatable(v) then return tostring(v) end
    if (d or 0) > 3 then return "{...}" end
    local t = {}
    for k, x in pairs(v) do t[#t + 1] = tostring(k) .. "=" .. show(x, (d or 0) + 1) end
    return "{" .. table.concat(t, ", ") .. "}"
end
function LOG(...)
    local t = table.pack(...)
    for i = 1, t.n do t[i] = show(t[i]) end
    local f = io.open(dir .. "result.txt", "a")
    if f then f:write(table.concat(t, "\t"), "\n") f:close() end
end
local function run(path)
    local f = io.open(path, "rb")
    if not f then return nil, "missing" end
    local s = f:read("a")
    f:close()
    local chunk, why = load(s, "@" .. path:match("[^\\]+$"))
    if not chunk then return nil, why end
    return pcall(chunk)
end
LOG("BEGIN", os.date("%H:%M:%S"), _VERSION)
g_LuaExt_Serp_Dir = dir .. "bin\\"
LOG("load", run(dir .. "serp_luaext.lua"))
local ext = g_LuaExt_Serp
if ext then
    ext.on_error = function(...) LOG("on_error", ...) end
    LOG("available", ext.available())
    for _, n in ipairs{ "OnGameLoaded", "OnObjectOwnerChanged", "OnAreaOwnerChanged" } do
        if ext.hasEvent(n) then table.insert(ext.event[n], function(e) LOG("EVENT", os.date("%H:%M:%S"), n, e) end) end
    end
    SEEN = {}   -- the frequent ones are only counted after the first few
    for _, n in ipairs{ "OnItemActionCompleted", "OnTradeFinished", "OnQuestStateChanged", "OnDiplomacyChanged", "OnReputationChanged",
        "OnObjectDamaged", "OnItemEquipped", "OnItemUnequipped", "OnObjectSold", "OnObjectTransferChanged", "OnExpeditionChanged",
        "OnIncidentStarted", "OnIncidentResolved", "OnObjectPauseChanged", "OnGUIDLocked", "OnShareTraded", "OnIslandWarStarted",
        "OnIslandWarEnded", "OnNewspaperPublished", "OnResearchFinished", "OnIslandDiscovered" } do
        local ok, why = ext.hasEvent(n)
        if not ok then LOG("NO EVENT", n, why) else
            SEEN[n] = 0
            table.insert(ext.event[n], function(e) SEEN[n] = SEEN[n] + 1 if SEEN[n] % 100 < 13 then LOG("EVENT", os.date("%H:%M:%S"), n, SEEN[n], e) end end)
        end
    end
    for _, n in ipairs{ "OnSessionLoaded", "OnDataUnload", "OnDataReload", "OnLeaveUIState", "OnSessionEnter" } do
        if event and event[n] then table.insert(event[n], function(...) LOG("GAME", os.date("%H:%M:%S"), n, ...) end) end
    end
    TRIGGER_RESULT = table.pack(ext.objects.count())   -- does reading work in a Trigger script?
    LOG("python", ext.python.run("import sys; result = sys.version"))
end
system.start(function()
    local last, tick = "", 0
    LOG("coroutine", os.date("%H:%M:%S"))
    while true do
        tick = tick + 1
        if tick % 10 == 0 then
            local f = io.open(dir .. "cmd.txt", "rb")
            local name = f and f:read("a") or ""
            if f then f:close() end
            if name ~= "" and name ~= last then   -- cmd.txt names the script, so none runs twice
                last = name
                LOG(">> " .. name, "tick " .. tick, os.date("%H:%M:%S"))
                LOG("<< " .. name, run(dir .. name))
            end
        end
        coroutine.yield()
    end
end, "Serp_LuaExtTest_NoStopGameLeft")
