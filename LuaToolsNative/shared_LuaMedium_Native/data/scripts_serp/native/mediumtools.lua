-- LuaTools Medium Native: object finder, coop count, owner change and "savegame loaded" for mods that use the Lua Extension.
-- Independent of shared_LuaTools_Medium_Serp: other names, other files, no triggers, no GUIDs, no helper names of participants.
-- What is different from the version without extension is listed in README.md of shared_LuaLight_Native.

-- usage:
-- if g_LTM_Native_Serp==nil then
  -- console.startScript("data/scripts_serp/native/mediumtools.lua")
-- end
-- Everything is ready directly after that line, there is nothing to wait for. Includes the light tools.

if g_LTM_Native_Serp~=nil then return end -- keep callbacks if a mod starts the script again

local ModID = "shared_LuaTools_Medium_Native_Serp"

if g_LTL_Native_Serp==nil then
  console.startScript("data/scripts_serp/native/lighttools.lua")
end
local LTL = g_LTL_Native_Serp
local ext = g_LuaExt_Serp

-- list or {} and the reason in the log
local function list_of(where,value,reason)
  if value==nil then
    LTL.modlog(where..": "..tostring(reason),ModID)
    return {}
  end
  return value
end

-- ###################################################################################################
-- Blockers and queues
-- ###################################################################################################

local Fn_Blocker = {}
-- calls the function fn and ignores further calls with the same blocknameadd for blocktime milliseconds
local function CallFnBlocked(fn,blocknameadd,blocktime,...)
  local blockername = "Fn_Blocker_"..tostring(blocknameadd or "")
  if Fn_Blocker[blockername] then
    return
  end
  Fn_Blocker[blockername] = true
  LTL.start_thread(blockername,ModID,function()
    LTL.waitForTimeDelta(blocktime or 1000)
    Fn_Blocker[blockername] = nil
  end)
  return fn(...)
end
-- the same with the name of a global function, eg. "g_MyMod_Serp.MyFunction"
local function CallGlobalFnBlocked(fn_name,blocknameadd,blocktime,...)
  return CallFnBlocked(LTL.myeval(fn_name),fn_name..tostring(blocknameadd or ""),blocktime,...)
end

local ThreadQueue = {}
-- executes the functions with the same ID one after the other in a thread, also if they wait
local function AddToQueue(ID,fn,...)
  local queue = ThreadQueue[ID]
  if queue~=nil then -- already running
    table.insert(queue,{fn=fn,args=table.pack(...)})
    return
  end
  queue = {{fn=fn,args=table.pack(...)}}
  ThreadQueue[ID] = queue
  LTL.start_thread("AddToQueue "..tostring(ID),ModID,function()
    local task = table.remove(queue,1)
    while task~=nil do
      xpcall(task.fn,LTL.log_error,table.unpack(task.args,1,task.args.n))
      task = table.remove(queue,1)
    end
    ThreadQueue[ID] = nil
  end)
end

-- ###################################################################################################
-- Savegame loaded
-- ###################################################################################################

local GameLoadedFns = {}
-- Calls fn(NewGame) now and again after every loaded savegame. Do the setup of your mod in there.
-- The first call is needed, because the script starts with the first savegame, too late for its event.
-- Threads started with g_LTL_Native_Serp.start_thread and g_LTM_Native_Serp.Shared_Cache belong to one savegame: they are gone then.
local function OnGameLoaded(sModID,fn)
  if GameLoadedFns[sModID]==nil then
    table.insert(GameLoadedFns,sModID)
  end
  GameLoadedFns[sModID] = fn
  xpcall(fn,LTL.log_error,LTL.WasNewGameJustStarted())
end
local function _GameLoaded(info)
  LTL.StopAllThreads()
  Fn_Blocker,ThreadQueue = {},{}
  g_LTM_Native_Serp.Shared_Cache = {}
  if g_LTM_Native_Serp._LoadSharedCache~=nil then -- set by the ultra tools
    xpcall(g_LTM_Native_Serp._LoadSharedCache,LTL.log_error)
  end
  for _,sModID in ipairs(GameLoadedFns) do -- in the order they were added, so it is the same on all computers
    xpcall(GameLoadedFns[sModID],LTL.log_error,info.NewGame)
  end
