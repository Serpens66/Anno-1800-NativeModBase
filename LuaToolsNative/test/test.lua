-- Offline test: lua53 test/test.lua (from LuaToolsNative). The game and the extension are replaced by stand-ins.
-- Also checks that every function of the extension used here exists in the real library.
local real = io.open("../LuaExtension/lua/serp_luaext.lua","rb"):read("a")
local PATH = {light="shared_LuaLight_Native/data/scripts_serp/native/lighttools.lua",medium="shared_LuaMedium_Native/data/scripts_serp/native/mediumtools.lua",
  ultra="shared_LuaUltra_Native/data/scripts_serp/native/ultratools.lua"}
for _,p in pairs(PATH) do
  local src = io.open(p,"rb"):read("a")
  assert(not src:gsub("\r\n",""):find("[\r\n]"),p..": line ends")
  assert(not src:find("g_LTL_Serp") and not src:find("g_LTM_Serp") and not src:find("g_LTU_Serp") and not src:find("g_ObjectFinderSerp"),p)
  for call in src:gmatch("[^%w_]ext%.([%a_]+%.?[%a_]*)") do
    local last = call:match("[%a_]+$")
    assert(call:match("^event") or real:find("function ext."..call,1,true) or real:find("function "..call.."(",1,true)
      or call:match("^save%.") and real:find("\n        "..last.." = function(",1,true),"unknown: ext."..call)
  end
