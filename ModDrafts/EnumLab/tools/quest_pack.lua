-- Only for disposable Old World tests. No game command at load.
local slots,first={@SLOTS@},@FIRST@
local generation=(g_SerpQuestPack14 or 0)+1
g_SerpQuestPack14=generation
local function read()
    local f=io.open("Serp_QuestPack14.txt","r")
    if not f then return 0 end
    local text=f:read(80) or ""
    f:close()
    local n,cmd,arg=text:match("^%s*(%d+)%s+([a-z]+)%s*(%d*)%s*$")
    return tonumber(n) or 0,cmd,tonumber(arg)
end
local seq=read()
local function note(...)
    local f=assert(io.open("Serp_QuestPack14.log","a"))
    f:write(generation," ",seq)
    for i=1,select("#",...) do f:write(" ",tostring((select(i,...)))) end
    f:write("\n")
    f:close()
end
local function known()
    if #slots==2 then
        local game=g_NeeDifficulty and g_NeeDifficulty.current()
        return game and game.get("Mod1")==2 and game.get("Mod66")==1
    end
    return ts.GetGameObject(8589934624).GUID==101121
       and ts.GetGameObject(8589934624).Owner==0
       and ts.GetGameObject(8589934624).SessionGuid==180023
end
local function amount() return ts.Economy.MetaStorage.GetStorageAmount(119392) end
local function goal(i) return 95+5*assert(slots[i],"outside pack") end
local started=false
local requested=0
local function execute(cmd,i)
    if cmd=="report" then
        note("status",#slots,known(),amount(),ts.Economy.MetaStorage.GetStorageCapacity(119392),
             ts.Unlock.GetIsUnlocked(120244),ts.Unlock.GetIsUnlocked(119392))
        return
    end
    assert(known(),"unexpected fixture")
    if cmd=="research" then
        assert(not started)
        for _,id in ipairs({120244,119392}) do
            if ts.Unlock.GetIsUnlocked(id)==false then ts.Unlock.SetUnlockNet(id) end
        end
        return
    end
    assert(ts.Unlock.GetIsUnlocked(120244) and ts.Unlock.GetIsUnlocked(119392),"research locked")
    assert(ts.Economy.MetaStorage.GetStorageCapacity(119392)>=goal(#slots),"capacity")
    if cmd=="start" or cmd=="batch" then
        local nextCount=({[0]=20,[20]=50,[50]=111})[requested]
        local staged=cmd=="batch" and #slots==111 and nextCount and i==nextCount
        assert((staged or (cmd=="start" and not started and i==#slots)) and amount()<goal(1),
               "wrong count, duplicate, or stock too high")
        started=true
        local begin=requested+1
        -- A partial batch must block retries and later batches until reload.
        requested=-1
        for index=begin,i do
            local slot=slots[index]
            assert(generation==g_SerpQuestPack14 and known(),"world changed")
            ts.Quests.StartQuestForCurrentPlayerNet(first+slot-1)
            note("request",slot)
            coroutine.yield()
        end
        requested=i
        note("requested",i)
        return
    end
    assert(cmd=="step" or cmd=="finish","unknown command")
    local target=cmd=="step" and 75 or goal(i)
    local before=amount()
    assert(before>=0 and before<target,"target already reached")
    ts.Economy.MetaStorage.AddAmount(119392,math.ceil(target-before))
    note("target",target)
end
system.start(function()
    note("ready",#slots)
    while generation==g_SerpQuestPack14 do
        local n,cmd,arg=read()
        if n>seq then
            seq=n
            if cmd=="stop" then note("stop") return end
            local ok,why=pcall(execute,cmd,arg)
            note(ok and "sent" or "error",cmd,why)
        end
        coroutine.yield()
    end
end,"Serp_QuestPack14_"..generation)