end

-- ###################################################################################################
-- Coop count. Always up to date, nothing has to be counted first
-- ###################################################################################################

local function CountPerPID()
  local count = {[0]=0,[1]=0,[2]=0,[3]=0}
  for _,peer in ipairs(list_of("CoopCount",ext.mp.peers())) do
    count[peer.Participant] = count[peer.Participant] + 1
  end
  return count
end
local CoopCountFields = {
  CountPerPID = CountPerPID, -- active peers per human participant
  LocalCount = function() -- amount of active coop peers in my coop team, including me
    return CountPerPID()[ts.Participants.GetGetCurrentParticipantID()] or 0
  end,
  TotalCount = function() -- total amount of all active peers
    local count = CountPerPID()
    return count[0]+count[1]+count[2]+count[3]
  end,
  IsPIDActive = function()
    local active = {}
    for PID,count in pairs(CountPerPID()) do
      active[PID] = count>0
    end
    return active
  end,
  Finished = function() return true end,
}
-- For code that runs on every coop peer: splits a chance, so that it happens in total with this chance for the coop team.
-- (Better roll once and send the result: info.random in a receiver of g_LuaExt_Serp.mp)
local function ContinueWithTotalChanceCoop(totalchance)
  if totalchance<=0 then
    return false
  elseif totalchance>=1 then
    return true
  end
  return math.random() < 1 - (1 - totalchance)^(1/math.max(1,g_CoopCountRes_Native_Serp.LocalCount))
end
g_CoopCountRes_Native_Serp = setmetatable({ContinueWithTotalChanceCoop=ContinueWithTotalChanceCoop},{__index=function(_,name)
  local field = CoopCountFields[name]
  return field and field()
end})

-- "IsFirst" on exactly one computer of every coop team, false on the others.
-- For code that a trigger starts on all of them, but which should do something only once.
local function ContinueCoopCalled()
  local PID,Peer = ts.Participants.GetGetCurrentParticipantID(),ext.mp.localPeer()
  for _,peer in ipairs(list_of("ContinueCoopCalled",ext.mp.peers())) do -- sorted by Peer
    if peer.Participant==PID then
      return peer.Peer==Peer and "IsFirst"
    end
  end
  return false
end

-- ###################################################################################################
-- Object finder. Knows all objects of all owners in all loaded sessions
-- ###################################################################################################

-- {[SessionID] = SessionGUID}
local function GetLoadedSessions(FromSessionID,ToSessionID)
  local Sessions = {}
  for _,info in ipairs(list_of("GetLoadedSessions",ext.objects.sessions())) do
    if info.SessionID>=(FromSessionID or 0) and info.SessionID<=(ToSessionID or 63) then
      Sessions[info.SessionID] = info.SessionGUID
    end
  end
  return Sessions
end
-- returns the SessionGUID, or nil if no such session is loaded
local function IsLoadedSessionByID(SessionID)
  return GetLoadedSessions(SessionID,SessionID)[SessionID]
end

local function GetAnyValidKontorOIDFrom(PID)
  for _,area in ipairs(list_of("GetAnyValidKontorOIDFrom",ext.areas.list())) do
    if area.Owner==PID and area.KontorOID~=nil then
      return area.KontorOID
    end
  end
end

-- Objects that belong to no island, for the sessions wanted: sSessionGuid nil for all, "First" for the first one with a match
 -- (a normal game also loads a session without objects: 180039)
local function WaterObjects(filter,sSessionGuid,sSessionID,addobject)
  local results = {}
  for SessionID,SessionGuid in LTL.pairsByKeys(GetLoadedSessions(sSessionID,sSessionID)) do
    if sSessionGuid==nil or sSessionGuid=="First" or sSessionGuid==SessionGuid then
      results[SessionID] = {}
      filter.SessionGUID,filter.AreaID = SessionGuid,SessionID -- the area of the water has the number of the session
      for _,o in ipairs(list_of("WaterObjects",ext.objects.list(filter))) do
        addobject(results[SessionID],{OID=o.OID,PID=o.Owner,GUID=o.GUID,SessionGuid=SessionGuid,ObjectID=o.ObjectID,AreaID=o.AreaID,SessionID=SessionID})
      end
      if sSessionGuid=="First" and next(results[SessionID])~=nil then
        break
      end
    end
  end
  return results
