-- Run from EnumLab. All game methods and command files are simulated.
local ids={}
for line in io.lines('tools/quest_pack_guids.txt') do ids[#ids+1]=assert(tonumber(line)) end
local function check(n,mode)
    local dir=(arg[1] or "out/QuestPack14").."/"..(n==2 and "combo" or n).."/Serp_QuestPack14/data/scripts/serpquestpack14/"
    local request,log,job="1 start "..n,"",nil
    local stock,owner,capacity,unlocked=0,0,1000,false
    local asked={}
    local env=setmetatable({
        system={start=function(f) job=coroutine.create(f) end},
        io={open=function(name,mode)
            assert(name==(mode=="r" and "Serp_QuestPack14.txt" or "Serp_QuestPack14.log"))
            return {read=function() return request end, close=function() return true end,
                    write=function(_,...) log=log..table.concat({...}) return true end}
        end},
        g_NeeDifficulty={current=function()
            return {get=function(k) if owner==0 then return k=="Mod1" and 2 or 1 end end}
        end},
        ts={GetGameObject=function() return {GUID=101121,Owner=owner,SessionGuid=180023} end,
            Unlock={GetIsUnlocked=function() return unlocked end,SetUnlockNet=function() unlocked=true end},
            Economy={MetaStorage={GetStorageAmount=function() return stock end,
                GetStorageCapacity=function() return capacity end, AddAmount=function(_,d) stock=stock+d end}},
            Quests={StartQuestForCurrentPlayerNet=function(id) asked[#asked+1]=id end}}
    },{__index=_G})
    local function run(file) assert(loadfile(dir..file,"t",env))() end
    local function tick(cmd)
        if cmd then request=cmd end
        assert(coroutine.resume(job))
    end
    run("probe.lua")
    tick()
    owner=1
    tick("2 research")
    assert(not unlocked)
    owner=0
    tick("3 research")
    assert(unlocked)
    capacity=80
    tick("4 start "..n)
    capacity=1000
    tick("5 start 3")
    assert(#asked==0)
    if mode=="interrupt" then
        tick("6 batch 20")
        assert(#asked==1)
        owner=1
        tick()
        owner=0
        tick("7 batch 20")
        tick("8 batch 50")
        tick("9 start 111")
        assert(#asked==1)
        tick("10 stop")
        assert(coroutine.status(job)=="dead")
        print("PASS interrupted batch blocked")
        return
    elseif mode=="staged" then
        tick("6 batch 50")
        assert(#asked==0)
        tick("7 batch 20")
        for _=1,20 do tick() end
        tick("8 batch 20")
        tick("9 start 111")
        assert(#asked==20)
        tick("10 batch 50")
        for _=1,30 do tick() end
        assert(#asked==50)
        tick("11 batch 111")
        for _=1,61 do tick() end
        tick("12 batch 111")
    else
        tick("6 start "..n)
        for _=1,n do tick() end
        tick("7 start "..n)
    end
    assert(#asked==n)
    for i,id in ipairs(asked) do
        local slot=(n==2 and i==2) and 111 or i
        assert(id==ids[slot])
        for _,kind in ipairs({"Start","Active","Succeeded","Failed","Aborted","End","Discarded","Declined"}) do
            run("q"..slot.."_"..kind:lower()..".lua")
            assert(log:sub(-#("event "..slot.." "..kind.."\n"))=="event "..slot.." "..kind.."\n")
        end
    end
    tick("13 step")
    assert(stock==75)
    tick("14 finish 1")
    assert(stock==100)
    tick("15 finish "..n)
    assert(stock==(n==2 and 650 or 95+5*n))
    tick("16 stop")
    assert(coroutine.status(job)=="dead")
    print("PASS",n,mode,"commands, stale and duplicate guards, stock and event scripts")
end
for _,n in ipairs({2,20,50,111}) do check(n,"direct") end
check(111,"staged")
check(111,"interrupt")