end
local realopen = io.open
local logtext = {}
io.open = function(p,m) if p:find("^logs/") then return {write=function(_,...) logtext[#logtext+1]=table.concat({...}) end,close=function() end} end return realopen(p,m) end
local function logged(s) for i=#logtext,1,-1 do if logtext[i]:find(s,1,true) then return true end end end

-- One simulated computer per environment
local clock = 0
local world = {objects={},cities={},saved=nil,peers={},names={}}
local queue = {}
local computers = {}
local function computer(peer)
  local G = setmetatable({},{__index=_G}) G._G = G
  local co,labels,receivers,profile = {}, {}, {}, {[123]="Challenger 6",[124]="Challenger 7"}
  local C = {G=G,peer=peer,session=180023,receivers=receivers,profile=profile,co=co}
  local function me() for _,p in ipairs(world.peers) do if p.Peer==peer then return p end end end
  G.system = {internal={coroutines=co},start=function(f,name) name=name or tostring(f) co[name]=coroutine.create(f) return co[name] end}
  G.event = {OnSessionEnter={}}
  G.print = function() end G.os = setmetatable({clock=function() return clock/1000 end},{__index=os})
  G.load = function(s,n,m,e) return load(s,n,m or "bt",e or G) end
  local function byoid(o) for _,x in ipairs(world.objects) do if x.OID==o then return x end end end
  G.session = {getSessionGUID=function() return C.session end,getObjectByID=function(o) o=math.tointeger(o) or o
      return {o=o,getName=function() return byoid(o) and "GameObject, oid "..tostring(o) or "Invalid" end,changeGUID=function(_,g) byoid(o).GUID=g end} end}
  G.game = {TextSourceManager={setDebugTextSource=function(s) C.text=s end},MetaGameManager={}}
  G.ts = {Participants={GetGetCurrentParticipantID=function() return me().Participant end,
      GetParticipant=function(p) return {Guid=p==17 and 5017 or p<4 and 41+p or 0,Profile=setmetatable({SetCompanyName=function(v) profile[p]=v end},{__index=function() return profile[p] end})} end},
    GetAssetData=function(g) return {Text="T"..g} end,GameClock=setmetatable({},{__index=function(_,k) return k=="CorporationTime" and clock or 0 end}),
    Online={GetUsername=function(p) return world.names[p] or "" end},
    MetaGameManager={GetActiveSessionGUIDOfPeerInt=function(p) return computers[p] and computers[p].session end},
    GetGameObject=function(o) return byoid(o) end}
  G.console = {startScript=function(p)
    if p=="data/scripts_serp/luaext.lua" then G.g_LuaExt_Serp=C.ext return end
    assert(loadfile(PATH[p:match("native/(%a+)tools")],"bt",G))() end}
  C.ext = {available=function() return true,true end,event={OnGameLoaded={}},
    inContext=function(_,f,...) return true,f(...) end,
    text={object=function(o) return "Obj("..o..")" end,exists=function(s) return byoid(math.tointeger(s:match("%((.-)%)")))~=nil end,
      value=function(s) if s:find("missing") then return nil,"no",2 end return 7 end,get=function() return "x" end,
      list=function(b,n) if b:find("Cargo") then return {{Guid=1010196,Value=5},{Guid=0}} end return n and {} or {11,22} end},
    objects={oidText=function(o) return ("%d"):format(o) end,sessions=function() return {{SessionID=2,SessionGUID=180023},{SessionID=3,SessionGUID=180025}} end,
      buffs=function() return {5,5,9} end,properties=function(o) return byoid(o) and {[367]=true} or nil end,
      setOwner=function(o,p) if o==4 then return nil,"only for ships" end C.ext.mp.send("own",{o,p}) return true end,
      list=function(f) local r={} for _,o in ipairs(world.objects) do
        local function has(l,v) if l==nil then return true end if type(l)~="table" then return l==v end for _,x in ipairs(l) do if x==v then return true end end end
        if o.SessionGUID==f.SessionGUID and has(f.GUID,o.GUID) and has(f.Owner,o.Owner) and (f.AreaID==nil or f.AreaID==o.AreaID) then r[#r+1]=o end end return r end},
    areas={list=function() return {{AreaID=8258,SessionID=2,SessionGUID=180023,IslandID=1,Owner=0,KontorOID=77},{AreaID=8322,SessionID=2,SessionGUID=180023,IslandID=2}} end},
    assets={properties=function(g) return g==5017 and {[C.G.g_LTL_Native_Serp.PropertiesStringToID.Trader]=true} or {} end},
    quests={list=function() return {{QuestID=3,State="Active"},{QuestID=4,State="Done"}} end},mods=function() return {{ModID="a"},{ModID="b"}} end,
    save={get=function() return world.saved and C.G.g_LTL_Native_Serp.deepcopy(world.saved) end,set=function(_,v) world.saved=C.G.g_LTL_Native_Serp.deepcopy(v) return true end},
    mp={localPeer=function() return peer end,peers=function() return world.peers end,receiver=function(n,f) receivers[n]=f end,
      send=function(n,d) queue[#queue+1]={n,d,peer,me().Participant} return true end}}
  receivers.own = function(d) byoid(d[1]).Owner=d[2] end
  computers[peer] = C
  return C
end
local function tick(n)
  for _=1,n or 1 do
    clock = clock + 100
    local q = queue queue = {}
    for _,m in ipairs(q) do for _,C in pairs(computers) do local f=C.receivers[m[1]] if f then f(m[2],{peer=m[3],participant=m[4],mine=C.peer==m[3]}) end end end
    for _,C in pairs(computers) do
      local names={} for k in pairs(C.co) do names[#names+1]=k end
      for _,k in ipairs(names) do local c=C.co[k] if c then local ok,e=coroutine.resume(c) if coroutine.status(c)=="dead" then C.co[k]=nil end end end
    end
  end
end
local function obj(oid,guid,owner,area,sid) world.objects[#world.objects+1]={OID=oid,GUID=guid,Owner=owner,AreaID=area,SessionID=sid,SessionGUID=sid==2 and 180023 or 180025,
  ObjectID=oid&0xFFFFFFFF,IslandID=area>>6&0x7F,AreaIndex=area>>13,x=1,z=2} end
obj(3,100440,0,2,2) obj(4,1010343,1,8258,2) obj(math.mininteger+9,500,8,8322,2) obj(5,100437,1,3,3) obj(6,42,1,2,2) obj(77,1010517,0,8258,2)
world.peers={{Peer=0,Participant=0,Name="A"},{Peer=1,Participant=1,Name="B"},{Peer=4,Participant=0,Name="C"}} world.names={[0]="A",[1]="B",[2]="T79",[4]="C",[8]="D"}
for _,p in ipairs(world.peers) do computer(p.Peer).G.console.startScript("data/scripts_serp/native/ultratools.lua") end
local C0,C1,C4 = computers[0],computers[1],computers[4]
local G=C0.G local LTL,LTM,LTU=G.g_LTL_Native_Serp,G.g_LTM_Native_Serp,G.g_LTU_Native_Serp
-- every table entry is defined, and starting twice keeps everything
for _,k in ipairs{"PIDs","ShipNameGUIDs","Languages","DiplomacyState","UITypeState","PropertiesStringToID","WasNewGameJustStarted","IsHuman","ToTextembed","waitForTimeDelta","DestroyGUIDByLocal","ChangeGUIStateIf"} do assert(LTL[k]~=nil,k) end
G.console.startScript("data/scripts_serp/native/ultratools.lua") assert(G.g_LTL_Native_Serp==LTL and G.g_LTU_Native_Serp==LTU)
-- light
local big=math.mininteger|9 assert(LTL.ToOID("9223372036854775817")==big and LTL.ToOID(tostring(big))==big and LTL.ToOID("x")==nil and LTL.ToOID(5.0)==5)
for _,o in ipairs{8589934647,big,8258<<32|77,math.mininteger|3<<50|8258<<32|1} do assert(LTL.OIDtableToOID(LTL.OIDToOIDtable(o))==o) end
assert(LTL.OIDtableToOID({ObjectID=77,AreaID={AreaIndex=1,IslandID=1,SessionID=2}})==8258<<32|77)
assert(LTL.get_OID(G.session.getObjectByID(3))==3)
local v=LTL.GetVectorGuidsFromSessionObject("[MetaObjects SessionGameObject(3) ItemContainer Cargo Count]") assert(v[0].Guid=="1010196" and v[0].Value==5 and v[1].Value==nil)
v=LTL.GetItemOrBuffEffectTargets(1) assert(v[1]==11 and v[2]==22)
assert(LTL.GetGameObjectPath(3,"GUID")==100440 and LTL.GetGameObjectPath(999,"GUID")==nil and LTL.GetGameObjectPath(0,"GUID")==nil)
assert(LTL.HasBuff(3,5)==2 and LTL.HasBuff(3,6)==false and LTL.HasWalking(3)==true and LTL.HasAttacker(3)==false and LTL.HasWalking(99)==nil)
assert(#LTL.GetActiveMods()==2 and LTL.GetActiveMods()[1]=="a" and #LTL.GetActiveQuestInstances()==1)
assert(LTL.DoForSessionGameObject("[missing]",true)==nil and LTL.DoForSessionGameObject("[x]",true)==7)
G.g_T={f=function(...) G.g_T.r={...} end,w=function(x) G.g_T.a=x G.coroutine.yield() G.g_T.b=x end,bad=function() error("boom") end}
tick(2) C0.profile[124]="os.exit()" C0.profile[123]="LTL|g_T.f|5|usetextembed|true|some text|nil|8" tick(2) assert(G.g_T.r[1]==5 and G.g_T.r[2]=="os.exit()" and G.g_T.r[3]==true and G.g_T.r[4]=="some text" and G.g_T.r[5]==nil and G.g_T.r[6]==8 and C0.profile[123]=="Challenger 6" and C0.profile[124]=="Challenger 7")
LTL.start_thread("bad","t",G.g_T.bad) tick() assert(logged("boom"))
LTL.run_now("x","t",G.g_T.w,1) assert(G.g_T.a==1 and not G.g_T.b) tick(2) assert(G.g_T.b==1)
-- medium
local F=LTM.ObjectFinder
assert(F.IsLoadedSessionByID(2)==180023 and F.IsLoadedSessionByID(4)==nil and F.GetAnyValidKontorOIDFrom(0)==77 and F.GetAnyValidKontorOIDFrom(1)==nil)
local r=F.GetAnyObjectsFromAnyone() assert(LTL.table_len(r)==6 and r[3].userdata and not r[5].userdata and r[math.mininteger+9].AreaOwner==nil and r[4].AreaOwner==0 and r[4].Kontor_OID==77)
r=F.GetAnyObjectsFromAnyone({FromSessionID=3}) assert(LTL.table_len(r)==1 and r[5])
r=F.GetAnyObjectsFromAnyone({ObjectFilter=function(OID,GUID) return {addthis=GUID==100440,done=GUID==100440} end}) assert(LTL.table_len(r)==1 and r[3])
r=F.GetAllLoadedSessionsParticipants({1,17}) assert(r[2][1].OID==6 and r[2][17]==nil and next(r[3])==nil)
r=F.GetFirst100LoadedSessionsGameObjects("First") assert(r[2][3] and r[2][6] and r[3]==nil and not r[2][77])
local n=0 F.AreasLooper(function(sg,p,a,s,i,ai,ao,k,g,o) n=n+1 assert(p==0 and k==77 and ai==1 and i==1 and g==1010517) end) assert(n==1)
assert(LTM.CoopCountRes.LocalCount==2 and LTM.CoopCountRes.TotalCount==3 and LTM.CoopCountRes.IsPIDActive[1] and not LTM.CoopCountRes.IsPIDActive[2] and LTM.CoopCountRes.Finished)
assert(LTM.ContinueCoopCalled()=="IsFirst" and C1.G.g_LTM_Native_Serp.ContinueCoopCalled()=="IsFirst" and C4.G.g_LTM_Native_Serp.ContinueCoopCalled()==false)
local ok,why LTL.start_thread("own","t",function() ok,why=LTM.t_ChangeOwnerOIDToPID(3,1) end) tick(5) assert(ok==true and world.objects[1].Owner==1,why)
LTL.start_thread("own","t",function() ok,why=LTM.t_ChangeOwnerOIDToPID(3,0) end) tick(2) assert(ok==false and why:find("local player"))
LTL.start_thread("own","t",function() ok,why=LTM.t_ChangeOwnerOIDToPID(3,17,true) end) tick(3) assert(ok==true and world.objects[1].GUID==102431,tostring(why))
LTL.start_thread("own","t",function() ok,why=LTM.t_ChangeOwnerOIDToPID(4,0,true) end) tick(2) assert(ok==false and why=="only for ships")
local order={} for i=1,3 do LTM.AddToQueue("q",function() coroutine.yield() order[#order+1]=i end) end tick(8) assert(#order==3 and order[1]==1 and order[3]==3)
n=0 local function inc() n=n+1 end LTM.CallFnBlocked(inc,"b",500) LTM.CallFnBlocked(inc,"b",500) assert(n==1) tick(12) LTM.CallFnBlocked(inc,"b",500) assert(n==2)
-- everyone
local hits={}
for p,C in pairs(computers) do C.G.g_E={f=function(...) hits[#hits+1]={p,...} end} end
assert(LTM.SimpleExecuteForEveryone(nil,"g_E.f",1)==false)
for _,C in pairs(computers) do C.G.g_LTM_Native_Serp.AllowForEveryone("g_E.f") end
C0.G.g_LTM_Native_Serp.SimpleExecuteForEveryone(0,"g_E.f",1,nil,"x") C4.G.g_LTM_Native_Serp.SimpleExecuteForEveryone(0,"g_E.f",1,nil,"x") C1.G.g_LTM_Native_Serp.SimpleExecuteForEveryone(0,"g_E.f",9)
tick(2) assert(#hits==3 and hits[1][2]==1 and hits[1][3]==nil and hits[1][4]=="x",#hits)
hits={} LTM.SimpleExecuteForEveryone(0,"g_E.f",2) LTM.SimpleExecuteForEveryone(0,"g_E.f",2) tick(2) assert(#hits==6) -- twice on purpose from one computer
-- ultra
local P=G.g_PeersInfo_Native_Serp
assert(P.PeerInt==0 and P.PID==0 and P.Username=="A" and P.GetCoopCount()==2 and P.ActiveCoopPeers[4]=="C" and not P.ActiveCoopPeers[1] and P.InactivePeers[8]=="D" and P.InactiveCoopPeers[8]=="D" and P.Everactive_Usernames[1]=="B" and P.Everactive_Usernames[2]==nil and P.InactivePeers[2]==nil)
assert(P.AmIFirstActiveCoopPeer() and P.AmIFirstActivePeer() and C1.G.g_PeersInfo_Native_Serp.AmIFirstActiveCoopPeer() and not C1.G.g_PeersInfo_Native_Serp.AmIFirstActivePeer() and not C4.G.g_PeersInfo_Native_Serp.AmIFirstActiveCoopPeer())
local function who(fp) hits={} assert(P.t_ExecuteFnWithArgsForPeers("g_E.f",false,fp,1)) tick(2) local t={} for _,h in ipairs(hits) do t[#t+1]=h[1] end table.sort(t) return table.concat(t,",") end
C0.session=180025
for fp,want in pairs{Everyone="0,1,4",FirstActivePeer="0",FirstActiveCoopPeer="0,1",Human0="0,4",Human0_FirstPeer="0",Human1_FirstPeer="1",Everyone_Session_180023="1,4",
  FirstActivePeer_Session_180023="1",Human0_Session_180023="4",Human0_FirstPeer_Session_180023="4",FirstActiveCoopPeer_Session_180023="1,4",Everyone_Session_1=""} do local got=who(fp) assert(got==want,fp..": "..got) end
assert(who(nil)=="0,1,4" and who({1,4})=="1,4")
assert(P.t_ExecuteFnWithArgsForPeers("g_E.f",false,"Nonsense")==false and P.t_ExecuteFnWithArgsForPeers("os.exit",false)==false)
C0.receivers["shared_LuaTools_Medium_Native_Serp_everyone"]({"os.exit",{n=0}},{peer=1,participant=1}) assert(logged("not allowed"))
local fin LTL.start_thread("w","t",function() P.t_ExecuteFnWithArgsForPeers("g_E.f",true,"Human1") fin=true end) tick() assert(not fin) tick(3) assert(fin)
-- shared cache
LTM.Shared_Cache.a={x=1,l={1,2}} C1.G.g_LTM_Native_Serp.Shared_Cache.b={y=true}
G.g_SaveLuaStuff_Native_Serp.SyncSharedCacheToEveryone("a") tick() assert(C1.G.g_LTM_Native_Serp.Shared_Cache.a.x==1 and world.saved==nil)
C1.G.g_SaveLuaStuff_Native_Serp.SyncAndSaveSharedCache() tick() assert(world.saved.a.l[2]==2 and world.saved.b.y and LTM.Shared_Cache.b.y)
local calls={} LTM.OnGameLoaded("m",function(new) calls[#calls+1]=tostring(new)..tostring(LTM.Shared_Cache.a and LTM.Shared_Cache.a.x) end) assert(#calls==1)
LTM.Shared_Cache.a.x=99 LTL.start_thread("old","t",function() while true do coroutine.yield() end end)
C0.ext.event.OnGameLoaded[1]({NewGame=false}) assert(calls[2]=="false1" and C0.co["t: old"]==nil and C0.co["shared_LuaTools_Light_Native_Serp: textembed check_nodouble_NoStopGameLeft"])
world.saved=nil C0.ext.event.OnGameLoaded[1]({NewGame=true}) assert(calls[3]=="truenil")
print("native tools ok")