end
-- [SessionID][OID] = {OID,PID,GUID,SessionGuid,ObjectID,AreaID,SessionID}
local function GetFirst100LoadedSessionsGameObjects(sSessionGuid,sSessionID)
  return WaterObjects({},sSessionGuid,sSessionID,function(result,o)
    if o.ObjectID<=100 then
      result[o.OID] = o
    end
  end)
end
-- [SessionID][PID] = same fields. The objects of the participants themselves, eg. for Diplomacy or Trader
local function GetAllLoadedSessionsParticipants(PIDs,sSessionGuid,sSessionID)
  local GUIDs,wanted = {},{}
  for _,PID in ipairs(PIDs) do
    local GUID = ts.Participants.GetParticipant(PID).Guid
    if GUID~=nil and GUID~=0 then
      table.insert(GUIDs,GUID)
      wanted[PID] = GUID
    end
  end
  if #GUIDs==0 then
    return {}
  end
  return WaterObjects({GUID=GUIDs},sSessionGuid,sSessionID,function(result,o)
    if wanted[o.PID]==o.GUID then
      result[o.PID] = o
    end
  end)
end

-- Searches objects. All arguments are optional:
-- ObjectFilter(OID,GUID,userdata,SessionGuid,ParticipantID,AreaID,SessionID,IslandID,AreaIndex,ObjectID,AreaOwner,Kontor_OID)
 -- returns {addthis=bool,done=bool,next_AreaID=bool,next_SessionID=bool}. Without ObjectFilter every object is added.
-- SessionFilter(SessionID,SessionGUID) returns true to search in this session
-- FromSessionID,ToSessionID,FromIslandID,ToIslandID,FromAreaIndex,ToAreaIndex,FromObjectID,ToObjectID
-- withyield=true to pause after 10000 objects, only within a thread
-- New: GUID and Owner, a number or a list. Use them whenever possible, this is much faster than ObjectFilter.
-- New: nouserdata=true if you dont need userdata. It is only available in the current session anyway.
-- Unsettled islands and preplaced objects are included, for these AreaOwner is nil and OID is negative.
local function GetAnyObjectsFromAnyone(myargs)
  local a = myargs or {}
  local Objects,Areas = {},{}
  for _,area in ipairs(list_of("GetAnyObjectsFromAnyone",ext.areas.list())) do
    Areas[area.AreaID] = area
  end
  local ShownSession = session.getSessionGUID()
  local count = 0
  local function inside(value,from,to)
    return (from==nil or value>=from) and (to==nil or value<=to)
  end
  for SessionID,SessionGuid in LTL.pairsByKeys(GetLoadedSessions(a.FromSessionID,a.ToSessionID)) do
    if type(a.SessionFilter)~="function" or a.SessionFilter(SessionID,SessionGuid) then
      local skip_AreaID
      for _,o in ipairs(list_of("GetAnyObjectsFromAnyone",ext.objects.list({SessionGUID=SessionGuid,GUID=a.GUID,Owner=a.Owner}))) do
        if o.AreaID~=skip_AreaID and inside(o.IslandID,a.FromIslandID,a.ToIslandID)
         and inside(o.AreaIndex,a.FromAreaIndex,a.ToAreaIndex) and inside(o.ObjectID,a.FromObjectID,a.ToObjectID) then
          count = count + 1
          if a.withyield and count%10000==0 then
            coroutine.yield()
          end
          local area = Areas[o.AreaID] or {}
          local userdata
          if not a.nouserdata and ShownSession==SessionGuid then
            userdata = LTL.IsUserdataValid(session.getObjectByID(o.OID>0 and o.OID or ext.objects.oidText(o.OID)))
          end
          local result = {addthis=true}
          if type(a.ObjectFilter)=="function" then
            result = a.ObjectFilter(o.OID,o.GUID,userdata,SessionGuid,o.Owner,o.AreaID,SessionID,o.IslandID,o.AreaIndex,o.ObjectID,area.Owner,area.KontorOID)
          end
          if type(result)=="table" then
            if result.addthis then
              Objects[o.OID] = {GUID=o.GUID,ParticipantID=o.Owner,userdata=userdata,SessionGuid=SessionGuid,SessionID=SessionID,IslandID=o.IslandID,
                AreaIndex=o.AreaIndex,ObjectID=o.ObjectID,AreaID=o.AreaID,AreaOwner=area.Owner,Kontor_OID=area.KontorOID,x=o.x,z=o.z}
            end
            if result.done then
              return Objects
            elseif result.next_SessionID then
              break
            elseif result.next_AreaID then
              skip_AreaID = o.AreaID -- the list is sorted by area
            end
          end
        end
      end
    end
  end
  return Objects
