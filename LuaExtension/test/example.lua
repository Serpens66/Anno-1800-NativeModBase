-- Runs example/ with a stand-in for the extension. Every function it calls must exist in the real library.
local log = {}
local function rec(n, r) return function(...) log[#log + 1] = { n, ... } return table.unpack(r or { true }) end end
local src = io.open("lua/serp_luaext.lua", "rb"):read("a")
for call in io.open("example/data/scripts_serp/luaext_example.lua", "rb"):read("a"):gmatch("ext%.([%a_]+%.?[%a_]*)%s*[%({]") do
    local last = call:match("[%a_]+$")
    assert(call:match("^event") or src:find("function ext." .. call, 1, true) or src:find("function " .. call .. "(", 1, true)
        or src:find("[%.%s]" .. last .. "%s*=") or src:find("function [%a%.]*" .. last), "unknown: " .. call)
end
local labels, game = {}, {}
system = { waitForGameTimeDelta = function() coroutine.yield() end }
for g, t in io.open("example/data/config/gui/texts_german.xml", "rb"):read("a"):gmatch("<GUID>(%d+)</GUID>%s*<Text>(.-)</Text>") do labels[tonumber(g)] = t end
local avail, store, receiver, spawn_cb, mouse, sent = { nil, "no host" }, {}, nil, nil, nil, true
console = { startScript = function()
    g_LuaExt_Serp = {
        game = { onStart = function(_, f) game.start = f end, onEnd = function(_, f) game.stop = f end, thread = function(f) game.thread = f end },
        available = function() return table.unpack(avail, 1, 2) end, on_error = rec("error"), mouse = function() return mouse, "no session" end,
        text = { object = function(o) return "Obj(" .. o .. ")" end, value = function() return 1010343 end, get = function() return "A[x]% Co" end,
            label = function(g) return labels[g] end, setLabel = function(g, t) labels[g] = t return true end },
        areas = { list = function() return { { SessionID = 2, AreaID = 7, Owner = 1 }, { SessionID = 3, AreaID = 7, Owner = 5 }, { SessionID = 2 } } end },
        save = { get = function(k) return store[k] end, set = function(k, v) store[k] = v return true end },
        popup = { show = rec("popup") }, notify = rec("notify"), event = { OnAreaOwnerChanged = {} },
        objects = { spawn = function(t, f) log[#log + 1] = { "spawn", t } spawn_cb = f return sent, "why" end },
        mp = { receiver = function(_, f) assert(not receiver) receiver = f end, send = rec("send") } }
end }
ts = { Participants = { GetGetCurrentParticipantID = function() return 0 end } }
local function run() dofile("example/data/scripts_serp/luaext_example.lua") end
local function last(n) local e = log[#log] assert(e[1] == n, e[1]) return e[2], e[3] end
run() last("error") assert(g_LuaExtExample_Serp == nil)
avail = { true } run() local e = g_LuaExtExample_Serp run() assert(e == g_LuaExtExample_Serp and #g_LuaExt_Serp.event.OnAreaOwnerChanged == 1)
e.look() last("error")
mouse = { SessionID = 2, SessionGUID = 180023, x = 1, z = 2 } e.look()   -- open sea: AreaID and OID are nil
local p = last("popup") assert(p.Header == "Unter dem Mauszeiger" and p.Text == "Mit diesem Mod erzeugte Schiffe: 0", p.Text)
mouse.OID, mouse.AreaID = 5, 7 e.look() assert(not last("popup").Text:find("Insel von", 1, true))   -- no game yet
local c = coroutine.wrap(game.start) c{ NewGame = false } assert(not game.thread) c() assert(game.thread)
c = coroutine.wrap(game.thread) c() c()
e.look() p = last("popup") assert(p.Text:find("Insel von Ax% Co", 1, true) and p.Text:find("AssetData(1010343)", 1, true) and not p.Text:find("180025"))
e.ship() assert(last("spawn").Owner == 0) spawn_cb(99) local _, d = last("send") assert(d.oid == 99)
local direct = { add = function(k, f, n) store[k] = store[k] or {} store[k][f] = (store[k][f] or 0) + n return true end }
receiver(d, { mine = true, participant = 0, save = direct }) assert(last("notify").OID == 99 and store.Serp_LuaExtensionExample.ships == 1 and labels[1500009985] == "Ax% Co hat ein neues Schiff.")
receiver(d, { mine = false, participant = 1, save = direct }) assert(store.Serp_LuaExtensionExample.ships == 2)
spawn_cb(nil, "bad [x]") assert(last("popup").Text == "bad x") sent = nil e.ship() assert(last("popup").Text == "why")
local n = #log g_LuaExt_Serp.event.OnAreaOwnerChanged[1]{ NewOwner = 1 } assert(#log == n) g_LuaExt_Serp.event.OnAreaOwnerChanged[1]{ NewOwner = 0 } assert(last("notify").GUID == 1500009986)
game.stop() e.look() assert(not last("popup").Text:find("Insel von", 1, true))
print("example ok")
