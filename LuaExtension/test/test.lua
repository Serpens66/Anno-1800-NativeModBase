-- Offline test, run by build.cmd in Documentation/out/luaext. Real Lua 5.3.5, real python35.dll of the game, imitated game objects.
local S = "..\\..\\..\\LuaExtension\\"
local host = setmetatable({}, { __index = function(_, n) return assert(package.loadlib("host.dll", "host_" .. n)) end })
utf8 = nil   -- missing in the game as well
local checks = 0
local function is(a, b, what)
    checks = checks + 1
    if a ~= b then error((what or "") .. " expected " .. tostring(b) .. " got " .. tostring(a), 2) end
end
g_LuaExt_Serp_Dir = ".\\"
local ext = dofile(S .. "lua\\serp_luaext.lua")
is(dofile(S .. "lua\\serp_luaext.lua"), ext, "reload")
local errors = {}
ext.on_error = function(where, why) errors[#errors + 1] = where .. ": " .. why end

-- no Python yet
local ok, why = ext.available()
is(ok, nil) is(why, "the game's Python is not running")
is(ext.python.call("x"), nil)
is(host.python(), 1, "python start")
local events
ok, events = ext.available()
is(ok, true, events) is(events, false)

-- values in both directions
local py = ext.python
is(py.run("def same(*a): return a[0] if len(a) == 1 else a\nresult = 7"), 7)
is(py.run("import __main__; __main__.same = same"), nil)
for _, v in ipairs{ 0, -1, math.maxinteger, math.mininteger, 1.5, -0.1, "", "äöü€", true, false, ("a\0b"):rep(9000), 1/0 } do
    local r, err = py.call("same", v)
    is(r, v, err) is(math.type(r), math.type(v))
end
for n = 0, 300 do local s = ("z"):rep(n) is(py.call("same", s), s) end
local r, err = py.call("same", nil, 2, nil)
is(err, nil) is(#r == 3 or r[2] == 2, true)
is(py.run("result = 2**63 + 5"), math.mininteger + 5)
is(py.run("result = 2**70"), "1180591620717411303424")
r = py.call("same", { a = { 1, 2, { b = "c" } }, n = 5, [3] = false })
is(r.a[3].b, "c") is(r.n, 5) is(r[3], false)
local loop = {} loop[1] = loop
is(select(2, py.call("same", loop)), "table is nested too deeply or contains itself")
is(select(2, py.call("same", print)), "cannot pass a function to Python")
is(select(2, py.run("x = []; x.append(x); result = x")), "ValueError: nested too deeply")

-- errors stay inside
is(select(2, py.call("nothing_here")):match("^%w+"), "ImportError")
is(select(2, py.run("1/0")), "ZeroDivisionError: division by zero")
is(select(2, py.run("def (")):match("^%w+"), "SyntaxError")
is(select(2, py.call("utils.doTestEnvironmentCheck")), "SystemExit: 3")

-- the missing functions
is(py.call("utils.getReplayScriptName"), "Größe ☃")
is(#py.call("utils.getErrorOutput"), 100001)
is(py.call("utils.getPauseTime"), 1234)
is(py.call("utils.getAbortReplay"), false)
py.call("utils.addToReplayLog", "line") is(py.get("utils.log")[1], "line")
is(select(2, py.call("utils.finishReplay", true)), nil)
is(select(2, py.call("utils.finishReplay", 1)), "TypeError: incompatible function arguments")
py.call("utils.fakePressedKeys", { 1, 2 }) is(py.get("utils.keys")[2], 2)
py.call("session.daytime2", 0.25) is(py.get("session.daytime"), 0.25)
is(py.set("session.daytime", 0.5), true) is(py.get("session.daytime"), 0.5)
is(py.set("game.soundEmitterPositionOffset", 1.5), true) is(py.get("game.soundEmitterPositionOffset"), 1.5)
is(py.call("same", py.ref("Anno6.LogLevel.Error")):get("real"), 1)

-- Python objects as handles, released again by the garbage collector
local h = py.get("vec")
is(tostring(h), "Python: Vec") is(h:get("x"), 1.0) is(h:call("add", 2), 3.0)
h:set("x", 5.0) is(h:get("x"), 5.0)
is(py.call("isinstance", h, py.ref("Vec")), true)
h = nil
for _ = 1, 50 do py.get("vec") end
collectgarbage() collectgarbage()
is(py.call("len", py.ref("sys.modules")) > 0, true)
is(py.run("import sys; result = len(sys.modules['serp_luaext']._objects)"), 0, "handles")

-- events through Python
is(ext.hasEvent("OnNothing"), nil)
is(select(2, ext.hasEvent("OnObjectBuilt")):match("needs NativeModBase") ~= nil, true)
local seen = {}
table.insert(ext.event.OnQuestStarted, function(v) seen[#seen + 1] = v end)
table.insert(ext.event.OnQuestStarted, function() error("bad callback") end)
table.insert(ext.event.OnDataReload, function(v) seen[#seen + 1] = v end)
is(py.call("gameevents.fire", "onQuestStarted", 12), 1)
py.call("gameevents.fire", "onDataReload", "data/ä.xml")
is(#seen, 0) ext.poll()
is(seen[1], 12) is(seen[2], "data/ä.xml")
is(#errors, 1) is(errors[1]:match("^OnQuestStarted: .*bad callback$") ~= nil, true)
-- the game replaces its list: delivery repairs itself
py.run("gameevents.lists.clear()")
for _ = 1, 200 do ext.poll() end
is(py.call("gameevents.fire", "onQuestStarted", 13), 1) ext.poll() is(seen[3], 13)
-- limit
table.remove(ext.event.OnQuestStarted)
py.run("for i in range(5000): gameevents.fire('onQuestStarted', i)")
for _ = 1, 9 do ext.poll() end
is(#seen, 3 + 4096) is(ext.lost, 904)
is(errors[3], "poll: events lost so far: 904") is(#errors, 3)   -- two came from the bad callback

-- object events through NativeModBase
is(host.module(2), 0, "unknown build")
is(host.module(1), 36, "Steam") is(host.module(0), 36, "Ubisoft")
is(host.fire(2, 0), 0, "not watched: the original runs")
local got = {}
for _, n in ipairs{ "OnObjectSelected", "OnObjectBuilt", "OnObjectDestroyed", "OnObjectGUIDChanged",
                    "OnQuestObjectCollected", "OnGUIDUnlocked", "OnChangeSelection" } do
    table.insert(ext.event[n], function(e) got[n] = e got.count = (got.count or 0) + 1 end)
    is(py.run("result = '" .. "on" .. n:sub(3) .. "' in gameevents.reads and gameevents.lists['on" .. n:sub(3) .. "'] == []"), true)
end
for id = 1, 7 do is(host.fire(id, 20), 1) end
ext.poll()
local OID = 0x1234567800000001
is(got.count, 7)
is(got.OnObjectSelected.OID, OID) is(got.OnObjectSelected.Flag, 1)
is(got.OnObjectBuilt.OID, OID) is(got.OnObjectBuilt.GUID, 1010372) is(got.OnObjectBuilt.Flag, 1)
local d = got.OnObjectDestroyed
is(d.OID, OID) is(d.GUID, 1010372) is(d.Reason, 1) is(d.Value1C, 9) is(d.Owner, 41) is(d.OtherOwner, 0xFFFF)
is(d.x, 1.5) is(d.y, -2.0) is(d.z, 300.25)
is(got.OnObjectGUIDChanged.OldGUID, 11) is(got.OnObjectGUIDChanged.NewGUID, 22) is(got.OnObjectGUIDChanged.OID, OID)
local c = got.OnQuestObjectCollected
is(c.OID, OID) is(c.GUID, 77) is(c.ListValue, 5) is(c.Value14, 99)
is(got.OnGUIDUnlocked.GUID, 1010343) is(got.OnGUIDUnlocked.Selector, 3)
is(#got.OnChangeSelection, 20) is(got.OnChangeSelection[20], 20)
for _, n in ipairs{ 0, 1, 9, 10, 4096 } do
    host.fire(7, n) ext.poll()
    is(#got.OnChangeSelection, n)
end
host.fire(7, 5000) ext.poll() is(ext.lost, 905, "too large a selection is dropped as a whole")
got.count = 0
host.threads(1) for _ = 1, 100 do ext.poll() end host.threads(0) for _ = 1, 9 do ext.poll() end
is(got.count, 2000, "events from other threads")
host.active(0) is(select(2, ext.available()), false)

-- delivery in a coroutine, as the game's system.start does it
local threads = {}
host.active(1) is(ext.game.isRunning(), false, "nothing loaded yet") is(select(2, ext.game.thread(print)), "no game is running") host.active(0)
system = { start = function(f) threads[#threads + 1] = coroutine.create(f) end }
event = { OnSessionEnter = {}, OnSessionLoaded = { "native" } }
is(select(2, ext.hasEvent("OnSessionLoaded")):match("use the game's own") ~= nil, true)
ext.start()
local function game_tick() for _, t in ipairs(threads) do if coroutine.status(t) ~= "dead" then assert(coroutine.resume(t)) end end end
game_tick() event.OnSessionEnter[1]() event.OnSessionEnter[1]() game_tick()
is(#threads, 3) is(coroutine.status(threads[1]), "dead") is(coroutine.status(threads[3]), "suspended")
is(#event.OnSessionEnter, 1)
py.call("gameevents.fire", "onQuestStarted", -7) game_tick() is(seen[#seen], -7)

do  -- beginning and end of a game
    host.active(1)
    local G, log = ext.game, {}
    local function add(s) return function(e) log[#log + 1] = s .. (type(e) == "table" and tostring(e.NewGame) or "") end end
    local function said() local s = table.concat(log, " ") log = {} return s end
    local function leave(...) for _, id in ipairs{ ... } do for _, f in ipairs(event.OnLeaveUIState) do f(id) end end end
    event.OnLeaveUIState = {} ext.start() ext.start() is(#event.OnLeaveUIState, 1)
    is(G.onStart("a", add("a")), true) is(G.onStart("b", function(e) add("b")(e) coroutine.yield() add("b2")() coroutine.yield() add("b3")() end), true)
    is(G.onEnd("a", add("end")), true) game_tick() is(said(), "")
    leave(63, 171, 170) is(said(), "", "no end without a beginning")
    host.change(10, 0, 0) is(G.isRunning(), true) is(said(), "afalse bfalse")
    game_tick() game_tick() game_tick() game_tick() is(said(), "b2 b3")
    G.onStart("a", add("A")) is(said(), "", "replaced, not again") G.onStart("c", add("c")) is(said(), "cfalse", "the game runs already")
    -- a thread ends with its game, other states of the interface do not end it
    is(G.thread(function(x, y, z) while true do log[#log + 1] = x .. tostring(y) .. z coroutine.yield() end end, 1, nil, 3), true)
    is(said(), "1nil3") game_tick() game_tick() is(#said() > 0, true)
    leave(8, 171, 170, 59, 63, 8, 170, 63, 171) is(G.isRunning(), true) leave(170) is(said(), "end") is(G.isRunning(), false)
    game_tick() game_tick() is(said(), "") leave(63, 170) is(said(), "", "only once") is(select(2, G.thread(print)), "no game is running")
    host.change(10, 1, 0) game_tick() is(said(), "Atrue btrue ctrue")
    -- title screen and "Continue": the same game comes back without loading
    game_tick() game_tick() game_tick() said() leave(60) game_tick() is(said(), "", "after Set sail, it runs already")
    leave(63, 171, 170) is(said(), "end") game_tick() is(G.isRunning(), false)
    local how G.onStart("a", function(e) how = tostring(e.NewGame) .. tostring(e.Resumed) add("A")(e) end)
    leave(82, 184, 173, 59, 60, 191) is(said(), "", "not inside the event") game_tick() is(said(), "Afalse bfalse cfalse") is(how, "falsetrue")
    game_tick() game_tick() game_tick() said()
    -- title screen and another save
    leave(63, 171, 170) said() host.change(10, 1, 0) leave(60) game_tick() is(said(), "Atrue btrue ctrue") is(how, "truefalse") game_tick() game_tick() game_tick() is(said(), "b2 b3")
    -- the end went unnoticed
    host.change(10, 0, 0) game_tick() is(said(), "end Afalse bfalse cfalse") game_tick() game_tick() game_tick() said()
    -- errors stay inside
    local n = #errors
    G.onStart("bad", function() error("x") end) G.onEnd("bad", function() error("y") end) G.thread(function() coroutine.yield() error("z") end) game_tick() game_tick()
    is(#errors, n + 2) leave(63, 170) is(#errors, n + 3) is(said(), "end")
    is(pcall(G.onStart, "", print), false) is(pcall(G.onStart, "x"), false) is(pcall(G.onEnd, 1, print), false) is(pcall(G.thread), false)
    G.onStart("bad", function() end) G.onEnd("bad", function() end)
    -- events of the old game do not reach the new one
    table.insert(ext.event.OnAreaOwnerChanged, function(e) log[#log + 1] = "area" .. e.NewOwner end)
    host.change(10, 0, 0) game_tick() said() host.change(9, 1, 2) leave(63, 170) host.change(9, 1, 3) host.change(10, 0, 0) game_tick()
    is(said(), "end Afalse bfalse cfalse area3", "set up before the events")
    game_tick() game_tick() game_tick() said()
    for _, name in ipairs{ "a", "b", "c" } do G.onStart(name, function() end) end G.onEnd("a", function() end)
    host.active(0) is(G.onStart("d", print), nil) is(select(2, G.isRunning()):match("NativeModBase") ~= nil, true)
end

-- object lists
local objects = ext.objects
local function why_not(f) local r, why = objects.list(f) is(r, nil) return why end
is(why_not():match("^not possible") ~= nil, true, "no game")
host.world(0)
local list = assert(objects.list())
local function ids(l) local t = {} for i, o in ipairs(l) do t[i] = o.ObjectID end return table.concat(t, " ") end
is(ids(list), "7 34 90 4467 5")
local o = list[1]
is(o.OID, 2 << 32 | 7) is(o.GUID, 100439) is(o.Owner, 17) is(o.SessionGUID, 180023) is(o.SessionID, 2) is(o.AreaID, 2)
is(o.IslandID, 0) is(o.AreaIndex, 0) is(o.x, 7.0) is(o.y, 0.5) is(o.z, -1.25) is(o.Flags, 0x21) is(o.Kind, 0)
is(list[3].Kind, 6)
o = list[4]
is(o.AreaID, 9730) is(o.IslandID, 24) is(o.AreaIndex, 1) is(o.OID, math.mininteger | 9730 << 32 | 4467)
is(objects.oidText(o.OID), "9223413826886570355")   -- the example from lighttools.lua
is(objects.oidText(8589934626), "8589934626") is(objects.oidText(-1), "18446744073709551615")
is(objects.oidText(math.mininteger), "9223372036854775808") is(objects.oidText(0), "0")
is(list[5].AreaIndex, 2)
is(ids(objects.list{ AllStates = true }), "7 34 90 4467 5 6")
is(ids(objects.list{ GUID = 100438 }), "34 90") is(ids(objects.list{ GUID = { 1010371, 100439 } }), "7 4467 5")
is(ids(objects.list{ Owner = { 41, 0 } }), "34 4467") is(ids(objects.list{ GUID = 100438, Owner = 1 }), "90")
is(ids(objects.list{ AreaID = 9730 }), "4467") is(ids(objects.list{ GUID = 1 }), "")
is(ids(objects.list{ SessionGUID = 180025 }), "11") is(ids(objects.list{ SessionGUID = "all" }), "7 34 90 4467 5 11")
is(objects.count(), 5) is(objects.count{ SessionGUID = "all", GUID = 100438 }, 3) is(objects.count{ GUID = 1 }, 0)
is(why_not{ SessionGUID = 180045 }, "session is not loaded") is(why_not{ SessionGUID = 5 }, "session is not loaded")
local s = objects.sessions()
is(#s, 2) is(s[1].SessionID, 2) is(s[1].SessionGUID, 180023) is(s[1].Shown, true) is(s[2].SessionID, 3) is(s[2].Shown, false)
is(why_not{ guids = 1 }, "unknown filter guids") is(why_not{ GUID = {} }, "GUID is an empty list")
is(why_not{ GUID = "5" }:match("^GUID must be") ~= nil, true) is(why_not{ Owner = -1 }:match("^Owner must be") ~= nil, true)
is(why_not(5), "filter must be a table") is(ids(objects.list{ GUID = 100439.0 }), "7")
for fault, text in pairs{ "not possible", "not possible", "session is not", "the game is", "unexpected", "unexpected", "unexpected",
        false, "unexpected", "unexpected", false, "session is not" } do
    host.world(fault)
    local r, err = objects.list{ SessionGUID = "all" }
    if text then is(r, nil, "fault " .. fault) is(err:sub(1, #text), text, "fault " .. fault) else is(#r >= 5, true, "fault " .. fault) end
    if fault <= 3 then is(objects.sessions(), nil) end
end
host.world(11) is(why_not(), "session is not loaded")
host.world(0) is(objects.count(), 5, "usable again after errors")
host.many(200000)
local t = os.clock() is(objects.count{ GUID = 100439 }, 1) local walk = os.clock() - t
t = os.clock() list = objects.list{ GUID = 5 } is(#list, 200000) is(list[1].ObjectID, 1001) is(list[200000].ObjectID, 201000)
print(("200000 objects: %.1f ms to search, %.0f ms to list all"):format(walk * 1000, (os.clock() - t) * 1000))
is(py.call("utils.getPauseTime"), 1234, "Python calls still work")

-- text expressions
local text = ext.text
host.world(0)
local r, why = text.get("Short") is(r, nil) is(why, "text expressions are not available yet")
host.match(0, 0, 0)
is(text.get("[Any Short]"), "Äb") is(text.get("Any Short"), "Äb") is(text.get("Seven"), "1234567") is(text.get("Eight"), "Привет 😀")
is(text.get("Empty"), "") is(#text.get("Big"), 70000) is(text.get("[Echo ä]"), "[Echo ä]")
local kind
r, why, kind = text.get("Missing") is(r, nil) is(why, "object or property does not exist") is(kind, 2)
r, why, kind = text.get("nonsense") is(r, nil) is(why, "invalid expression") is(kind, 0)
r, why, kind = text.get("Branch") is(r, nil) is(kind, 3)
is(text.exists("Branch"), true) is(text.exists("Empty"), true) is(text.exists("Missing"), false)
r, why = text.exists("nonsense") is(r, nil) is(why, "invalid expression")
is(text.value("Yes"), true) is(text.value("Half"), -0.5) is(text.value("Seven"), 1234567) is(text.value("Huge"), "18446744073709551615")
is(math.type(text.value("Seven")), "integer") is(text.value("Short"), "Äb")
for _, bad in ipairs{ "", "[a", "a]", "a)", "[a(]", ("("):rep(20) .. (")"):rep(20), "a\0b", "\xff", ("x"):rep(4100) } do
    if bad ~= "" then is(text.get(bad), nil, bad) end
end
is(text.get(5), nil)
r, why = text.get("Throw") is(r, nil) is(why, "the game failed to evaluate the expression")
is(text.object(8589934626) .. " Echo", "MetaObjects SessionGameObject(8589934626) Echo")
is(text.get(text.object(-1) .. " Echo"), "[MetaObjects SessionGameObject(18446744073709551615) Echo]")
r = text.list("X Cargo", { "Guid", "Value" }) is(#r, 2) is(r[1].Guid, 1010196) is(r[2].Guid, 1010197) is(r[1].Value, nil)
r = text.list("[X Cargo]") is(#r, 2) is(r[1], false)
r, why = text.list("Missing") is(r, nil) is(why, "object or property does not exist")
for _ = 1, 5000 do text.get("Eight") end
is(host.living(), 0, "all answers released")
host.world(1) r, why = text.get("Short") is(why:match("^not possible") ~= nil, true) host.world(0)

-- multiplayer
local mp = ext.mp
local function numbers() local t = {} for i, p in ipairs(assert(mp.peers())) do t[i] = p.Peer .. ":" .. p.Participant .. (p.Host and "h" or "") end return table.concat(t, " ") end
host.match(0, 0, 0) is(mp.localPeer(), 0) is(mp.isMultiplayer(), false) is(numbers(), "0:0h")
ts = { Online = { GetUsername = function(n) return "name" .. n end } }
host.match(4, 1, 0) is(mp.localPeer(), 4) is(mp.isMultiplayer(), true) is(numbers(), "0:0h 1:1 4:0") is(mp.peers()[3].Name, "name4")
for _, own in ipairs{ -1, 16, 2, 3 } do host.match(own, 1, 0) r, why = mp.localPeer() is(r, nil) is(why, "no match is running") end
for fault, reason in pairs{ "no match", "unexpected", "unexpected", "unexpected", "no match" } do
    host.match(4, 1, fault) r, why = mp.localPeer() is(r, nil, "fault " .. fault) is(why:sub(1, #reason), reason) end
for fault = 6, 8 do host.match(4, 1, fault) is(mp.localPeer(), 4) is(mp.send("a", 1), nil) end

local got = {}
mp.receiver("test", function(data, info) got[#got + 1] = { data, info, info.random(1, 6), info.random(1, 1000000) } end)
local function deliver()          -- what the game does on every computer
    host.frames()
    local f = io.open("frames.bin", "rb") local s, p, n = f:read("a"), 1, 0 f:close()
    while p <= #s do
        local size, family, id, participant, context, area, code, next_ = ("<I4I4I4I2I4I2s4"):unpack(s, p)
        is(next_ - p, size) is(family, 0xFC1F15C6) is(id, 0xFEF36A5F) is(participant | context | area, 0)
        is(code:find("[\0-\31\\]"), nil)
        assert(load("return " .. code))()
        p, n = next_, n + 1
    end
    return n
end
host.match(4, 1, 0)
is(mp.send("test", { a = "x') error('", list = { 1, 2.5, "ä\0]]" }, no = false }), true) is(deliver(), 1)
local g = got[1]
is(g[1].a, "x') error('") is(g[1].list[2], 2.5) is(g[1].list[3], "ä\0]]") is(g[1].no, false)
is(g[2].peer, 4) is(g[2].participant, 0) is(g[2].mine, true) is(g[3] >= 1 and g[3] <= 6, true)
host.match(4, 1, 0) mp.send("test") mp.send("test", 7) host.match(4, 1, 0) mp.send("test") mp.send("test", 7) is(deliver(), 2)
is(got[2][1], nil) is(got[3][1], 7)
local large = {} for i = 1, 20000 do large[i] = string.char(97 + i % 26) end large = table.concat(large)
is(mp.send("test", large), true) is(deliver(), 6) is(got[4][1], large)
is(mp.send("test", ("x"):rep(70000)), nil) is(mp.send("test", print), nil) is(mp.send("", 1), nil) is(mp.send("test", py.ref("game")), nil)
is(mp.send("unknown", 1), true) is(deliver(), 1) is(#got, 4)
do  -- with these settings of the program, umlauts count as letters
    local usual = os.setlocale(nil, "ctype")
    assert(os.setlocale("German_Germany.1252", "ctype")) is(("\228"):find("%w"), 1)
    is(mp.send("test", "\228\195\164"), true) is(deliver(), 1) is(got[5][1], "\228\195\164") got[5] = nil
    os.setlocale(usual, "ctype")
end
-- the same message on another computer: same random numbers, not "mine"
host.match(4, 1, 0) mp.send("test", 1) host.frames()
local f = io.open("frames.bin", "rb") local code = ("<I4I4I4I2I4I2s4"):unpack(f:read("a")) f:close()
f = io.open("frames.bin", "rb") code = select(7, ("<I4I4I4I2I4I2s4"):unpack(f:read("a"))) f:close()
load(code:gsub("^.*g_LuaExt", "g_LuaExt"), "x")() host.match(1, 1, 0) load(code:gsub("^.*g_LuaExt", "g_LuaExt"), "x")()
is(#got, 6) is(got[5][3], got[6][3]) is(got[5][4], got[6][4]) is(got[5][2].mine, true) is(got[6][2].mine, false)
-- damaged or incomplete messages from others never raise
local errors_before, seen_error = ext.on_error, 0
ext.on_error = function() seen_error = seen_error + 1 end
for _, bad in ipairs{ "", "x", "1;1;1;1;", "99;1;1;1;n", "1;1;2;1;n", "1;1;2;3;n", "1;1;1;1;l%ff%ff%ff%ff", "1;1;1;99999;n" } do mp.receive(bad) end
is(#got, 6) is(seen_error > 4, true)
-- a handle from another computer would release a Python object of this one
do
    local came, n, part = 0, #errors, string.pack("<c1I4c1s4c1i8c1i8c1I4c1I8s4", "l", 4, "s", "test", "i", 0, "i", 1, "l", 1, "o", 1, "x")
    mp.receiver("test", function() came = came + 1 end)
    mp.receive("1;1;1;1;" .. part:gsub("[^%w_.-]", function(c) return ("%%%02x"):format(c:byte()) end)) is(came, 0)
    mp.receive("1;2;1;1;" .. (part:gsub("o.*$", "t"):gsub("[^%w_.-]", function(c) return ("%%%02x"):format(c:byte()) end))) is(came, 1)
end
mp.receiver("test", function() error("mine") end) mp.send("test") deliver()
ext.on_error = errors_before mp.receiver("test", nil)
local a, b = mp.newRandom(5), mp.newRandom(5)
local sums = {} for _ = 1, 6000 do local v = a(1, 6) is(v, b(1, 6)) sums[v] = (sums[v] or 0) + 1 end
for v = 1, 6 do is(sums[v] > 850 and sums[v] < 1150, true, "evenly spread") end
is(pcall(a, 2, 1), false)
local send = package.loadlib(".\\serp_luaext.dll", "ext_send")
package.loadlib(".\\serp_luaext.dll", "ext_write")(0) is(send(), -2)
package.loadlib(".\\serp_luaext.dll", "ext_write")(2, 0x2927) is(send(), -2, "data must not leave its quotes")

-- lookups
host.world(0) host.match(0, 0, 0) host.look(0)
local A = ext.assets
local function keys(t) local r = {} for k in pairs(assert(t)) do r[#r + 1] = k end table.sort(r) return table.concat(r, " ") end
is(A.template(10), "Test") is(A.template(20), "Test", "through its base asset")
r, why = A.template(15) is(r, nil) is(why, "no asset has this GUID") is(A.template("x"), nil) is(A.template(-1), nil)
is(keys(A.properties(10)), "3 314") is(keys(A.properties(20)), "3 103 203 367")
r = A.pool(10) is(#r, 2) is(r[1].GUID, 20) is(r[1].Weight, 100) is(r[2].GUID, 30) is(r[2].Weight, 7)
r = A.pool(40) is(#r, 3) is(r[1].GUID, 50) is(r[1].Weight, nil) r = A.pool(60) is(#r, 1) is(r[1].GUID, 50)
r, why = A.pool(20) is(r, nil) is(why, "asset is not a pool")
r = A.poolContent(10) is(table.concat(r, " "), "20 50", "77 does not exist") is(A.poolContent(20), nil) is(A.poolContent(15), nil) is(A.poolContent(), nil) is(A.poolContent("x"), nil) is(#A.poolContent(10.0), 2)
-- pools with several lists and with groups
local function pool(guid)
    local t = {}
    for _, e in ipairs(assert(A.pool(guid))) do t[#t + 1] = ("%d/%s/%s"):format(e.GUID, e.Weight, e.Group) end
    return table.concat(t, " ")
end
is(pool(600000), "600002/3/nil 600002/5/-77 600003/5/-77 600000/2/nil 60/4/nil", "entries 0 and group 999 are missing")
is(pool(600001), "20/6/nil 50/nil/88 600002/nil/88 600004/2/nil", "a text pool takes everything from its group")
is(pool(600003), "600005/nil/nil 50/nil/nil") is(pool(600004), "50/nil/nil 20/nil/nil") is(A.pool(600002), nil)
is(table.concat(A.poolContent(600000), " "), "600002 600005 50", "quest line and reward pool are opened, the pool itself is not repeated")
is(table.concat(A.poolContent(600001), " "), "20 50 600002")
for fault = 13, 16 do
    host.look(fault) r, why = A.pool(600000) is(r, nil, "fault " .. fault) is(why, "unexpected data in the game")
    is(#A.pool(600003), 2) is(#A.pool(10), 2)
end
host.look(0)
-- objects by property
local all = objects.count() is(all > 3, true)
is(objects.count{ Property = 367 }, all) is(objects.count{ Property = 0 }, 0) is(objects.count{ Property = { 1, 65535 } }, 0)
host.look(17)
local some = objects.list{ Property = { 701, 367 } } is(#some, objects.count{ Property = 367 } + objects.count{ Property = 701 })
is(objects.count{ Property = 367 } < all, true) is(objects.count{ Property = 701 }, 1) is(objects.count{ Property = 3 }, all)
for _, o in ipairs(objects.list()) do
    local p, found = objects.properties(o.OID), false
    for _, s in ipairs(some) do found = found or s.OID == o.OID end
    is(found, p[701] or p[367] or false)
end
is(objects.count{ Property = 701, GUID = objects.list{ Property = 701 }[1].GUID, Owner = 65000 }, 0)
is(objects.list{ Property = {} }, nil) is(objects.list{ Property = -1 }, nil) is(objects.list{ Property = 65536 }, nil) is(objects.list{ Property = "Ship" }, nil)
for fault = 18, 19 do host.look(fault) r, why = objects.list{ Property = 3 } is(r, nil) is(why, "unexpected data in the object lists") is(objects.count(), all) end
host.look(0)
is(table.concat(objects.buffs(2 << 32 | 34), " "), "800 900 900") is(#objects.buffs(2 << 32 | 7), 0)
is(keys(objects.properties(2 << 32 | 34)), "3 103 203 367")
r, why = objects.buffs(2 << 32 | 35) is(r, nil) is(why, "object does not exist") is(objects.buffs("a"), nil)
r = ext.quests.list() is(#r, 2) is(r[1].QuestID, 8) is(r[1].GUID, 0) is(r[1].State, 9)
is(r[2].QuestID, 9) is(r[2].GUID, 150000) is(r[2].State, "Active") is(r[2].Participant, 0) is(r[2].GiverGUID, 75) is(r[2].EndTime, 5000)
is(#ext.quests.list{ GUID = 150000 }, 1) is(#ext.quests.list{ Participant = 1 }, 1) is(#ext.quests.list{ State = "Failed" }, 0)
is(ext.quests.list{ guid = 1 }, nil)
r = ext.areas.list() is(#r, 3) is(r[1].Owner, nil) is(r[2].Owner, 0) is(r[3].Owner, 1) is(r[3].KontorOID, 77) is(r[2].KontorOID, nil)
is(r[2].IslandID, 24) is(r[2].SessionGUID, 180023) is(r[3].WasEverOwned, true)
is(ext.areas.island(23 << 6 | 2).MapFilePath, "data/sessions/islands/xä.a7m") is(ext.areas.island(23 << 6 | 2).Label, "crown")
is(ext.areas.island(r[2].AreaID).MapFilePath, "b.a7m") is(ext.areas.island(r[2].AreaID).Label, nil)
is(select(2, ext.areas.island(25 << 6 | 2)), "island does not exist") is(ext.areas.island(23 << 6 | 60), nil) is(ext.areas.island("x"), nil)
local asks = { function() return A.pool(10) end, function() return A.pool(10) end, function() return A.pool(10) end,
    function() return A.pool(10) end, function() return objects.buffs(2 << 32 | 34) end, function() return objects.buffs(2 << 32 | 34) end,
    ext.quests.list, ext.areas.list, ext.areas.list,
    function() return ext.areas.island(23 << 6 | 2) end, function() return ext.areas.island(30 << 6 | 2) end }
for fault, ask in ipairs(asks) do
    host.world(0) host.match(0, 0, 0) host.look(fault)
    r, why = ask() is(r, nil, "fault " .. fault) is(why, "unexpected data in the game", "fault " .. fault)
end
host.world(1) host.look(0) r, why = A.pool(10) is(why:match("^not possible") ~= nil, true)

-- events at the game's functions, and Lua during pause
host.world(0) host.match(0, 0, 0) host.active(1)
local seen2 = {}
for _, n in ipairs{ "OnObjectOwnerChanged", "OnAreaOwnerChanged", "OnGameLoaded" } do
    table.insert(ext.event[n], function(e) seen2[#seen2 + 1] = e end) end
host.change(8, 3, 3) host.change(8, 3, 0) host.change(9, 65535, 2) host.change(10, 1, 0) host.change(10, 0, 0) ext.poll()
is(#seen2, 5 - 1) is(seen2[1].OID, 0x1234567800000001) is(seen2[1].OldOwner, 3) is(seen2[1].NewOwner, 0) is(seen2[1].GUID, 1010372)
is(seen2[2].AreaID, 9730) is(seen2[2].OldOwner, 65535) is(seen2[2].NewOwner, 2) is(seen2[3].NewGame, true) is(seen2[4].NewGame, false)
is(host.change(14, 0, 0), 0, "nobody listens")
local frames = 0
table.insert(ext.event.OnFrame, function() frames = frames + 1 end)
is(host.change(14, 0, 0), 1) is(host.change(14, 0, 0), 1, "not more often than 20 times a second")
local wait = os.clock() + 0.1 while os.clock() < wait do end
is(host.change(14, 0, 0), 2)
host.world(1) wait = os.clock() + 0.1 while os.clock() < wait do end is(host.change(14, 0, 0), 2, "only while this thread has the scripting role")
host.world(0) host.match(0, 0, 0) ext.frame() is(frames, 1)
do  -- an error that skips pcall: the callback is dropped, the others go on
    local pcall_, calls, said = pcall, 0, nil
    local function bad() calls = calls + 1 end
    table.insert(ext.event.OnFrame, bad)
    local on_error = ext.on_error
    ext.on_error = function(_, why) said = why end
    pcall = function(f, ...) if f == bad then pcall_(f, ...) error("skips") end return pcall_(f, ...) end
    is(pcall_(ext.frame), false) is(calls, 1)
    pcall = pcall_
    ext.frame() ext.frame()
    is(calls, 1) is(frames, 4) is(said ~= nil, true)
    ext.on_error = on_error
end

-- the other events at the game's functions: (id, result, arguments...)
do
    host.active(1)
    local NAMES = { "OnQuestStateChanged", "OnDiplomacyChanged", "OnReputationChanged", "OnObjectDamaged", "OnItemEquipped",
        "OnItemUnequipped", "OnObjectSold", "OnObjectTransferChanged", "OnExpeditionChanged", "OnIncidentStarted", "OnIncidentResolved",
        "OnObjectPauseChanged", "OnGUIDLocked", "OnShareTraded", "OnIslandWarStarted", "OnIslandWarEnded", "OnNewspaperPublished",
        "OnResearchFinished", "OnIslandDiscovered" }
    local COUNT = { 2, 6, 3, 7, 4, 3, 1, 3, 1, 5, 1, 3, 3, 4, 3, 2, 2, 1, 4 }
    local at, poke, last, n = host.room, host.poke, nil, 0
    local function call(name, result, ...)   -- -> the event, or nil
        last = nil
        local id for i, v in ipairs(NAMES) do if v == name then id = i end end
        local a = { ... } for i = 1, 7 do a[i] = a[i] or 0 end
        is(host.hook(14 + id, result, table.unpack(a)), COUNT[id], name .. " arguments")
        ext.poll()
        return last
    end
    local P, O = 0, 0x200    -- the first argument, an object
    local function clear() for i = 0, 0xF80, 8 do poke(i, 8, 0) end poke(O + 0x28, 8, 4711) poke(O + 8, 4, 1010372) poke(O + 0xC, 2, 3) end
    for i, v in ipairs(NAMES) do is(call(v, 0), nil, "nobody listens") table.insert(ext.event[v], function(e) last, n = e, n + 1 end) end
    for i, v in ipairs(NAMES) do is(call(v, 0), nil, v .. " without an object") end
    local e
    clear() poke(0x1E8, 8, at(O)) poke(O, 4, 100) poke(0x238, 4, 7) poke(0x1F2, 2, 1) poke(0x1F0, 2, 1)
    e = call("OnQuestStateChanged", 0, at(P), 3) is(e.GUID, 100) is(e.QuestID, 7) is(e.Participant, 1) is(e.OldState, "Active") is(e.State, "Reached")
    is(call("OnQuestStateChanged", 0, at(P), 1), nil) poke(0x1F0, 2, 4) is(call("OnQuestStateChanged", 0, at(P), 1), nil, "over")
    clear() poke(0x48, 2, 1) poke(0x4A, 2, 17)
    e = call("OnDiplomacyChanged", 0, at(P), 3, 65535) is(e.Participant, 1) is(e.Partner, 17) is(e.Added, 3) is(e.Removed, nil)
    clear() poke(8, 8, at(0x300)) poke(0x300 + 0xA8, 2, 1)
    e = call("OnReputationChanged", 0, at(P), 17, -5 & 0xFFFFFFFF) is(e.Participant, 1) is(e.Partner, 17) is(e.Value, -5)
    clear() poke(8, 8, at(O)) poke(0x3E, 2, 90) poke(0x40, 2, 100)
    e = call("OnObjectDamaged", 0, at(P), (string.unpack("<I4", string.pack("<f", 12.5))), 0, 17)
    is(e.OID, 4711) is(e.GUID, 1010372) is(e.Owner, 3) is(e.Attacker, 17) is(e.Damage, 12.5) is(e.HitPoints, 90) is(e.MaxHitPoints, 100)
    clear() poke(0, 8, at(0x400)) poke(8, 8, at(0x400 + 2 * 0x38)) poke(0x41, 1, 1) poke(0x34, 8, 4711) poke(0x3C, 4, 88)
    poke(0x438 + 8, 4, 191146) poke(0x438 + 0x10, 8, 1)
    for _, v in ipairs{ "OnItemEquipped", "OnItemUnequipped" } do
        e = call(v, 1, at(P), 1) is(e.OID, 4711) is(e.GUID, 88) is(e.ItemGUID, 191146) is(e.Slot, 1)
        is(call(v, 1, at(P), 0), nil) is(call(v, 1, at(P), 2), nil) is(call(v, 1, at(P), -1 & 0xFFFFFFFF), nil)
    end
    is(call("OnItemEquipped", 0, at(P), 1), nil, "refused") poke(0x41, 1, 0) is(call("OnItemUnequipped", 0, at(P), 1), nil, "loading")
    clear() poke(0, 2, 1) poke(4, 8, 4711) poke(0xC, 4, 88) e = call("OnObjectSold", 0, at(P)) is(e.OID, 4711) is(e.GUID, 88) is(e.Participant, 1)
    clear() poke(0x100, 4, 9) poke(0x13C, 4, 2)
    e = call("OnObjectTransferChanged", 0, at(P), at(0x100), at(O)) is(e.OID, 4711) is(e.TransferID, 9) is(e.State, 2)
    e = call("OnObjectTransferChanged", 0, at(P), at(0x100), 0) is(e.OID, nil) is(e.GUID, nil) is(e.TransferID, 9)
    clear() poke(8, 4, 5) poke(0xC, 2, 1) poke(0x10, 2, 7) e = call("OnExpeditionChanged", 0, at(P)) is(e.GUID, 5) is(e.Participant, 1) is(e.State, 7)
    e = call("OnIncidentStarted", 12, at(P), 9730, at(O), 2) is(e.IncidentID, 12) is(e.Type, 2) is(e.AreaID, 9730) is(e.OID, 4711) is(e.GUID, 1010372)
    is(call("OnIncidentStarted", 0xFFFFFFFF, at(P), 9730, at(O), 2), nil)
    clear() poke(0x2C, 4, 12) poke(0x30, 2, 9730) poke(0x32, 2, 2) e = call("OnIncidentResolved", 0, at(P)) is(e.IncidentID, 12) is(e.Type, 2) is(e.AreaID, 9730)
    clear() poke(8, 8, at(O)) poke(0x10, 4, 4) e = call("OnObjectPauseChanged", 0, at(P), 1, 1) is(e.OID, 4711) is(e.Reason, 1) is(e.Paused, true)
    is(call("OnObjectPauseChanged", 0, at(P), 1, 0), nil) is(call("OnObjectPauseChanged", 0, at(P), 2, 0).Paused, false) is(call("OnObjectPauseChanged", 0, at(P), 19, 1), nil)
    -- unlock data: buckets at 0x500 (first, last), end at 0x600, entries at 0x620 and 0x640
    clear() poke(8, 8, at(0x600)) poke(0x18, 8, at(0x500)) poke(0x500, 8, at(0x600)) poke(0x508, 8, at(0x600))
    e = call("OnGUIDLocked", 0, at(P), 100, 1) is(e.GUID, 100, "no entry yet")
    poke(0x500, 8, at(0x640)) poke(0x508, 8, at(0x620)) poke(0x628, 8, at(0x640)) poke(0x630, 4, 99) poke(0x650, 4, 100) poke(0x654, 4, 1)
    e = call("OnGUIDLocked", 0, at(P), 100, 1) is(e.GUID, 100) is(e.Selector, 1) is(call("OnGUIDLocked", 0, at(P), 101, 1).GUID, 101)
    poke(0x654, 4, 0) is(call("OnGUIDLocked", 0, at(P), 100, 1), nil, "locked already")
    clear() poke(0x18, 8, at(0x300)) poke(0x4A, 2, 9730) poke(0x4E, 2, 1) poke(0x300 + 24, 2, 1) is(call("OnShareTraded", 0, at(P), 2, 17), nil, "not enough money")
    poke(0xF00, 8, at(0x300 + 24)) poke(0xF08, 2, 17) e = call("OnShareTraded", 0, at(P), 2, 17)
    poke(0xF00, 8, 0) poke(0x300 + 24, 2, 17) poke(0xF00, 8, at(0x300 + 24)) poke(0xF08, 2, 5) last = nil
    is(host.hook(36, 0, at(P), 2, 5, 0, 0, 0, 0), 4) ext.poll() is(last.OldHolder, 17, "bought") is(last.NewHolder, 5) is(last.AreaID, 9730)
    is(e.AreaID, 9730) is(e.Owner, 1) is(e.Share, 2) is(e.OldHolder, 1) is(e.NewHolder, 17)
    clear() poke(0x14A, 2, 9730) poke(0x14E, 2, 1) e = call("OnIslandWarStarted", 1, at(P), at(0x100), 17) is(e.AreaID, 9730) is(e.Owner, 1) is(e.Attacker, 17)
    is(call("OnIslandWarStarted", 0, at(P), at(0x100), 17), nil)
    is(call("OnIslandWarEnded", 0, at(P), 9730), nil) poke(0x20, 1, 1) is(call("OnIslandWarEnded", 0, at(P), 9730).AreaID, 9730)
    clear() poke(0x6E, 2, 1) is(call("OnNewspaperPublished", 0, at(P)).Participant, 1) poke(0x6E, 2, 65535) is(call("OnNewspaperPublished", 0, at(P)), nil)
    clear() poke(8, 4, 2) poke(0x28, 4, 55) e = call("OnResearchFinished", 0, at(P)) is(e.GUID, 55) is(e.Participant, 0) poke(8, 4, 1) is(call("OnResearchFinished", 0, at(P)), nil)
    clear() poke(0x180, 8, at(0x700)) poke(0x188, 8, at(0x704)) poke(0x700, 2, 1) poke(0x702, 2, 17)
    poke(5 * 24, 8, at(0x720)) poke(5 * 24 + 8, 8, at(0x722)) poke(0x720, 2, 31)
    is(call("OnIslandDiscovered", 0, at(P), 1, 31), nil, "no session") poke(0xF10, 8, at(0x740)) poke(0x740 + 0xC, 2, 2)
    is(call("OnIslandDiscovered", 0, at(P), 17, 31), nil, "known") is(call("OnIslandDiscovered", 0, at(P), 5, 31), nil, "no list")
    e = call("OnIslandDiscovered", 0, at(P), 1, 31) is(e.Participant, 1) is(e.IslandID, 31) is(e.SessionID, 2)
    local lost = ext.lost
    clear() poke(0x1E8, 8, 16) is(call("OnQuestStateChanged", 0, at(P), 3), nil, "bad address") is(ext.lost, lost + 1)
end

-- finished item actions and trades
host.world(0) host.match(0, 0, 0)
local done = {}
for _, n in ipairs{ "OnItemActionCompleted", "OnTradeFinished" } do table.insert(ext.event[n], function(e) done[#done + 1] = e end) end
host.done(11, 0, 1) host.done(11, 1, 1) host.done(11, 0, 0) ext.poll()
is(#done, 2) is(done[1].ItemGUID, 191146) is(done[1].Participant, 3) is(done[1].TargetOID, 77) is(done[1].TargetGUID, 88) is(done[1].OID, 66) is(done[1].GUID, 99)
is(done[2].TargetOID, nil) is(done[2].TargetGUID, nil)
done = {} host.done(12, 0, 2) host.done(12, 5, 1) ext.poll() is(#done, 0, "nothing traded, or with oneself")
for _, n in ipairs{ 1, 2, 3, 4, 5, 8, 9, 290 } do
    done = {} host.done(12, n, 2) host.done(12, 1, 7) ext.poll()
    is(#done, 2) is(#done[1].Goods, n - (n >= 2 and 1 or 0), "goods " .. n) is(done[1].Partner, 2) is(done[2].Partner, 7)
    is(done[1].OID, 55) is(done[1].AreaID, 9730) is(done[1].Money1, -500) is(done[1].Money2, 0)
    is(done[1].Goods[1].GUID, 1001) is(done[1].Goods[1].Amount, -1) is(done[1].Goods[#done[1].Goods].Amount, n == 2 and -1 or -n)
end

-- other sessions and participants
local function now() local p, s, a = host.context() return p .. " " .. s .. " " .. a end
local before = now()
is(select(2, ext.inContext({ AreaID = 9730, Participant = 7 }, now)), "7 5 9730") is(now(), before)
is(select(2, ext.inContext({ Participant = 0xA8 }, now)):match("^168 ") ~= nil, true)
is(select("#", ext.inContext({}, function(...) return ... end, nil, 2, nil)), 4)
is(select(2, ext.inContext({ OID = 9730 << 32 | 5 }, now)), "0 5 9730") is(now(), before)
is(select(2, ext.inContext({ AreaID = 9730 }, function() return select(2, ext.inContext({ Participant = 9 }, now)) .. "/" .. now() end)), "9 5 9730/0 5 9730")
is(now(), before)
r, why = ext.inContext({ AreaID = 9730, Participant = 7 }, function() error("oops", 0) end) is(r, nil) is(why, "oops") is(now(), before)
r, why = ext.inContext({ AreaID = 9730 }, coroutine.yield) is(r, nil) is(why, "the function must not yield") is(now(), before)
r, why = ext.inContext({ AreaID = 0x3F02 }, now) is(r, nil) is(why, "there is no such area") is(now(), before)
r, why = ext.inContext({ AreaID = 9 }, now) is(r, nil) is(why, "session is not loaded")
is(ext.inContext({ AreaID = 1, OID = 1 }, now), nil) is(ext.inContext({ Area = 1 }, now), nil) is(ext.inContext({ Participant = 0xA9 }, now), nil) is(ext.inContext({}, 5), nil)
local function deep(n) local ok, v = ext.inContext({ Participant = n }, function() return n < 20 and deep(n + 1) or n end) return ok and v or n end
is(deep(1), 9, "at most eight inside each other") is(now(), before)
host.world(1) is(select(2, ext.inContext({}, now)):match("^not possible") ~= nil, true)
host.world(0) host.match(0, 0, 0) host.look(0)
do
    local building, ship
    for _, o in ipairs(objects.list{ AllStates = true }) do if o.OID >> 38 & 0x3FF == 0 then ship = ship or o else building = building or o end end
    is(select(2, objects.setOwner(building.OID, 1)), "only for ships, not for objects on an island")
    is(select(2, objects.setOwner(5, 1)), "object does not exist") is(objects.setOwner(building.OID, 0xA9), nil)
    if ship then
        is(objects.setOwner(ship.OID, 23), true) deliver()
        for _, o in ipairs(objects.list{ AllStates = true }) do if o.OID == ship.OID then is(o.Owner, 23) end end
        is(select(4, host.context()), ship.Owner << 8 | 1, "old owner and session during the change") is(now(), before)
        -- a list that is locked at this moment is reported, not taken for a sunken ship
        local n = #errors
        is(objects.setOwner(ship.OID, 24), true) host.world(13) deliver()
        is(#errors, n + 1) is(errors[#errors]:match("owner: the game is changing its object lists") ~= nil, true)
        host.world(0) deliver() is(#errors, n + 1)
        is(select(2, objects.setOwner(ship.OID | 0xFFFFFF, 24)), "object does not exist")
        host.world(13) r, why = objects.properties(ship.OID) is(r, nil) is(why:match("^the game is changing") ~= nil, true) host.world(0)
        host.match(0, 0, 0) host.look(0)
        -- a computer that has not used the DLL before
        is(objects.setOwner(ship.OID, 25), true)
        local old = g_LuaExt_Serp g_LuaExt_Serp = nil
        local fresh = dofile(S .. "lua\\serp_luaext.lua") fresh.on_error = ext.on_error
        deliver() g_LuaExt_Serp = old
        is(#errors, n + 1)
        for _, o in ipairs(objects.list{ AllStates = true }) do if o.OID == ship.OID then is(o.Owner, 25, "first use of the DLL") end end
    else error("no ship in the test world") end
end
-- commands for all computers, and display commands for this one
do
    local seen, there = {}, nil
    local function note(name) return function(...) seen[#seen + 1] = name .. " " .. table.concat({ ... }, ",") .. " @" .. now() end end
    local function method(name) return function(self, ...) is(self, there) note(name)(...) end end
    there = { addUpgrade = method("add"), removeUpgrade = method("remove"), moveTo = method("moveTo"), kill = method("kill") }
    local session_before, ts_before, game_before = session, ts, game
    local asked
    session = { getObjectByID = function(oid) asked = oid return there end }
    ts = setmetatable({
        Objects = { GetObject = function(oid) asked = oid return { SetMove = note("SetMove"),
            ItemContainer = { SetClearSlot = note("clear"), SetCheatItemInSocket = note("socket") },
            PalaceMinistry = { SetMinistryType = note("type"), SetDecreeTier = note("tier") } } end },
        Participants = { SetChangeParticipantReputationTo = note("reputation") },
        SessionParticipants = { GetParticipant = function(p) return { Trader = { ForceBuild = function() note("force")(p) end } } end },
    }, { __index = ts })
    host.world(0) host.match(4, 1, 0) host.look(0)
    local oid, negative
    for _, o in ipairs(objects.list{ AllStates = true }) do
        if o.OID > 0 then if ext.inContext({ OID = o.OID }, now) then oid = oid or o.OID end elseif o.OID < 0 then negative = negative or o.OID end
    end
    assert(oid and negative, "test world")
    local at = select(2, ext.inContext({ OID = oid }, now))
    local function runs(expected, ...)
        seen = {}
        local ok, why = mp.call(...)
        is(ok, true, (...) .. ": " .. tostring(why)) is(#seen, 0, "not before the next tick")
        is(deliver(), 1) is(#seen, 1, (...)) is(seen[1], expected) is(now(), before)
    end
    local here = { OID = oid }
    runs("add 191146 @" .. at, "Object.addUpgrade", { 191146 }, here) is(asked, objects.oidText(oid))
    runs("remove 191146 @" .. at, "Object.removeUpgrade", { 191146 }, here)
    runs("kill  @" .. at, "Object.kill", nil, here)
    runs("SetMove 1.5,0,-3 @" .. at, "Object.SetMove", { 1.5, 0, -3 }, here) is(asked, oid)
    runs("reputation 17,0,-5 @" .. before, "ts.Participants.SetChangeParticipantReputationTo", { 17, 0, -5 })
    runs("force 17 @0 5 9730", "ts.SessionParticipants.GetParticipant.Trader.ForceBuild", { 17 }, { AreaID = 9730 })
    -- commands that need a property: look() in the test world decides
    for _, c in ipairs{ { "Object.moveTo", { 10.7, 20 }, 367, "moveTo 10,20" }, { "Object.ItemContainer.SetClearSlot", { 1 }, 740, "clear 1" },
        { "Object.ItemContainer.SetCheatItemInSocket", { 192168, 1 }, 740, "socket 192168,1" },
        { "Object.PalaceMinistry.SetMinistryType", { 2 }, 785, "type 2" }, { "Object.PalaceMinistry.SetDecreeTier", { 3 }, 785, "tier 3" } } do
        if objects.properties(oid)[c[3]] then runs(c[4] .. " @" .. at, c[1], c[2], here)
        else
            is(select(2, mp.call(c[1], c[2], here)), "this object does not have what the command changes", c[1])
            -- the function itself, as if another computer had sent it
            seen = {} mp.send("Serp_LuaExt_call", { name = c[1], list = c[2], where = here }) deliver() is(seen[1], c[4] .. " @" .. at)
        end
    end
    -- a buff for an object that is not finished sends itself, so only the caller's computer may do it
    local function elsewhere()        -- the one message sent arrives on computer 1
        host.frames()
        local f = io.open("frames.bin", "rb") local code = select(7, ("<I4I4I4I2I4I2s4"):unpack(f:read("a"))) f:close()
        host.match(1, 1, 0) assert(load("return " .. code))() host.match(4, 1, 0)
    end
    host.state(2)
    runs("add 191146 @" .. at, "Object.addUpgrade", { 191146 }, here)
    for _, c in ipairs{ { "Object.addUpgrade", { 191146 }, 0 }, { "Object.removeUpgrade", { 191146 }, 0 }, { "Object.kill", {}, 1 } } do
        seen = {} is(mp.call(c[1], c[2], here), true) elsewhere() is(#seen, c[3], c[1] .. " on another computer")
    end
    host.state(4)
    seen = {} is(mp.call("Object.addUpgrade", { 191146 }, here), true) elsewhere() is(#seen, 1)
    is(select(2, mp.call("ts.SessionParticipants.GetParticipant.Trader.ForceBuild", { 17 }, { AreaID = 0x3F02 })), "there is no such area")
    is(select(2, mp.call("ts.SessionParticipants.GetParticipant.Trader.ForceBuild", { 17 }, { AreaID = 9 })), "session is not loaded")
    -- refused before anything is sent
    seen = {}
    for _, c in ipairs{
        { "at most|needs 1 arguments", "Object.addUpgrade", {}, here }, { "needs 1 arguments", "Object.addUpgrade", { 1, 2 }, here },
        { "needs 1 arguments", "Object.addUpgrade", { [2] = 1 }, here }, { "argument 1 must be", "Object.addUpgrade", { "1" }, here },
        { "argument 1 must be", "Object.addUpgrade", { 0 }, here }, { "must be a list", "Object.addUpgrade", 5, here },
        { "OID must be", "Object.kill" }, { "OID must be", "Object.kill", {}, {} }, { "must be a table", "Object.kill", {}, 5 },
        { "takes no AreaID", "Object.kill", {}, { OID = oid, AreaID = 9730 } }, { "object does not exist", "Object.kill", {}, { OID = 5 } },
        { "takes no OID", "ts.Participants.SetChangeParticipantReputationTo", { 0, 17, 5 }, here },
        { "argument 3", "ts.Participants.SetChangeParticipantReputationTo", { 0, 17, 5000 } },
        { "AreaID must be", "ts.SessionParticipants.GetParticipant.Trader.ForceBuild", { 17 } },
        { "argument 1 must be a number", "Object.SetMove", { 0 / 0, 0, 0 }, here }, { "argument 1 must be a number", "Object.moveTo", { math.huge, 0 }, here },
        { "sends itself", "Object.changeGUID", { 1 }, here }, { "SetUnlockNet", "ts.Unlock.SetUnlock", { 1 } },
        { "not one of the checked", "Object.destruct", {}, here }, { "nil: not one of", nil }, { "not one of", {} },
        { "ActionUnloadSession", "session.unloadSession", { 1 } } } do
        local ok, why = mp.call(table.unpack(c, 2, 4))
        is(ok, nil, c[1]) is(why:find(c[1]:match("[^|]*$"), 1, true) ~= nil, true, c[1] .. " <> " .. why)
    end
    do
        is(select(2, mp.call("Object.SetMove", { 1, 2, 3 }, { OID = negative })), "not possible for this object, its OID is negative")
        runs("kill  @" .. select(2, ext.inContext({ OID = negative }, now)), "Object.kill", {}, { OID = negative })
        is(asked, objects.oidText(negative))
    end
    -- from another computer: checked again, gone objects are skipped, errors are told and the context is put back
    local n = #errors seen = {}
    for _, m in ipairs{ { name = "Object.destruct", list = {}, where = here }, { name = "Object.kill", list = {}, where = {} }, { name = "Object.kill", list = {}, where = 7 },
        { name = "Object.addUpgrade", list = { "x" }, where = here }, { name = {}, list = {} }, 5 } do mp.send("Serp_LuaExt_call", m) deliver() end
    is(#errors, n + 6) is(#seen, 0)
    mp.send("Serp_LuaExt_call", { name = "Object.kill", list = {}, where = { OID = 5 } }) deliver() is(#errors, n + 6, "gone meanwhile") is(#seen, 0)
    there = nil is(mp.call("Object.kill", {}, here), true) deliver() is(#errors, n + 7) is(errors[#errors]:find("Object.kill", 1, true) ~= nil, true) is(now(), before)
    is(mp.call("Object.kill", {}, here), true) host.world(13) deliver() is(#errors, n + 8) host.world(0)
    -- display commands: the mark is 0 meanwhile and comes back, also after an error
    local mark
    session = { switchCameraControl = function(v) mark = host.mark() .. " " .. v end, toggleResidentView = function() mark = host.mark() error("oops", 0) end,
        togglePostcardView = function() mark = host.mark() end }
    game = { restoreCameraView = function(v) mark = host.mark() .. " " .. v end }
    for _, value in ipairs{ 1, 0, 7 } do
        host.mark(value)
        is(mp.callLocal("session.switchCameraControl", { 5 }), true) is(mark, "0 5") is(host.mark(), value)
        is(select(2, mp.callLocal("session.toggleResidentView")), "oops") is(mark, 0) is(host.mark(), value)
        is(mp.callLocal("session.togglePostcardView", {}), true) is(mark, 0) is(host.mark(), value)
        is(mp.callLocal("game.restoreCameraView", { 9 }), true) is(mark, "0 9") is(host.mark(), value)
    end
    mark = nil
    is(mp.callLocal("session.switchCameraControl", { 7 }), nil) is(mp.callLocal("game.restoreCameraView", { 10 }), nil) is(mp.callLocal("session.togglePostcardView", { 1 }), nil)
    is(select(2, mp.callLocal("session.startSequence", { 1 })), "session.startSequence: the game starts no camera sequences in multiplayer")
    is(select(2, mp.callLocal("ui.showNotification", { 1 })), "ui.showNotification: use ext.notify") is(mp.callLocal("Object.kill"), nil) is(mp.callLocal(), nil)
    host.world(1) is(select(2, mp.callLocal("session.togglePostcardView")):match("^not possible") ~= nil, true) is(mark, nil) is(host.mark(), 7)
    host.world(0) host.mark(0)
    session, ts, game = session_before, ts_before, game_before
end
-- unreadable data at the simple events: counted as lost, no lock left behind
do
    for _, n in ipairs{ "OnObjectOwnerChanged", "OnAreaOwnerChanged", "OnGameLoaded", "OnItemActionCompleted", "OnTradeFinished", "OnKeyPressed", "OnShareTraded", "OnObjectBuilt" } do assert(ext.event[n]) end
    host.active(1) ext.poll()
    for _, id in ipairs{ 8, 9, 10, 11, 12, 13, 28 } do
        local lost = ext.lost
        host.hook(id, 0, 16, id == 13 and 16 or 1, 16) ext.poll() is(ext.lost, lost + 1, "event " .. id)
    end
    local lost, args = ext.lost, { 0, 16 }
    host.hook(2, 0, args[1], args[2]) ext.poll() is(ext.lost, lost + 1, "event of Python")
    host.change(8, 1, 2) ext.poll() is(ext.lost, lost + 1, "still works")
end

-- windows, labels, keys
host.world(0) host.look(0) host.windows(1, 0, 0)
is(ext.text.label(7), "\u{C4}b") is(select(2, ext.text.label(8)), "no text has this GUID") is(ext.text.label("x"), nil)
is(ext.text.setLabel(7, nil), true)
for _, s in ipairs{ "", "x", "\u{41F}\u{440}\u{1F600} <b>a</b> , = ( \" \\", "[A B(1)]", ("y"):rep(4000), "short" } do is(ext.text.setLabel(7, s), true) is(ext.text.label(7), s) end
for _, s in ipairs{ "[", "]a[", ("y"):rep(4001), "a\0b", "\xff", 5 } do r, why = ext.text.setLabel(7, s) is(r, nil) is(type(why), "string") end
is(ext.text.label(7), "short") is(ext.text.setLabel(7, nil), true) is(ext.text.label(7), "\u{C4}b") is(ext.text.setLabel(8, "a"), nil)
is(ext.text.setLabel(7.0, "z"), true) is(ext.text.label(7), "z") is(ext.text.setLabel(7, nil), true) is(ext.text.label(7.0), "\u{C4}b")
do
    local got = {}
    local function show(n, text) local b = {} for i = 1, n do b[i] = "B" .. i end
        return ext.popup.show{ Header = "H", Text = text, Buttons = b, OnClose = function(k) got[#got + 1] = text .. tostring(k) end } end
    is(show(2, "a"), true) is(show(3, "b"), true) is(select(3, host.shown()), 3)
    ext.poll() local w, b, rest = host.shown() is(w, 2, "next to another window") is(b, 2) is(rest, 3, "asset as before")
    is(ext.text.label(1500009980), "H") is(ext.text.label(1500009981), "a") is(ext.text.label(1500009983), "B2")
    ext.poll() is(#got, 0) is(host.shown(), 2) is(ext.text.label(1500009981), "a", "the second one waits")
    host.windows(1, 0, 0) ext.popup.pressed(2) is(got[1], "a2") ext.popup.pressed(1) is(#got, 1)
    ext.poll() is(select(2, host.shown()), 3) is(ext.text.label(1500009981), "b")
    host.windows(0, 0, 0) ext.poll() is(got[2], "bnil", "closed without a button") ext.poll() is(host.shown(), 0)
    host.windows(0, 0, 1) show(1, "c") ext.poll() ext.poll() is(host.shown(), 0, "refused") host.windows(0, 0, 0) ext.poll() is(host.shown(), 1)
    host.windows(0, 0, 0) ext.poll() is(got[3], "cnil")
    host.windows(1, 1, 0) show(1, "d") ext.poll() is(host.shown(), 1, "ours is still open") host.windows(0, 0, 0) ext.poll() is(host.shown(), 1)
    host.windows(0, 0, 0) ext.poll()
    local n = #errors host.look(12) show(1, "e") ext.poll() ext.poll() is(#errors, n + 1) is(errors[#errors]:match("not active or another mod") ~= nil, true) is(host.shown(), 0) host.look(0)
    is(ext.popup.show{ OnClose = function() error("x") end }, true) ext.poll() ext.popup.pressed(1) is(#errors, n + 2)
    host.windows(0, 0, 0) ext.poll()
    -- windows and notifications of a game that was left: nothing appears or runs in the next one
    n = #got show(1, "g") show(1, "h") ext.poll() for _, id in ipairs{ 63, 170 } do event.OnLeaveUIState[1](id) end
    host.windows(0, 0, 0) ext.popup.pressed(1) ext.poll() ext.poll() is(#got, n) is(host.shown(), 0)
    host.change(10, 0, 0) show(1, "i") ext.poll() is(host.shown(), 1, "shown before the game was noticed") ext.popup.pressed(1) is(got[n + 1], "i1") host.windows(0, 0, 0)
    is(ext.popup.show{ Buttons = {} }, nil) is(show(4, "f"), nil) is(show(1, "["), nil) is(ext.popup.show{ text = "a" }, nil) is(ext.popup.show(), nil) is(ext.popup.show{ Text = 5 }, nil)
    local keys = {} table.insert(ext.event.OnKeyPressed, function(e) keys[#keys + 1] = e.Key end)
    host.key(0, 9) host.key(1, 9) host.key(0, 32) host.key(0, 87) host.key(0, 0) host.key(0, 200) ext.poll()
    is(table.concat(keys, " "), "Escape A F12 None 200")
end
host.world(0) host.match(0, 0, 0)

-- saved data
local function company(s) local f = io.open("company.txt", "wb") f:write(s) f:close() end
ts.Participants = { GetParticipant = function(p) is(p, 130) return { Profile = { SetCompanyName = company } } end }
company("Die Post")
local save = ext.save
is(save.get("a"), nil) is(select(2, save.get("a")), nil)
is(save.set("a", { 1, "x\0ä%", deep = { t = true } }), true) is(save.get("a"), nil, "not before the next tick") deliver()
is(save.get("a")[2], "x\0ä%") is(save.get("a").deep.t, true)
save.set("b", 5) save.set("c", false) deliver() is(save.get("b"), 5) is(save.get("c"), false) is(save.get("a")[1], 1)
save.get("a")[1] = 99 is(save.get("a")[1], 1, "always a copy")
local f = io.open("company.txt", "rb") local first = f:read("a") f:close()
company("Die Post") is(save.get("a"), nil, "another savegame")
for _, n in ipairs{ "c", "b", "a" } do save.set(n, n == "a" and { deep = { t = true }, [2] = "x\0ä%", [1] = 1 } or n == "b" and 5 or false) end deliver()
f = io.open("company.txt", "rb") is(f:read("a"), first, "same bytes in any order") f:close()
save.set("a") save.set("b") save.set("c") deliver() is(save.get("a"), nil) is(save.get("b"), nil) is(save.set("", 1), nil) is(save.set("z", print), nil)
save.set("a", 1) deliver() is(save.get("a"), 1)
-- changing single fields: two computers in the same tick do not undo each other
do
    local n = #errors
    is(save.change("m", { a = 1, b = { 2 } }), true) is(save.get("m"), nil) is(save.change("m", { c = 3, [5] = "x", [2^53 | 0] = false }), true) deliver()
    is(save.get("m").a, 1) is(save.get("m").b[1], 2) is(save.get("m").c, 3) is(save.get("m")[5], "x") is(save.get("m")[2^53 | 0], false)
    save.change("m", { a = 9 }, { "b", 5, "never" }) deliver() is(save.get("m").a, 9) is(save.get("m").b, nil) is(save.get("m")[5], nil) is(save.get("m").c, 3)
    save.change("m", nil, { "c", 2^53 | 0 }) deliver() is(save.get("m").c, nil) is(save.get("m").a, 9)
    save.add("m", "a") save.add("m", "a", 2) save.add("m", "z", -1.5) save.add("m", 7, 7) deliver() is(save.get("m").a, 12) is(save.get("m").z, -1.5) is(save.get("m")[7], 7)
    is(save.get("a"), 1, "others untouched") is(#errors, n)
    save.add("a", "x") save.change("a", { x = 1 }) deliver() is(#errors, n + 2) is(errors[#errors]:match("not a table") ~= nil, true) is(save.get("a"), 1)
    save.set("m", { t = "text" }) save.add("m", "t") deliver() is(#errors, n + 3) is(save.get("m").t, "text")
    for _, bad in ipairs{ { "change", "", {} }, { "change", "m", 5 }, { "change", "m", {}, 5 }, { "change", "m", { [2.5] = print } }, { "add", "m" }, { "add", "m", "a", "1" }, { "add", "m", "a", 0/0 }, { "add", nil, "a" } } do
        r, why = save[bad[1]](bad[2], bad[3], bad[4]) is(r, nil) is(type(why), "string")
    end
    -- inside a receiver at once
    local kept, seen
    ext.mp.receiver("direct", function(data, info)
        kept = info.save
        is(info.save.set("d", { n = data }), true) is(info.save.get("d").n, data) is(info.save.add("d", "n", 1), true) is(info.save.change("d", { o = true }), true)
        seen = save.get("d") is(select(2, info.save.add("a", "x")):match("not a table") ~= nil, true) is(info.save.set("d2", print), nil)
    end)
    ext.mp.send("direct", 4) is(save.get("d"), nil) deliver() is(seen.n, 5) is(seen.o, true) is(save.get("d").n, 5) is(#errors, n + 3)
    is(kept.set("d", 1), nil) is(select(2, kept.set("d", 1)):match("only while") ~= nil, true) is(deliver(), 0) is(save.get("d").n, 5)
    ext.mp.receiver("direct", function(_, info) info.save.set("d") error("later", 0) end) ext.mp.send("direct") deliver() is(errors[#errors], "mp: later") is(save.get("d"), nil)
    ext.mp.receiver("direct", nil) save.set("m") deliver()
end
do
    local n, real = #errors, company
    company = function() end ts.Participants = { GetParticipant = function() return { Profile = { SetCompanyName = company } } end }
    save.set("a", 2) deliver() is(#errors, n + 1) is(errors[#errors]:match("not taken over") ~= nil, true) company = real
end
company("SerpExt1_garbage") r, why = save.get("a") is(r, nil) is(why, "the saved data is damaged") is(save.set("a", 1), nil)
os.remove("company.txt")

-- mod loader log
local function mods_with(text)
    local dir = "home" os.execute('mkdir "home\\Documents\\Anno 1800\\log" 2>nul')
    local f = io.open("home\\Documents\\Anno 1800\\log\\mod-loader.log", "w") f:write(text) f:close()
    local old = os.getenv os.getenv = function(n) return n == "USERPROFILE" and "home" or old(n) end
    local r, why = ext.mods() os.getenv = old return r, why
end
local head = "[2026-12-25 14:09:05.632] [info] "
r = mods_with(head .. "Load mods\n" .. head .. "Load old (1, old) from x\n" .. head .. "Loading complete\n" .. head .. "Load mods\n"
    .. head .. "Load [Test] A, B (C) (1.0, my_mod) from C:\\a (b)\\c\n" .. head .. "Load Plain (unversioned, plain) from D:\\p\n" .. head .. "Loading complete\n")
is(#r, 2) is(r[1].ModID, "my_mod") is(r[1].Name, "[Test] A, B (C)") is(r[1].Version, "1.0") is(r[1].Path, "C:\\a (b)\\c") is(r[2].Version, nil)
is(mods_with(head .. "Load mods\n"), nil) is(mods_with(""), nil)

-- ext.ts: the game keeps one path for all objects of ts, and reading a value lengthens it
do
    local old, path, calls = ts, {}, 0
    local assets = { [1] = { Text = "one", Guid = 1 }, [2] = { Text = "two", Guid = 2 } }
    local written
    local Mt = {}
    local function facade() return setmetatable({}, Mt) end
    local function get(name)
        calls = calls + 1
        path[#path + 1] = name
        local p = table.concat(path, ".")
        local asset, word = p:match("^AssetData%.(%d+)%.(%a+)$")
        if asset then return assets[tonumber(asset)] and assets[tonumber(asset)][word] end
        if p:match("^Participants%.%d+%.Profile$") then return facade() end
        return p:match("^Participants%.(%d+)%.Profile%.CompanyName$")
    end
    Mt.__index = function(_, name)
        if name == "GetParticipant" then return function(n) path[#path + 1] = tostring(n) return facade() end end
        if name == "Two" then return function() return 1, nil, 3 end end
        return get(name)
    end
    Mt.__newindex = function(_, name, v) written = table.concat(path, ".") .. "." .. name .. "=" .. v end
    ts = setmetatable({}, { __index = function(_, name)
        if name == "GetAssetData" then return function(n) path = { "AssetData", tostring(n) } return facade() end end
        if name == "Participants" then path = { name } return facade() end
    end })
    local one, two = ts.GetAssetData(1), ts.GetAssetData(2)
    is(one.Text, "two", "as in the game") is(two.Text, nil)
    local T = ext.ts
    one, two = T.GetAssetData(1), T.GetAssetData(2)
    for _ = 1, 2 do is(one.Text, "one") is(two.Text, "two") is(one.Guid, 1) end
    is(T.GetAssetData(T.GetAssetData(two.Guid).Guid - 1).Text, "one") is(T.GetAssetData(3).Text, nil) is(T.Nothing, nil)
    local people, get_one = T.Participants, T.Participants.GetParticipant
    local p, q = people.GetParticipant(5), get_one(6) local profile = p.Profile
    is(q.Profile.CompanyName, "6") is(profile.CompanyName, "5") is(one.Text, "one") is(profile.CompanyName, "5")
    profile.Name = "x" is(written, "Participants.5.Profile.Name=x")
    is(tostring(profile), "ts.Participants.GetParticipant(5).Profile") is(select("#", p.Two()), 3) is(select(3, p.Two()), 3)
    is(pcall(T.GetAssetData, one), false) is(pcall(people.GetParticipant, people, 5), false) is(pcall(function() p.Nothing() end), false) is(pcall(function() T.Nothing.x = 1 end), false)
    ts = setmetatable({}, { __index = function() end }) is(profile.CompanyName, nil) is(one.Text, nil) is(pcall(function() one.x = 1 end), false) is(pcall(function() get_one(1) end), false)
    ts = old
end

-- mouse
local function world(fault) host.world(0) host.match(0, 0, 0) host.look(0) host.notices(fault) end
world(0)
r = ext.mouse()
is(r.SessionID, 2) is(r.SessionGUID, 180023) is(r.x, 18.5) is(r.y, 2.0) is(r.z, 33.25) is(r.AreaID, 9730) is(r.IslandID, 24) is(r.OID, 0x260200000005)
world(1) r = ext.mouse() is(r.AreaID, nil, "small number, no island") is(r.IslandID, nil)
world(2) is(ext.mouse().AreaID, nil) world(6) is(ext.mouse().AreaID, nil)
world(3) r = ext.mouse() is(r.AreaID, nil) is(r.OID, 0x260200000006) world(4) is(ext.mouse().OID, nil)
world(5) is(select(2, ext.mouse()), "no session is shown (world map, or no game is loaded)")
host.world(1) is(select(2, ext.mouse()):match("^not possible") ~= nil, true)

-- trade routes
world(0)
r = ext.tradeRoutes.list()
is(#r, 2) is(r[1].RouteID, 5) is(r[1].Name, "") is(r[1].FolderID, 3) is(r[1].Participant, 1) is(r[1].Type, "Charter") is(#r[1].Stations + #r[1].Ships + #r[1].Errors, 0)
is(r[2].RouteID, 9) is(r[2].Name, "\u{C4} long name") is(r[2].FolderID, nil) is(r[2].Type, "Normal")
is(#r[2].Errors, 2) is(r[2].Errors[1], "NoShips") is(r[2].Errors[2], 13) is(#r[2].Ships, 2) is(r[2].Ships[2], 2 << 32 | 72)
do
    local a, b = r[2].Stations[1], r[2].Stations[2]
    is(#r[2].Stations, 2) is(a.StationID, 1) is(a.AreaID, 9730) is(a.WaitUntilFull, true) is(a.WaitUntilEmpty, false) is(a.ThrowOverboard, false) is(a.HasTradeRights, false) is(#a.Goods, 0)
    is(b.AreaID, 9731) is(b.WaitUntilFull, false) is(b.WaitUntilEmpty, true) is(b.HasTradeRights, true) is(#b.Goods, 2)
    is(b.Goods[1].GUID, 1010200) is(b.Goods[1].Loading, false) is(b.Goods[2].Loading, true) is(b.Goods[2].Amount, 50) is(b.Goods[2].Slot, 1)
end
is(#ext.tradeRoutes.list{ Participant = 0 }, 1) is(ext.tradeRoutes.list{ RouteID = 5 }[1].Participant, 1) is(#ext.tradeRoutes.list{ Participant = 7 }, 0)
is(select(2, ext.tradeRoutes.list{ Owner = 0 }), "unknown filter Owner") is(ext.tradeRoutes.list(5), nil)
for _, fault in ipairs{ 11, 12, 13, 14, 15, 16, 19 } do world(fault) is(select(2, ext.tradeRoutes.list()), "unexpected data in the game", "route fault " .. fault) end
world(17) is(select(2, ext.tradeRoutes.list()), "not available before a game is loaded") world(18) is(#ext.tradeRoutes.list(), 0)

-- changing trade routes
do
    local routes, SHIP, SHIP2, FOREIGN, OLD = ext.tradeRoutes, 2 << 32 | 34, 3 << 32 | 11, 2 << 32 | 7, 2 << 32 | 72
    local function routes_world(no, fault) world(0) host.match(4, 1, 0) host.routes(no or 0, fault or 0) end
    local function route(id) return routes.list{ RouteID = id }[1] end
    local function alive() return (host.route_count()) end
    local got_id, got_why
    local function done(id, reason) got_id, got_why = id, reason end
    local function refused(reason, f, ...)
        local ok, w = f(...)
        is(ok, nil, reason) is(w, reason) is(deliver(), 0, "nothing sent")
    end
    routes_world() before = now()
    -- the result of list fits in again and changes nothing
    r = route(9)
    is(routes.set(9, { Stations = r.Stations, Ships = r.Ships, Name = r.Name }, done), true) is(deliver(), 1) is(got_id, 9)
    is(select(2, host.route_count()), 0, "same goods are not built anew") is(select(3, host.route_count()), 0) is(alive(), 2)
    local again = route(9)
    is(again.Name, r.Name) is(#again.Ships, 2) is(again.Ships[2], OLD) is(#again.Stations, 2)
    for i, s in ipairs(r.Stations) do
        for _, k in ipairs{ "StationID", "AreaID", "WaitUntilFull", "WaitUntilEmpty", "ThrowOverboard" } do is(again.Stations[i][k], s[k], k) end
        for j, w in ipairs(s.Goods) do for k, v in pairs(w) do is(again.Stations[i].Goods[j][k], v, k) end end
    end
    is(now(), before) is(host.context(), 0, "context put back")
    -- amount only: the stations stay
    r.Stations[2].Goods[1].Amount = 7
    is(routes.set(9, { Stations = r.Stations }), true) is(route(9).Stations[2].Goods[1].Amount, 50, "not before the next tick") deliver()
    is(route(9).Stations[2].Goods[1].Amount, 7) is(route(9).Stations[2].Goods[2].Amount, 50) is(#route(9).Ships, 2)
    -- station 1 leaves, a new one comes first, the kept one keeps its number, goods and flags
    is(routes.set(9, { Stations = { { AreaID = 9730, WaitUntilFull = true, Goods = { { GUID = 1010200, Loading = true }, { GUID = 1010201, Loading = true, Amount = 3 },
        { GUID = 1010200, Loading = false } } }, { StationID = 2 } } }), true) deliver()
    r = route(9)
    is(#r.Stations, 2) is(r.Stations[1].StationID, 1) is(r.Stations[1].AreaID, 9730) is(r.Stations[1].WaitUntilFull, true) is(r.Stations[1].WaitUntilEmpty, false)
    is(#r.Stations[1].Goods, 3) is(r.Stations[1].Goods[1].Amount, 50, "usual amount") is(r.Stations[1].Goods[1].Slot, 0) is(r.Stations[1].Goods[2].Slot, 1)
    is(r.Stations[1].Goods[2].Amount, 3) is(r.Stations[1].Goods[3].Slot, 0, "unloading has its own slots")
    is(r.Stations[2].StationID, 2) is(r.Stations[2].WaitUntilEmpty, true) is(#r.Stations[2].Goods, 2) is(r.Stations[2].Goods[1].Amount, 7)
    is(routes.set(9, { Stations = { { StationID = 2, Goods = {}, WaitUntilEmpty = false }, { StationID = 1 } } }), true) deliver() r = route(9)
    is(r.Stations[1].StationID, 2, "new order") is(#r.Stations[1].Goods, 0) is(r.Stations[1].WaitUntilEmpty, false) is(#r.Stations[2].Goods, 3)
    is(select(2, host.route_count()), 2, "numbers of the goods given back") is(alive(), 2)
    -- name and ships alone
    is(routes.set(9, { Name = "Holz \u{C4} & Öl_1-2 langer Name" }), true) deliver() is(route(9).Name, "Holz \u{C4} & Öl_1-2 langer Name") is(#route(9).Stations, 2)
    for _, c in ipairs{ "x", "\u{C4}", "\u{20AC}" } do
        is(routes.set(9, { Name = c:rep(64) }), true) deliver() is(route(9).Name, c:rep(64))
        is(select(2, routes.set(9, { Name = c:rep(65) })), "Name must be a text of at most 64 characters")
    end
    is(routes.set(9, { Name = ("\u{1F600}"):rep(32) }), true) deliver() is(route(9).Name, ("\u{1F600}"):rep(32))
    is(select(2, routes.set(9, { Name = ("\u{1F600}"):rep(33) })), "Name must be a text of at most 64 characters")
    is(routes.set(9, { Name = "" }), true) deliver() is(route(9).Name, "")
    is(routes.set(9, { Ships = { OLD, SHIP } }), true) deliver() r = route(9) is(#r.Ships, 2) is(r.Ships[1], OLD) is(r.Ships[2], SHIP)
    is(select(3, host.route_count()), 1, "only the new ship is asked about")
    -- a new route takes the ship from the old one
    got_id = nil
    is(routes.create({ Participant = 0, Name = "Neu", Ships = { SHIP, SHIP2 }, Stations = { { AreaID = 9730, Goods = { { GUID = 1010200, Loading = true } } }, { AreaID = 9731 } } }, done), true)
    is(got_id, nil) deliver() is(got_id, 20) is(alive(), 3)
    r = route(20) is(r.Name, "Neu") is(r.Type, "Normal") is(r.Participant, 0) is(#r.Ships, 2) is(#r.Stations, 2) is(r.Stations[2].StationID, 2) is(#route(9).Ships, 1)
    is(routes.create{ Participant = 1, Type = "Oil", Stations = { { AreaID = 9730, Goods = { { GUID = 1010566, Loading = true, Amount = 400 } } } } }, true) deliver()
    is(route(21).Type, "Oil") is(route(21).Participant, 1) is(route(21).Stations[1].Goods[1].Amount, 400)
    is(routes.set(20, { Ships = {} }), true) deliver() is(#route(20).Ships, 0)
    is(routes.remove(20, done), true) deliver() is(got_id, 20) is(route(20), nil) is(routes.remove(21), true) deliver() is(#routes.list(), 2) is(alive(), 2)
    is(now(), before) is(host.context(), 0)
    -- refused at once
    local one = { AreaID = 9730 }
    local function with(w) return { Stations = { { AreaID = 9730, Goods = { w } } } } end
    refused("trade route does not exist", routes.set, 77, { Name = "x" }) refused("trade route does not exist", routes.remove, 77)
    refused("not a normal route of a participant", routes.set, 5, { Name = "x" }) refused("not a normal route of a participant", routes.remove, 5)
    refused("a StationID is not on this route", routes.set, 9, { Stations = { { StationID = 8 } } })
    refused("a StationID is on another island, leave it out for a new station", routes.set, 9, { Stations = { { StationID = 2, AreaID = 9730 } } })
    refused("a StationID is used twice", routes.set, 9, { Stations = { { StationID = 2 }, { StationID = 2 } } })
    for _, area in ipairs{ 0, 2, 9732, 0xFFFF } do refused("an AreaID is not an island of a loaded session", routes.set, 9, { Stations = { { AreaID = area } } }) end
    refused("a GUID is not a product", routes.set, 9, with{ GUID = 100, Loading = true }) refused("a GUID is not a product", routes.set, 9, with{ GUID = 99, Loading = true })
    for _, guid in ipairs{ 120021, 1010566, 535 } do refused("a product is not allowed on this type of route", routes.set, 9, with{ GUID = guid, Loading = true }) end
    for _, amount in ipairs{ 0, 51 } do refused("an Amount is outside the limits of this type of route", routes.set, 9, with{ GUID = 1010200, Loading = true, Amount = amount }) end
    refused("a Slot is outside the limits of this type of route", routes.set, 9, with{ GUID = 1010200, Loading = true, Slot = 8 })
    refused("a Slot is used twice", routes.set, 9, { Stations = { { AreaID = 9730, Goods = { { GUID = 1010200, Loading = true, Slot = 1 }, { GUID = 1010201, Loading = true, Slot = 1 } } } } })
    refused("a ship does not exist", routes.set, 9, { Ships = { 5 } }) refused("a ship belongs to another participant", routes.set, 9, { Ships = { FOREIGN } })
    refused("a ship is listed twice", routes.set, 9, { Ships = { SHIP, SHIP } })
    refused("nothing to change", routes.set, 9, {}) refused("unknown field Owner in changes", routes.set, 9, { Owner = 1 }) refused("changes must be a table", routes.set, 9)
    refused("a route needs at least one station, use remove to delete it", routes.set, 9, { Stations = {} })
    refused("a new station needs an AreaID", routes.set, 9, { Stations = { {} } }) refused("Loading must be true or false", routes.set, 9, with{ GUID = 1010200 })
    refused("WaitUntilFull must be true or false", routes.set, 9, { Stations = { { AreaID = 9730, WaitUntilFull = 1 } } })
    refused("Type must be Normal, Oil or Mail", routes.create, { Participant = 0, Type = "Charter", Stations = { one } })
    refused("a route needs at least one station", routes.create, { Participant = 0 }) refused("done must be a function", routes.remove, 9, 5)
    is(routes.create{ Stations = { one } }, nil) is(routes.set(9, { Name = ("x"):rep(193) }), nil) is(routes.set(9, { Name = "a\nb" }), nil)
    is(routes.set(9, { Name = "\xFF" }), nil) is(routes.set(9, { Stations = { one, n = one } }), nil) is(routes.set("9", { Name = "x" }), nil) is(deliver(), 0)
    is(#routes.list(), 2) is(alive(), 2) is(#route(9).Stations, 2)
    -- found out only during the change: everything as before, reason to done or to on_error
    for no, reason in pairs{ [5] = "a ship cannot serve this route", [7] = "a ship cannot serve this route", [1] = "a ship is not available at the moment", [2] = "a ship is not available at the moment" } do
        routes_world(no) local n = #errors
        is(routes.set(9, { Stations = { one }, Ships = { SHIP }, Name = "x" }, done), true) deliver() is(got_id, nil) is(got_why, reason) is(#errors, n)
        r = route(9) is(#r.Stations, 2) is(#r.Ships, 2) is(r.Name, "\u{C4} long name") is(alive(), 2)
        is(routes.create{ Participant = 0, Stations = { one }, Ships = { SHIP } }, true) deliver() is(#errors, n + 1) is(errors[#errors]:find(reason, 1, true) ~= nil, true)
        is(#routes.list(), 2) is(alive(), 2) is(host.context(), 0)
    end
    routes_world() is(routes.remove(9), true) is(routes.set(9, { Name = "x" }, done), true) is(deliver(), 2) is(got_why, "trade route does not exist", "deleted meanwhile")
    routes_world(0, 1) refused("this type of route does not exist", routes.set, 9, { Name = "x" })
    routes_world(0, 2) refused("not a normal route of a participant", routes.remove, 9)
    routes_world(0, 3) is(routes.set(9, { Stations = { { AreaID = 9730, Goods = { { GUID = 535, Loading = true } } } } }), true) deliver() is(route(9).Stations[1].Goods[1].GUID, 535)
    refused("a product is not allowed on this type of route", routes.set, 9, with{ GUID = 1010200, Loading = true })
    for _, fault in ipairs{ 12, 13, 14, 15, 16 } do world(fault) host.match(4, 1, 0) host.routes(0, 0) routes.set(9, { Name = "x" }) deliver() end   -- must not crash
    -- a ship between two sessions has no OID. It is not listed and stays on the route
    world(20) host.match(4, 1, 0) host.routes(0, 0) is(#route(9).Ships, 1) is(route(9).Ships[1], OLD)
    is(routes.set(9, { Ships = { SHIP } }), true) deliver() is(#route(9).Ships, 1) is(route(9).Ships[1], SHIP) is(host.route_ships(9), 2)
    host.world(13) host.match(0, 0, 0) host.look(0) host.notices(0) is(routes.list(), nil, "locked list of objects")
    -- damaged messages of another computer and raw calls
    routes_world()
    local raw, w = package.loadlib(".\\serp_luaext.dll", "ext_route"), package.loadlib(".\\serp_luaext.dll", "ext_write")
    local function send_raw(...) w(0) for _, v in ipairs{ ... } do w(8, v) end return (raw()) end
    is(raw(1), nil) is(send_raw(), -2) is(send_raw(1, 9, 0, 0, 0, 0, 0), -2) is(send_raw(1, 9, 0, 0, 1, 1, 0, 0), -2) is(send_raw(1, 9, 0, 0, 1, 65, 0, 0), -2)
    is(send_raw(1, 9, 0, 0, 1, 1, 0, 0, -1, 9730, 0, 0, 0, 1 << 60), -2) is(send_raw(1, 9, 0, 0, 1, 1, 0, 0, -1, 9730, 0, 0, 0, -2), -2)
    is(send_raw(1, 9, 0, 0, 2, 0, 1 << 60, 0), -2) is(send_raw(9, 9, 0, 0, 0, 0, 0, 0), -2) is(send_raw(4, 9, 0, 0, 0, 0, 0, 0), -2) is(send_raw(2, -1, 1, 0, 1, 1, 0, 0, -1, 9730, 0, 0, 0, 0), -2)
    is(send_raw(1, 9, 0, 0, 0, 0, 0, 0, 5), -2) is(send_raw(1, 9, 0, 0, 2, 0, 2, 0, SHIP, SHIP), -2)
    is(#routes.list(), 2) is(alive(), 2)
    host.match(0, 0, 0)
end

-- notifications
local function seen() local t = {} for i = 1, 9 do t[i] = host.seen(i - 1) end return t end
local function bits(v) return (string.unpack("<I4", string.pack("<f", v))) end
world(0) before = now()
is(ext.notify{ GUID = 100 }, true) r = seen() is(r[1], 100) is(r[2], 1) is(r[3], 0)
r, why = ext.notify{ GUID = 101 } is(r, nil) is(why, "the game did not show it: AddNotification - Not allowed yet")
r, why = ext.notify{ GUID = 102 } is(r, nil) is(why, "unexpected data in the game") is(host.mark(), 7, "mark after an error")
is(select("#", ext.notify{ GUID = 101 }), 2)
is(select(2, ext.notify{ GUID = 103 }):match("no notification with this GUID") ~= nil, true, "not the old reason")
is(ext.notify{ GUID = 100, SessionGUID = 180025, x = 5, z = 7.5 }, true) r = seen()
is(r[2], 1) is(r[3], 0) is(r[4], bits(5)) is(r[5], 0) is(r[6], bits(7.5)) is(r[7], 180025) is(r[8], 0, "no trace") is(r[9], 1) is(now(), before)
do
    local o = objects.list{ AllStates = true }[1]
    is(ext.notify{ GUID = 100, OID = o.OID }, true) r = seen()
    is(r[3], o.OID) is(r[4], bits(o.x)) is(r[5], bits(o.y)) is(r[6], bits(o.z)) is(r[7], o.SessionGUID)
    is(select(2, ext.notify{ GUID = 100, OID = o.OID | 0xFFFFFF }), "object does not exist")
    is(select(2, ext.notify{ GUID = 101, OID = o.OID }):match("Not allowed yet$") ~= nil, true)
    is(select(2, ext.notify{ GUID = 103, OID = o.OID }):match("cannot have a target$") ~= nil, true)
    is(select(2, ext.notify{ GUID = 102, OID = o.OID }), "unexpected data in the game") is(now(), before, "context after an error")
    is(host.context() and ext.inContext({ Participant = 3 }, function() return true end), true)
end
is(select(2, ext.notify{ GUID = 100, SessionGUID = 180045, x = 1, z = 1 }), "session is not loaded")
is(select(2, ext.notify{ GUID = 100, SessionGUID = 1, x = 1, z = 1 }), "session is not loaded")
for _, n in ipairs{ {}, { GUID = 0 }, { GUID = "a" }, { GUID = 1, x = 1 }, { GUID = 1, x = 1, z = 1 }, { GUID = 1, SessionGUID = 180023 }, { GUID = 1, y = 1 },
    { GUID = 1, OID = 5, x = 1, z = 1, SessionGUID = 180023 }, { GUID = 1, SessionGUID = 180023, x = 0/0, z = 1 }, { GUID = 1, SessionGUID = 180023, x = 1, z = 1/0 },
    { GUID = 1, SessionGUID = 180023, x = "1", z = 1 }, { GUID = 1, Peer = 16 }, { GUID = 1, Participant = 0xA9 }, 5 } do
    r, why = ext.notify(n) is(r, nil) is(type(why), "string")
end
host.world(1) is(select(2, ext.notify{ GUID = 100 }):match("^not possible") ~= nil, true)
-- for one computer or one participant: sent by computer 0, arrives on computers 0, 1 and 4 (coop partner of 0)
local function arrives(own, n)
    host.world(0) host.match(own, 1, 0) host.look(0) host.notices(0)
    is(ext.notify(n), true) is(host.seen(0), 0, "not before the next tick")
    is(deliver(), 1)
    return host.seen(0) == n.GUID
end
do
    local n = #errors
    for own, expected in pairs{ [0] = { true, false }, [1] = { false, false }, [4] = { true, true } } do
        is(arrives(own, { GUID = 100, Participant = 0 }), expected[1], "participant, computer " .. own)
        is(arrives(own, { GUID = 100, Peer = 4 }), expected[2], "peer, computer " .. own)
        is(arrives(own, { GUID = 100, Peer = 4, Participant = 1 }), false)
    end
    is(arrives(4, { GUID = 101, Peer = 4, SessionGUID = 180023, x = 1.5, z = 2 }), true) is(host.seen(3), bits(1.5))
    is(#errors, n, "a refusal is no error")
    is(mp.send("Serp_LuaExt_notify", { GUID = "x" }), true) deliver() is(#errors, n + 1)
    is(mp.send("Serp_LuaExt_notify", { GUID = 101 }), true) deliver() is(#errors, n + 1, "a refusal is no error")
    is(mp.send("Serp_LuaExt_notify", { GUID = 102 }), true) deliver() is(#errors, n + 2) is(errors[#errors]:find("notify: unexpected data", 1, true) ~= nil, true) errors[#errors] = nil
end
world(0)

-- character notifications with own text and buttons
do
    local shows = ext.notify
    local function fresh(fault, look) host.world(0) host.match(0, 0, 0) host.look(look or 0) host.notices(0) host.windows(0, 0, 0) host.cards(fault or 0) end
    local function open() return (host.card()) end
    local function button(n, b, offset) return host.card(n, b, offset) end
    local log = {}
    local function said(s) return function() log[#log + 1] = s end end
    fresh() local before_n = now()
    local a = shows{ Text = "Die Piraten verlangen 10.000 M\u{FC}nzen.", Profile = 73, Buttons = { { Icon = 500109, OnClick = said("yes") }, { Icon = 500108, Infotip = 12 } }, OnClose = said("closed") }
    is(type(a), "table") is(open(), 1) is(a.isOpen(), true) is(host.template(), 1) is(now(), before_n) is(host.mark(), 7)
    is(host.card(0, 0x150), 1500009960) is(host.card(0, 0x158), 1500009960) is(host.card(0, 0x15C), 0) is(host.card(0, 0x160), 0) is(host.card(0, 0x164), 73)
    is(ext.text.label(1500009960), "Die Piraten verlangen 10.000 M\u{FC}nzen.")
    is(button(0, 0, 0) & 255, 1) is(button(0, 0, 4), 500109) is(button(0, 0, 12), 0) is(button(0, 1, 4), 500108) is(button(0, 1, 12), 12)
    ext.poll() is(#log, 0)
    -- a second one gets its own text, a third one none
    local b = shows{ Text = "zwei", Profile = 1, Buttons = { { Icon = 1, OnClick = said("again"), StaysOpen = true } } }
    is(host.card(1, 0x150), 1500009961) is(button(1, 0, 0) & 255, 0)
    local c = shows{ Text = 12076, Profile = 1 } is(host.card(2, 0x150), 12076) is(open(), 3)
    host.click(1, 0, 0) host.click(1, 0, 0) is(#log, 0, "not inside the click") ext.poll() is(table.concat(log, " "), "again again") is(b.isOpen(), true)
    -- foreign, damaged and old commands
    host.click(1, 0, 1) host.click(1, 0, 2) host.click(1, 0, 3) ext.poll() is(#log, 2)
    host.click(0, 0, 0) is(a.isOpen(), false) is(open(), 2) ext.frame() is(log[3], "yes") is(#log, 3, "no OnClose after a button") ext.poll() is(#log, 3)
    -- the text is free again
    local d = shows{ Text = "drei", Profile = 1, OnClose = said("d") } is(host.card(2, 0x150), 1500009960)
    is(d.close(), true) is(d.close(), true) is(d.isOpen(), false) is(#log, 3) ext.poll() is(log[4], "d")
    is(b.close(), true) is(c.close(), true) ext.poll() is(open(), 0) is(#log, 4)
    -- a button without a function, buttons removed, those of the asset kept
    shows{ Text = "a", Profile = 1, Buttons = { { Icon = 1 } }, OnClose = said("no") } host.click(0, 0, 0) ext.poll() is(#log, 4)
    a = shows{ GUID = 1500009968, Buttons = {} } is(host.card(0, 0x150), 10) is(host.card(0, 0x15C), 11) is(host.card(0, 0x164), 7) a.close()
    a = shows{ Text = "a", Profile = 1 } is(host.template(), 1) is(host.card(0, 0x1D8), host.card(0, 0x1E0), "no placeholders") a.close() ext.poll()
    a = shows{ GUID = 1500009968, Text = "a" } is(host.card(0, 0x1D8) ~= host.card(0, 0x1E0), true, "those of the template") a.close() ext.poll()
    a = shows{ GUID = 1500009968, OnClose = said("e") } is(button(0, 3, 0) & 255, 0) a.close() ext.poll() is(log[5], "e")
    -- closing by itself
    local done, asked = false, 0
    a = shows{ Text = "a", Profile = 1, CloseIf = function() asked = asked + 1 return done end, OnClose = said("over") }
    ext.poll() ext.frame() is(asked, 2) is(a.isOpen(), true) done = true ext.poll() is(a.isOpen(), false) is(log[6], "over") ext.poll() is(asked, 3) is(#log, 6)
    local e = #errors
    a = shows{ Text = "a", Profile = 1, CloseIf = function() error("bad") end } ext.poll() ext.poll() is(#errors, e + 1) is(errors[#errors]:match("^notify: .*bad$") ~= nil, true) is(a.isOpen(), true) a.close()
    shows{ Text = "a", Profile = 1, Buttons = { { Icon = 1, OnClick = function() error("click") end } } } host.click(0, 0, 0) ext.poll() is(#errors, e + 2)
    shows{ Text = "a", Profile = 1, OnClose = function() error("close") end }.close() ext.poll() is(#errors, e + 3)
    -- showing the next one from a click
    shows{ Text = "a", Profile = 1, Buttons = { { Icon = 1, OnClick = function() shows{ Text = "b", Profile = 2, OnClose = said("f") } end } } }
    host.click(0, 0, 0) ext.poll() is(open(), 1) is(host.card(0, 0x164), 2) is(ext.text.label(host.card(0, 0x150)), "b")
    -- all gone, as after loading a game
    fresh() ext.poll() is(log[7], "f")
    -- loading a game keeps the notifications with their ids. Their functions belong to the game before
    fresh() log[8] = nil
    a = shows{ Text = "a", Profile = 1, Buttons = { { Icon = 1, OnClick = said("old") } }, OnClose = said("lost") }
    b = shows{ Text = "b", Profile = 1 } c = shows{ Text = 12, Profile = 1 } is(open(), 3)
    host.reload() is(a.isOpen(), false) is(b.isOpen(), false) is(open(), 3) is(b.close(), true) is(open(), 3, "not that of the savegame")
    ext.poll() is(open(), 1, "only the foreign one stays") is(log[8], "lost") ext.poll() is(#log, 8) is(open(), 1)
    fresh() ext.poll() b = shows{ Text = 5, Profile = 1, Buttons = { { Icon = 1 } } } ext.poll() is(open(), 1, "known") host.reload()
    a = shows{ Text = "n", Profile = 1 } is(open(), 1, "closed before a new one") is(a.isOpen(), true) is(host.card(0, 0x150), 1500009960)
    -- the same if the game was left before: no function runs
    fresh() ext.poll() a = shows{ Text = "a", Profile = 1, Buttons = { { Icon = 1, OnClick = said("old") } }, OnClose = said("late"), CloseIf = said("asked") }
    local entries = #log host.click(0, 0, 1) event.OnLeaveUIState[1](63) event.OnLeaveUIState[1](170) host.reload() ext.poll() ext.frame() is(#log, entries) is(open(), 0)
    -- too many
    fresh() ext.poll()
    for i = 1, 8 do is(type(shows{ Text = "t" .. i, Profile = 1 }), "table") end
    r, why = shows{ Text = "t9", Profile = 1 } is(r, nil) is(why:match("^already 8") ~= nil, true) is(open(), 8) is(type(shows{ Text = 5, Profile = 1 }), "table")
    fresh() ext.poll() is(type(shows{ Text = "t9", Profile = 1 }), "table") is(host.card(0, 0x150), 1500009960)
    -- refused, damaged
    local card = { Text = "a", Profile = 1, Buttons = { { Icon = 1 }, { Icon = 2 } } }
    for fault, expected in pairs{ "the game did not show it", "unexpected data in the game", "unexpected data in the game",
            "the game did not show it: AddNotification - Not allowed yet", "unexpected data in the game", "the game did not show it" } do
        fresh() ext.poll() fresh(fault)
        r, why = shows(card) is(r, nil, "fault " .. fault) is(why, expected) is(host.template(), 1) is(host.mark(), 7) is(open(), 0)
        local _, gone = host.card() is(gone, (fault == 3 or fault == 4 or fault == 6) and 1 or 0, "destroyed " .. fault) ext.poll()
    end
    for _, look in ipairs{ 20, 21 } do fresh(0, look) r, why = shows(card) is(r, nil) is(why:match("^no character notification") ~= nil, true) end
    fresh() for _, guid in ipairs{ 10, 4711 } do is(select(2, shows{ GUID = guid, Text = "a" }):match("^no character notification") ~= nil, true) end
    host.active(0) is(select(2, shows(card)):match("NativeModBase") ~= nil, true) is(type(shows{ Text = "a", Profile = 1 }), "table") host.active(1)
    host.world(1) is(select(2, shows(card)):match("^not possible") ~= nil, true) fresh() ext.poll()
    for _, n in ipairs{ { Text = "a" }, { Profile = 1 }, { Buttons = {} }, { Text = "[", Profile = 1 }, { Text = ("x"):rep(4001), Profile = 1 }, { Text = "a\0", Profile = 1 }, { Text = 0, Profile = 1 },
        { Text = true, Profile = 1 }, { Text = "a", Profile = 0 }, { Text = "a", Profile = 1, OID = 5 }, { Text = "a", Profile = 1, SessionGUID = 1, x = 1, z = 1 },
        { Text = "a", Profile = 1, Buttons = 5 }, { Text = "a", Profile = 1, Buttons = { 5 } }, { Text = "a", Profile = 1, Buttons = { {} } }, { Text = "a", Profile = 1, Buttons = { { Icon = 1, Text = "x" } } },
        { Text = "a", Profile = 1, Buttons = { { Icon = 1, OnClick = 5 } } }, { Text = "a", Profile = 1, Buttons = { { Icon = 1 }, { Icon = 1 }, { Icon = 1 }, { Icon = 1 } } },
        { Text = "a", Profile = 1, Buttons = { a = 1 } }, { Text = "a", Profile = 1, OnClose = 1 }, { Text = "a", Profile = 1, CloseIf = 1 },
        { Text = "a", Profile = 1, Peer = 0, Buttons = { { Icon = 1 } } }, { Text = "a", Profile = 1, Participant = 0, OnClose = print }, { Text = "a", Profile = 1, Peer = 0, CloseIf = print } } do
        r, why = shows(n) is(r, nil) is(type(why), "string") is(open(), 0)
    end
    -- text and portrait may travel to another computer
    host.world(0) host.match(0, 1, 0) host.look(0) host.notices(0) host.windows(0, 0, 0) host.cards(0)
    is(shows{ Text = "f\u{FC}r alle", Profile = 5, Participant = 0 }, true) is(open(), 0) deliver() is(open(), 1) is(ext.text.label(1500009960), "f\u{FC}r alle") is(host.card(0, 0x164), 5)
    fresh() ext.poll()
end

-- who started the script
do
    world(0) host.active(1)
    local trigger = ext.trigger
    r, why = trigger() is(r, nil) is(why:match("^no trigger") ~= nil, true)
    host.script(2, 1500005600, 0) r = trigger() is(r.Participant, 2) is(r.GUID, 1500005600) is(r.QuestID, nil)
    host.script(41, 0, 77) r = trigger() is(r.Participant, 41) is(r.GUID, nil) is(r.QuestID, 77)       -- a script that starts another one
    host.script() is(trigger().Participant, 2) host.script() is(trigger(), nil)
    host.script(0xFFFF, 1, 0) is(trigger().Participant, nil) is(trigger().GUID, 1) host.script()
    -- after an error of the game nothing old stays
    host.script(3, 1, 1) host.pass() is(trigger(), nil) host.script() is(trigger(), nil)
    for i = 1, 10 do host.script(i, 0, 0) end is(trigger(), nil, "too deep") for i = 1, 3 do host.script() end is(trigger().Participant, 7) for i = 1, 7 do host.script() end is(trigger(), nil)
    host.active(0) is(select(2, trigger()):match("NativeModBase") ~= nil, true) host.active(1)
    host.world(1) host.script(4, 0, 0) is(select(2, trigger()):match("^not possible") ~= nil, true) host.script() world(0) is(trigger(), nil)
end
world(0)

-- creating objects
do
    local spawn, MAIN = objects.spawn, math.mininteger | 9730 << 32 | 4467
    local function spawn_world(fault) host.world(0) host.match(4, 1, 0) host.look(0) host.notices(0) host.spawn(fault or 0) end
    local function made() local t = {} for i = 1, 12 do t[i] = host.made(i - 1) end return t end
    local function n() return (host.made()) end
    local got_id, got_why
    local function done(id, reason) got_id, got_why = id, reason end
    local function with(o) local t = { GUID = 10, SessionGUID = 180023, x = 20, z = 5, Owner = 0 } for k, v in pairs(o or {}) do t[k] = v end return t end
    local function refused(reason, o)
        local before_n = n()
        local ok, w = spawn(o)
        is(ok, nil, reason) is(w, reason) is(deliver(), 0, "nothing sent") is(n(), before_n, reason)
    end
    local function created(o)
        got_id, got_why = nil, nil
        local ok, w = spawn(with(o), done) is(ok, true, w) is(got_id, nil, "not before the next tick")
        is(deliver(), 1) is(got_why, nil) return made()
    end
    spawn_world() before = now()
    -- a building with every check: the game repeats them itself
    is(spawn(with{ Rotation = 90, Variation = 1 }, done), true) is(n(), 0, "asking creates nothing") is(deliver(), 1)
    is(got_id, 9730 << 32 | 900) is(n(), 1) r = made()
    is(r[1], 10) is(r[2], 0) is(r[3], bits(20.5), "place of the check") is(r[4], bits(2)) is(r[5], bits(5)) is(r[6], bits(1.57079637))
    is(r[7], 1, "variation") is(r[8], 0, "no main building") is(r[9], 8, "free, but checked") is(r[10], 127) is(r[11], bits(0), "exactly there") is(r[12], 9730)
    is(now(), before) is(host.context(), 0, "context put back")
    for turn, angle in pairs{ [0] = 0, [180] = 3.14159274, [270] = 4.71238899 } do is(created{ Rotation = turn }[6], bits(angle)) end
    is(created{ Rotation = 90.0, x = 20.25 }[3], bits(20.75)) is(created{ Radius = 6 }[11], bits(6)) is(created{ Check = true }[9], 8) is(created{ Check = {} }[9], 8)
    is(created{ Check = { Island = true, Ground = true } }[9], 8)
    -- each check alone
    r = created{ Owner = 1, Check = { IslandOwner = false } } is(r[2], 1, "foreign building") is(r[9], 12) is(r[10], 31)
    r = created{ x = 5, Check = { Island = false, Unique = false } } is(r[9], 12) is(r[10], 15) is(r[4], bits(0), "not below the water")
    r = created{ Check = { Ground = false } } is(r[9], 12) is(r[10], 120)
    refused("the island does not belong to Owner", with{ Owner = 1 }) refused("the island does not belong to Owner", with{ x = 40 })
    refused("the position is not on an island", with{ x = 5 }) refused("the position is not on an island", with{ x = 50, z = 9 })
    is(created{ x = 50, z = 7 }[3], bits(50.5), "block with a list of its own")
    refused("the position is not on an island", with{ x = 5, Check = { IslandOwner = false } })
    -- none at all, but on the grid
    r = created{ x = 40.75, z = 9.5, Owner = 3, Check = false } is(r[2], 3) is(r[3], bits(40)) is(r[5], bits(9)) is(r[9], 12) is(created{ x = 5, Check = false }[4], bits(0))
    refused("the position is outside the map", with{ x = 64 }) refused("the position is outside the map", with{ z = -1 }) refused("the position is outside the map", with{ x = 64, Check = false })
    refused("the position is outside the map", with{ x = 63.75, z = 5 })
    refused("this building has no such Variation", with{ Variation = 2 })
    for _, guid in ipairs{ 50, 60, 77 } do refused("GUID is not a building or something that moves", with{ GUID = guid }) end
    -- slots
    r = created{ GUID = 30, x = 22, z = 18 } is(r[3], bits(20)) is(r[4], bits(3)) is(r[5], bits(20)) is(r[6], bits(1.57079637)) is(r[9], 8)
    refused("no free building slot of this kind there", with{ GUID = 30, x = 28, z = 18 }) refused("the island does not belong to Owner", with{ GUID = 30, x = 22, z = 18, Owner = 1 })
    r = created{ GUID = 30, x = 22, z = 18, Owner = 1, Check = { IslandOwner = false } } is(r[2], 1) is(r[3], bits(20)) is(r[9], 12)
    r = created{ GUID = 30, x = 28, z = 18, Check = { Ground = false } } is(r[3], bits(28.5)) is(created{ GUID = 30, x = 28, z = 18, Check = false }[3], bits(28))
    -- modules
    r = created{ GUID = 40, MainBuilding = MAIN } is(r[8], MAIN) is(r[9], 8) is(created{ GUID = 40, Check = { Module = false } }[8], 0)
    refused("this building is a module and needs MainBuilding", with{ GUID = 40 }) refused("MainBuilding is only for modules", with{ MainBuilding = MAIN })
    for _, oid in ipairs{ 5, 2 << 32 | 34 } do refused("MainBuilding does not take this module", with{ GUID = 40, MainBuilding = oid }) end
    refused("MainBuilding does not take this module", with{ GUID = 40, MainBuilding = MAIN, x = 40, Owner = 1 })
    -- ships
    is(select(2, host.made()), 0, "no search so far")
    is(spawn({ GUID = 20, SessionGUID = 180023, x = 5.5, z = 7, Owner = 17 }, done), true) is(select(2, host.made()), 0, "no random numbers on one computer alone") deliver()
    is(got_id >> 32, 2) r = made() is(r[1], 20) is(r[2], 17) is(r[3], bits(5.5)) is(r[5], bits(7)) is(now(), before) is(host.context(), 0)
    is(created{ GUID = 20, x = 30, Radius = 30 }[3], bits(5), "place that was found")
    do
        local count = n()
        is(spawn(with{ GUID = 20 }, done), true) deliver() is(got_id, nil) is(got_why, "no free place for this unit there") is(n(), count)
    end
    for k, v in pairs{ Rotation = 90, Variation = 1, MainBuilding = MAIN, Check = false } do
        refused("Rotation, Variation, MainBuilding and Check are only for buildings", with{ GUID = 20, x = 5, [k] = v })
    end
    -- wrong requests
    refused("session is not loaded", with{ SessionGUID = 180045 }) refused("session is not loaded", with{ SessionGUID = 5 })
    refused("unknown field Participant in the object", with{ Participant = 1 }) refused("the object must be a table", 5)
    refused("unknown field Region in Check", with{ Check = { Region = false } }) refused("Unique must be true or false", with{ Check = { Unique = 0 } }) refused("Check must be a table", with{ Check = 5 })
    for _, v in ipairs{ 45, -90, 360, "90", 0/0 } do refused("Rotation must be 0, 90, 180 or 270", with{ Rotation = v }) end
    for _, v in ipairs{ -1, 101, 0/0, "5" } do refused("Radius must be a number from 0 to 100", with{ Radius = v }) end
    refused("x must be a number in the map", with{ x = 0/0 }) refused("z must be a number in the map", with{ z = "5" })
    for _, o in ipairs{ { GUID = 0 }, { GUID = "a" }, { Owner = 0xA9 }, { Owner = -1 }, { Variation = -1 }, { MainBuilding = "a" } } do is(spawn(with(o)), nil) end
    is(spawn({}), nil) is(select(2, spawn(with(), 5)), "done must be a function") is(deliver(), 0)
    -- faults of the world
    spawn_world(4) refused("the building does not fit there", with()) is(created{ Radius = 6 }[3], bits(21.5)) is(created{ Check = false }[3], bits(20))
    spawn_world(5) refused("the limit for this building is reached", with()) is(created{ Check = { Unique = false } }[9], 12)
    spawn_world(6) refused("MainBuilding does not take this module", with{ GUID = 40, MainBuilding = MAIN }) is(created{ GUID = 40, MainBuilding = MAIN, Check = { Module = false } }[8], MAIN)
    spawn_world(7) is(created{ Owner = 1 }[10], 31, "kind of building that may stand on any island")
    spawn_world(9) refused("this building has no such Variation", with()) spawn_world(3) refused("this building has no such Variation", with())
    spawn_world(2) is(created()[4], bits(0), "no height map")
    for _, fault in ipairs{ 1, 12 } do spawn_world(fault) refused("unexpected data in the game", with()) is(host.context(), 0) end
    for fault, reason in pairs{ [8] = "the game refused it", [10] = "unexpected data in the game" } do
        spawn_world(fault) local e = #errors
        is(spawn(with(), done), true) deliver() is(got_id, nil) is(got_why, reason) is(#errors, e) is(host.context(), 0) is(now(), before)
        is(spawn(with()), true) deliver() is(#errors, e + 1) is(errors[#errors]:find("spawn: " .. reason, 1, true) ~= nil, true) errors[#errors] = nil
    end
    spawn_world(8) is(spawn(with{ GUID = 20, x = 5 }, done), true) deliver() is(got_why, "the game refused it")
    spawn_world() is(spawn(with(), done), true) host.spawn(5) is(deliver(), 1) is(got_why, "the limit for this building is reached", "changed meanwhile") is(n(), 0)
    -- the same limited building already stands on the island, whoever owns it
    spawn_world(13) refused("the limit for this building is reached", with()) refused("the limit for this building is reached", with{ Check = { IslandOwner = false } })
    is(created{ Check = { Unique = false } }[9], 12) is(created{ x = 40, Owner = 1 }[9], 8, "another island") is(created{ Check = false }[9], 12)
    for fault = 14, 15 do spawn_world(fault) is(created()[9], 8) end
    spawn_world(16) refused("MainBuilding does not take this module", with{ GUID = 40, MainBuilding = MAIN })
    -- locked lists are not "does not exist"
    do
        local locked = "the game is changing its object lists, try again next tick"
        host.world(4) host.match(4, 1, 0) host.look(0) host.notices(0) host.spawn(0)
        refused(locked, with()) refused(locked, with{ GUID = 40, MainBuilding = MAIN + 1 }) is(host.context(), 0)
        is(created{ GUID = 40, MainBuilding = MAIN }[8], MAIN)
        spawn_world() refused("MainBuilding does not take this module", with{ GUID = 40, MainBuilding = MAIN + 1 })
    end
    is(#objects.list{ SessionGUID = 180023 } > 0, true, "list still works")
    -- another computer creates the same without calling done
    spawn_world() got_id = nil is(spawn(with(), done), true) host.frames()
    do
        local f = io.open("frames.bin", "rb") local code = select(7, ("<I4I4I4I2I4I2s4"):unpack(f:read("a"))) f:close()
        host.match(1, 1, 0) assert(load("return " .. code))() is(n(), 1) is(made()[1], 10) is(got_id, nil)
    end
    -- damaged messages and raw calls
    spawn_world()
    for _, m in ipairs{ {}, { 5 }, { { 1, 2 } }, { { 10, 180023, 0, 0, 0, 0, 0, 0, 0, "a" } } } do is(mp.send("Serp_LuaExt_spawn", m), true) deliver() is(n(), 0) end
    local raw, w = package.loadlib(".\\serp_luaext.dll", "ext_spawn"), package.loadlib(".\\serp_luaext.dll", "ext_write")
    local function send_raw(...) w(0) for _, v in ipairs{ ... } do w(8, v) end return (raw()) end
    is(raw(1), nil) is(send_raw(), -2) is(send_raw(0, 10, 180023, 0, 0, 0, 0, 0, 0, 0), -2) is(send_raw(0, 10, 180023, 0, 0, 0, 0, 0, 0, 0, 63, 0), -2)
    is(send_raw(2, 10, 180023, 0, 0, 0, 0, 0, 0, 0, 63), -2) is(send_raw(0, 10, 180023, 0, 0, 0xA9, 0, 0, 0, 0, 63), -2) is(send_raw(0, 10, 180023, 0, 0, 0, 0x7FC00000, 0, 0, 0, 63), -2)
    is(send_raw(0, 10, 180023, 0, 0, 0, 0, 4, 0, 0, 63), -2) is(send_raw(0, 10, 180023, 0, 0, 0, 0, 0, 0, 0, 64), -2) is(send_raw(0, 10, 180023, 0x7FC00000, 0, 0, 0, 0, 0, 0, 63), 0)
    is(n(), 0) host.world(1) is(select(2, spawn(with())):match("^not possible") ~= nil, true)
    host.match(0, 0, 0)
end
world(0)

-- wrong calls of the raw DLL functions return nothing
local write = package.loadlib(".\\serp_luaext.dll", "ext_write")
is(select("#", write("a")), 0) is(select("#", write()), 0) is(select("#", write(9, 1)), 0) is(select("#", write(-1, 1)), 0)
local raw = package.loadlib(".\\serp_luaext.dll", "ext_objects")
is(select("#", raw()), 0) is(select("#", raw("a")), 0) write(0) is(raw(0), -2)
write(0) write(24, 0, -1 & 0xFFFFFFFF, 9) is(raw(0), -2, "promised more numbers than sent")
local t = os.clock()
for _ = 1, 20000 do py.call("utils.getPauseTime") end
print(checks .. " checks passed, " .. ("%.1f"):format((os.clock() - t) / 20000 * 1e6) .. " microseconds per Python call")