end

-- Calls executionfunc for every settled area (island), return true in there to stop.
-- executionfunc(SessionGuid,ParticipantID,AreaID,SessionID,IslandID,AreaIndex,AreaOwner,Kontor_OID,GUID,OID), GUID and OID are the Kontor
-- SessionGUID: nil for the current session, "all" for all loaded sessions
local function AreasLooper(executionfunc,SessionGUID)
  SessionGUID = SessionGUID or session.getSessionGUID()
  for _,area in ipairs(list_of("AreasLooper",ext.areas.list())) do
    if area.Owner~=nil and area.KontorOID~=nil and (SessionGUID=="all" or area.SessionGUID==SessionGUID) then
      if executionfunc(area.SessionGUID,area.Owner,area.AreaID,area.SessionID,area.IslandID,area.AreaID>>13,area.Owner,area.KontorOID,
        LTL.GetGameObjectPath(area.KontorOID,"GUID"),area.KontorOID) then
        return
      end
    end
  end
end

g_ObjectFinder_Native_Serp = {
  IsLoadedSessionByID = IsLoadedSessionByID,
  GetLoadedSessions = GetLoadedSessions,
  GetAnyObjectsFromAnyone = GetAnyObjectsFromAnyone,
  AreasLooper = AreasLooper,
  GetAnyValidKontorOIDFrom = GetAnyValidKontorOIDFrom,
  GetFirst100LoadedSessionsGameObjects = GetFirst100LoadedSessionsGameObjects,
  GetAllLoadedSessionsParticipants = GetAllLoadedSessionsParticipants,
}

-- ###################################################################################################
-- Change the owner of ships
-- ###################################################################################################

-- PID_OID is not needed anymore, the asset of the participant tells it
local function IsThirdPartyTrader(PID)
  local GUID = PID~=nil and ts.Participants.GetParticipant(PID).Guid
  if not GUID or GUID==0 then
    return nil
  end
  return (ext.assets.properties(GUID) or {})[LTL.PropertiesStringToID.Trader]==true
end

-- Add your function with ModID as key. Only called on the computer that called t_ChangeOwnerOIDToPID.
-- To get notified about every owner change on all computers use g_LuaExt_Serp.event.OnObjectOwnerChanged
local EventOnObjectOwnerChanged = {}
local function _OnObjectOwnerChanged(...)
  for _,fn in LTL.pairsByKeys(EventOnObjectOwnerChanged) do
    xpcall(fn,LTL.log_error,...)
  end
end

local function t_WaitFor(condition,ticks)
  for _=1,ticks do
    if condition() then
      return true
    end
    coroutine.yield()
  end
  return condition()
end

