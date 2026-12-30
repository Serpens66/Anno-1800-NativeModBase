-- Run from Native with Lua 5.3. Loads both current Lua sources into a shared,
-- isolated environment. No game files, real DLLs or accounts are accessed.
local function test(reverse)
    local generation, fresh, count, choices = nil, nil, 0, {}
    local jobs, errors, seen = {}, {}, {}
    local root = [[X:\Offline\Bin\Win64]]
    local env = setmetatable({
        event = {OnSessionEnter={}, OnLeaveUIState={}},
        package = {path=root..[[\lua\?.lua]], cpath=root..[[\?.dll]]},
        system = {start=function(f, name)
            assert(not jobs[name], name)
            jobs[name]=coroutine.create(f)
        end},
        print = function(msg) errors[#errors+1]=msg end
    }, {__index=_G})
    env._G=env
    local function read(k)
        if not generation then return end
        return generation, fresh, choices[k]
    end
    env.package.loadlib=function(file, symbol)
        if file==root..[[\NativeModBase\modules\NativeEnumExtensions.dll]] then
            assert(symbol=="NeeDifficultyV1")
            return read
        end
        assert(file=="serp_luaext.asi")
        if symbol=="ext_info" then return function() return env.g_LuaExt_Serp.version end end
        if symbol=="ext_notice" then return function(k) assert(k==0) return 0 end end
        if symbol=="ext_game" then return function() return count,fresh end end
        return function() error("unexpected DLL call "..symbol) end
    end
    local function load(file)
        return assert(loadfile(file,"t",env))()
    end
    local function tick()
        local order={}
        for name in pairs(jobs) do order[#order+1]=name end
        table.sort(order,function(a,b) if reverse then return a>b else return a<b end end)
        for _, name in ipairs(order) do
            local job=jobs[name]
            assert(coroutine.resume(job))
            if coroutine.status(job)=="dead" then jobs[name]=nil end
        end
    end
    local function emit(key, arg)
        for _,f in ipairs(env.event[key]) do f(arg) end
    end
    local extPath="LuaExtension/lua/serp_luaext.lua"
    local neePath="NativeEnumExtensions/difficulty.lua"
    local ext,api
    if reverse then api=load(neePath) ext=load(extPath)
    else ext=load(extPath) api=load(neePath) end
    assert(load(neePath)==api and load(extPath)==ext)
    local starts, ends, late, saved, reads=0,0,0,nil,{}
    local session, stopped, resumed=0,0,0
    assert(ext.game.onStart("offline",function(e)
        starts=starts+1
        session=starts
        reads[starts]={e.NewGame,e.Resumed,api.get("Mod1")}
    end))
    assert(ext.game.onEnd("offline",function()
        assert(session==starts)
        session=0
        ends=ends+1
    end))
    assert(#env.event.OnSessionEnter==2)
    api.onGameLoaded(function(game)
        seen[#seen+1]={game.Generation,game.NewGame,game.get("Mod1"),game.get("Mod66")}
        api.poll()
        if not saved then saved=game end
    end)
    tick()
    assert(not api.current() and #seen==0 and starts==0)
    generation,fresh,count,choices=21,1,1,{[15]=0,[33]=2,[98]=1}
    tick()
    assert(#seen==1 and seen[1][1]==21 and seen[1][2] and seen[1][3]==2 and seen[1][4]==1)
    assert(starts==1 and reads[1][1] and not reads[1][2] and reads[1][3]==2)
    local stop=api.onGameLoaded(function() late=late+1 end)
    for i=1,3 do emit("OnSessionEnter") end
    tick() tick()
    assert(late==1 and #seen==1 and starts==1)
    stop()
    -- The game-scoped thread must be discarded even if the hidden world stays readable.
    assert(ext.game.thread(function()
        stopped=stopped+1
        coroutine.yield()
        stopped=stopped+1
    end))
    assert(stopped==1)
    emit("OnLeaveUIState",63) emit("OnLeaveUIState",171) emit("OnLeaveUIState",170)
    tick()
    assert(ends==1 and session==0 and not ext.game.isRunning())
    assert(not ext.game.thread(function() error("thread should not start") end))
    emit("OnLeaveUIState",60)
    tick()
    assert(starts==2 and reads[2][2] and not reads[2][1] and #seen==1)
    assert(session==2 and stopped==1 and reads[2][3]==2 and #seen==1)
    -- Same named onStart replaces its handler, without replaying this entry.
    assert(ext.game.onStart("resume-proof",function(e)
        if e.Resumed then resumed=resumed+1 end
    end))
    assert(ext.game.onStart("resume-proof",function(e)
        if e.Resumed then resumed=resumed+10 end
    end))
    tick()
    assert(resumed==1 and stopped==1)
    generation=nil
    tick()
    assert(not saved.get("Mod1") and not api.current())
    generation,fresh,count,choices=25,0,2,{[15]=0}
    tick()
    assert(#seen==2 and seen[2][1]==25 and not seen[2][2] and seen[2][3]==nil and seen[2][4]==nil)
    assert(starts==3 and ends==2 and late==1 and api.get("StartCredits")==0)
    generation,fresh,count,choices=29,0,3,{[33]=2,[98]=1}
    tick()
    assert(not saved.get("Mod1") and #seen==3 and seen[3][3]==2 and seen[3][4]==1)
    assert(starts==4 and ends==3 and reads[4][3]==2 and #errors==0, table.concat(errors, '\n'))
    for i=1,66 do
        choices[32+i]=i-1
        assert(api.get("Mod"..i)==i-1)
    end
    for _,v in ipairs({-1,32768,1.5,"0",false}) do choices[33]=v assert(api.get("Mod1")==nil) end
    for _,name in ipairs({"Mod0","Mod67","mod1","Mod01","DifficultyPreset","ThirdParty"}) do
        assert(api.get(name)==nil)
    end
    choices[33]=32767
    assert(api.get("Mod1")==32767)
    -- The two providers have separate readiness signals and counters.
    -- A load seen by LuaExtension first must not reuse an old selection.
    count,generation=4,nil
    tick()
    assert(starts==5 and reads[5][3]==nil and #seen==3)
    generation,choices=31,{[33]=0,[98]=1}
    tick()
    assert(starts==5 and #seen==4 and seen[4][3]==0)
    generation,choices=32,{[33]=1,[98]=0}
    tick()
    assert(starts==5 and #seen==5 and seen[5][3]==1 and seen[5][4]==0)
    count=5
    tick()
    assert(starts==6 and reads[6][3]==1 and #seen==5)
    -- Direct leave and Continue, then direct leave and a new load without Continue.
    emit("OnLeaveUIState",63) emit("OnLeaveUIState",170)
    tick()
    assert(ends==6 and session==0 and not ext.game.isRunning())
    emit("OnLeaveUIState",60)
    tick()
    assert(resumed==11 and starts==7 and session==7 and #seen==5 and reads[7][2])
    emit("OnLeaveUIState",63) emit("OnLeaveUIState",170)
    count,generation,fresh,choices=6,40,0,{[33]=0,[98]=1}
    tick()
    assert(ends==7 and starts==8 and session==8 and not reads[8][2])
    assert(#seen==6 and seen[6][3]==0 and seen[6][4]==1 and resumed==11)
    assert(stopped==1)
    -- Errors and accidental suspension must not block other listeners.
    api.onGameLoaded(function() error("bad listener") end)
    api.onGameLoaded(function() coroutine.yield() end)
    api.onGameLoaded(function() late=late+1 end)
    tick() tick()
    assert(#errors==2 and errors[1]:find("bad listener",1,true) and errors[2]:find("must not yield",1,true))
    assert(late==2 and #seen==6)
    print("PASS LuaExtension v"..ext.version.." and difficulty.lua, reverse="..tostring(reverse))
end
test(false)
test(true)
