-- Run from Native with Lua 5.3. Never load a provider from disk.
local function contents(path)
    local f = assert(io.open("NativeEnumExtensions/" .. path, "r"))
    local s = f:read("*a"):gsub("\r\n","\n")
    f:close()
    return s
end
local guide = contents("modding.md")
local example = assert(guide:match("```lua\n(.-)\n```"))
local function insert(marker, body)
    local i, j = example:find(marker, 1, true)
    assert(i and not example:find(marker, j+1, true), marker)
    example = example:sub(1, i-1) .. body .. example:sub(j+1)
end
insert("-- Paste the contents of difficulty.lua here.", contents("difficulty.lua"))
insert("-- Apply your own new-game rules here.", "record('new', level, takeover)")
insert("-- Restore any per-load state here.", "record('load', level, takeover)")

local dir = [[X:\Offline\Bin\Win64]]
local gen, fresh, choices = nil, nil, {}
local function setup()
    local env = setmetatable({
        package={path=dir..[[\lua\?.lua]], cpath=dir..[[\?.dll]]},
        event={OnSessionEnter={}}, system={}, calls={}, errors={}
    }, {__index=_G})
    env._G = env
    env.print = function(msg) table.insert(env.errors, msg) end
    env.package.loadlib = function(path, entry)
        assert(path == dir..[[\NativeModBase\modules\NativeEnumExtensions.dll]] and entry=="NeeDifficultyV1")
        return function(k) return gen, fresh, choices[k] end
    end
    env.system.start = function(job)
        assert(not env.job)
        env.job = coroutine.create(job)
    end
    env.record = function(kind, a, b) table.insert(env.calls, kind..a..b) end
    return env
end

local function run(env, code)
    assert(load(code or example, "guide", "t", env))()
end
local function failure(reason, change)
    local env = setup()
    change(env)
    run(env)
    assert(#env.errors==1 and env.errors[1]=="NativeEnumExtensions difficulty: "..reason, reason)
    assert(not env.job and not env.g_NeeDifficulty and not env.g_MyModDifficultySubscription)
end
failure("no Lua library loader", function(e) e.package.loadlib=nil end)
failure("unexpected game paths", function(e) e.package.path=[[X:\Offline\lua\?.lua]] end)
failure("provider unavailable", function(e) e.package.loadlib=function() error("missing DLL") end end)
failure("provider unavailable", function(e) e.package.loadlib=function() return nil end end)
failure("no event delivery", function(e) e.event.OnSessionEnter=nil end)
failure("no event delivery", function(e) e.system.start=nil end)
local env = setup()
local function tick()
    assert(coroutine.resume(env.job))
    assert(#env.errors==0 and #env.event.OnSessionEnter==1)
end
run(env)
run(env)
tick()
local api = env.g_NeeDifficulty
assert(select(2,api.get("Mod67"))=="unknown category")
assert(select(2,api.get("Mod1"))=="no confirmed game")
gen, fresh, choices = 1, 1, {[33]=0,[98]=1}
tick()
tick()
assert(#env.calls==1 and env.calls[1]=="new01")
local second, count = example:gsub("g_MyModDifficultySubscription","g_SecondModSubscription")
assert(count==2)
run(env, second)
tick()
assert(#env.calls==2 and env.calls[2]=="new01")
local first = api.current()
gen, fresh, choices = 2, 0, {}
tick()
assert(#env.calls==2 and select(2,api.get("Mod1"))=="selection unavailable")
gen, choices = 3, {[33]=2,[98]=0}
tick()
assert(#env.calls==4 and env.calls[3]=="load20" and env.calls[4]=="load20")
assert(select(2,first.get("Mod1"))=="game changed")
env.g_MyModDifficultySubscription()
env.g_MyModDifficultySubscription=nil
gen = 4
tick()
assert(#env.calls==5)
run(env)
tick()
tick()
assert(#env.calls==6 and env.calls[6]=="load20")
print("PASS guide Lua example, two mods, new/load, re-subscription, six startup failures and four query diagnostics")