-- Traders let the ship leave the map after BuyNet, with a simple owner change it would stay forever.
-- BuyNet pays the owner, so this money is taken back.
local function t_GiveToTrader(OID,Owner,To_PID)
  local object = "[MetaObjects SessionGameObject("..ext.objects.oidText(OID)..") "
  if not ts.Participants.GetCheckDiplomacyStateTo(Owner,To_PID,LTL.DiplomacyState.TradeRights) then
    return false,"no trade rights with this trader"
  elseif not LTL.DoForSessionGameObject(object.."Sellable CanBeSoldToTrader]",true) then
    return false,"this object can not be sold"
  end
  local Prices = LTL.IsHuman(Owner) and LTL.GetVectorGuidsFromSessionObject(object.."Sellable SellPrice Costs Count]",{ProductGUID="integer",Amount="integer"}) or {}
  local Kontor_OID = GetAnyValidKontorOIDFrom(Owner)
  if next(Prices)~=nil and Kontor_OID==nil then
    return false,"the owner has no Kontor to take the money back from"
  end
  LTL.DoForSessionGameObject(object.."Sellable BuyNet("..tostring(To_PID)..")]")
  if not t_WaitFor(function() return LTL.GetGameObjectPath(OID,"Owner")~=Owner end,50) then
    return false,"the trader did not take it"
  end
  LTL.waitForTimeDelta(1000) -- wait for the money to reach the owner before taking it back
  for _,Price in pairs(Prices) do
    if Price.ProductGUID~=1010190 and Price.Amount~=nil and Price.Amount~=0 then -- 1010190 influence
      LTL.DoForSessionGameObject("[MetaObjects SessionGameObject("..ext.objects.oidText(Kontor_OID)..") Area Economy AddAmount("..Price.ProductGUID..","..-math.abs(Price.Amount)..")]")
    end
  end
  return true
end

-- Changes the owner of a ship, only call it from within a thread and only on one computer.
-- Works for all participants and in all loaded sessions, without trade rights and without money.
-- ignoreowner: also ships that do not belong to the local player
-- Pirates keep the ship and get their version of it, unless forbidpiratenewowner is set. Traders let it leave the map.
-- returns true, or false and the reason
local function t_ChangeOwnerOIDToPID(OID,To_PID,ignoreowner,forbidpiratenewowner,CallerModID)
  OID = LTL.ToOID(OID)
  local Local_PID = ts.Participants.GetGetCurrentParticipantID()
  To_PID = To_PID or Local_PID
  local GUID = LTL.GetGameObjectPath(OID,"GUID")
  local Owner = LTL.GetGameObjectPath(OID,"Owner")
  local Is_Pirate = To_PID==LTL.PIDs.Third_party_03_Pirate_Harlow.PID or To_PID==LTL.PIDs.Third_party_04_Pirate_LaFortune.PID
  local success,reason = false,nil
  if GUID==nil then
    reason = "the object does not exist"
  elseif not ignoreowner and Owner~=Local_PID then
    reason = "it does not belong to the local player"
  elseif Owner==To_PID then
    reason = "it already belongs to this participant"
  elseif IsThirdPartyTrader(To_PID) and not Is_Pirate then
    success,reason = t_GiveToTrader(OID,Owner,To_PID)
  else
    LTL.DoForSessionGameObject("[MetaObjects SessionGameObject("..ext.objects.oidText(OID)..") Walking DebugStop()]") -- revoke all current commands, especially traderoutes
    success,reason = ext.objects.setOwner(OID,To_PID)
    if success then
      success = t_WaitFor(function() return LTL.GetGameObjectPath(OID,"Owner")==To_PID end,50)
      reason = not success and "the owner did not change" or nil
    end
    local PirateGUID = g_LTM_Native_Serp._supportedShipsOwnerToPirate[GUID]
    if success and PirateGUID~=nil and Is_Pirate and not forbidpiratenewowner then
      local ok,why = ext.inContext({OID=OID},function() -- changeGUID sends itself to the others
        session.getObjectByID(ext.objects.oidText(OID)):changeGUID(PirateGUID)
      end)
      if not ok then
        LTL.modlog("t_ChangeOwnerOIDToPID: no pirate version: "..tostring(why),ModID)
      end
    end
  end
  success = success or false
  if not success then
    LTL.modlog("t_ChangeOwnerOIDToPID failed, OID "..tostring(OID).." GUID "..tostring(GUID).." To_PID "..tostring(To_PID)..": "..tostring(reason),ModID)
  end
  _OnObjectOwnerChanged(success,Local_PID,Owner,GUID,OID,To_PID,ignoreowner,forbidpiratenewowner,CallerModID)
  return success,reason
end

-- ###################################################################################################
-- Execute a function on all computers
-- ###################################################################################################

-- Only allowed functions can be started by another computer. Its name comes from outside, so it must never be executed as code.
local AllowedFns = {}
-- Call this on all computers when your script starts, eg. AllowForEveryone("g_MyMod_Serp.MyFunction")
local function AllowForEveryone(funcname)
  AllowedFns[funcname] = true
end
-- internal use! runs an allowed function now. Looks it up now, so it may be defined later than allowed
local function _RunAllowed(funcname,args)
  if not AllowedFns[funcname] then
    LTL.modlog("ERROR: function was not allowed with AllowForEveryone: "..tostring(funcname),ModID)
    return false
  end
  local func = LTL.myeval(funcname)
  if type(func)~="function" then
    LTL.modlog("ERROR: function does not exist: "..tostring(funcname),ModID)
    return false
  end
  LTL.run_now("everyone "..funcname,ModID,func,table.unpack(args,1,args.n))
  return true
end

local LastCalls = {}
-- Executes the function on all computers in the same tick. Arguments: numbers, text, true/false, nil and tables of these.
-- For scripts that a trigger starts: PID is the only participant that should call it. If several coop peers of this
 -- participant call the same with the same arguments within a second, it is executed only once.
-- Do not use functions with Net at the end in there, they would be executed once per computer.
-- returns true if it was sent, or false and the reason
local function SimpleExecuteForEveryone(PID,funcname,...)
  if PID~=nil and PID~=ts.Participants.GetGetCurrentParticipantID() then
    return false,"other participant"
  end
  local ok,reason = AllowedFns[funcname],"the function was not allowed with AllowForEveryone"
  if ok then
    ok,reason = ext.mp.send(ModID.."_everyone",{funcname,table.pack(...)})
  end
  if not ok then
    LTL.modlog("SimpleExecuteForEveryone "..tostring(funcname)..": "..tostring(reason),ModID)
    return false,reason
  end
  return true
end
ext.mp.receiver(ModID.."_everyone",function(data,info)
  local funcname,args = data[1],data[2]
  local now = ts.GameClock.CorporationTime
  for i=#LastCalls,1,-1 do
    local call = LastCalls[i]
    if now<call.time or now-call.time>1000 then
      table.remove(LastCalls,i)
    elseif call.peer~=info.peer and call.participant==info.participant and call.funcname==funcname and LTL.tables_equal(call.args,args) then
      return -- a coop partner already did it
    end
  end
  table.insert(LastCalls,{time=now,peer=info.peer,participant=info.participant,funcname=funcname,args=LTL.deepcopy(args)})
  _RunAllowed(funcname,args)
end)

-- ###################################################################################################

g_LTM_Native_Serp = {
  ObjectFinder = g_ObjectFinder_Native_Serp,
  CoopCountRes = g_CoopCountRes_Native_Serp,
  CallGlobalFnBlocked = CallGlobalFnBlocked,
  CallFnBlocked = CallFnBlocked,
  AddToQueue = AddToQueue,
  OnGameLoaded = OnGameLoaded,
  ContinueCoopCalled = ContinueCoopCalled,
  IsThirdPartyTrader = IsThirdPartyTrader,
  t_ChangeOwnerOIDToPID = t_ChangeOwnerOIDToPID,
  EventOnObjectOwnerChanged = EventOnObjectOwnerChanged, -- success,Local_PID,Owner,GUID,OID,To_PID,ignoreowner,forbidpiratenewowner,CallerModID
  AllowForEveryone = AllowForEveryone,
  SimpleExecuteForEveryone = SimpleExecuteForEveryone,
  _RunAllowed = _RunAllowed, -- internal use!
  _IsAllowed = function(funcname) return AllowedFns[funcname]==true end, -- internal use!
  _supportedShipsOwnerToPirate = {
    [102420]=102429,[102421]=102430,[102419]=102431,[102422]=102432,  -- vanilla sale pirate ships
    [100437]=102429,[100439]=102430,[100440]=102431,[100443]=102432, -- vanilla playerships (with pirate version)
  },
  Shared_Cache = {}, -- use your ModID as key. Saved and shared only by the ultra tools
}

if LTL.Available then
  table.insert(ext.event.OnGameLoaded,_GameLoaded)
end
