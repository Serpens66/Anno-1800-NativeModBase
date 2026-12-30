-- LuaTools Ultra Native: who is which computer, execute functions on chosen computers and save data in the savegame.
-- For mods that use the Lua Extension. Independent of shared_LuaTools_Ultra_Serp: other names, other files, no triggers,
-- no GUIDs, no helper session, no helper names of participants and no waiting at the start of a multiplayer game.
-- What is different from the version without extension is listed in README.md of shared_LuaLight_Native.

-- usage:
-- if g_LTU_Native_Serp==nil then
  -- console.startScript("data/scripts_serp/native/ultratools.lua")
-- end
-- Everything is ready directly after that line. Includes the light and medium tools.

if g_LTU_Native_Serp~=nil then return end -- keep callbacks if a mod starts the script again

local ModID = "shared_LuaTools_Ultra_Native_Serp"

if g_LTM_Native_Serp==nil then
  console.startScript("data/scripts_serp/native/mediumtools.lua")
end
local LTL = g_LTL_Native_Serp
local LTM = g_LTM_Native_Serp
local ext = g_LuaExt_Serp

-- ###################################################################################################
-- Peers. All fields are always up to date
-- ###################################################################################################

local PeerToPID = {}
for peerint=0,15 do
  PeerToPID[peerint] = peerint%4
end

-- connected computers, sorted by number. So the first one is the same on all computers
local function Peers(PID)
  local result = {}
  for _,peer in ipairs(ext.mp.peers() or {}) do
    if PID==nil or peer.Participant==PID then
      table.insert(result,peer)
    end
  end
  return result
end
local function LocalPID()
  return ts.Participants.GetGetCurrentParticipantID()
end
local function names(peers)
  local result = {}
  for _,peer in ipairs(peers) do
    result[peer.Peer] = peer.Name or ""
  end
  return result
end
-- AI players take a place in the lobby too, GetUsername returns their name for it
local AINames
local function IsAIName(name)
  if AINames==nil then
    AINames = {}
    for key,participant in pairs(LTL.PIDs) do
      if string.sub(key,1,10)=="Second_ai_" then
        AINames[ts.GetAssetData(participant.GUID).Text] = true
      end
    end
  end
  return AINames[name]==true
end
local function EveractiveUsernames() -- everyone who ever took part in this game, without AI players
  local result = {}
  for peerint=0,15 do
    local username = ts.Online.GetUsername(peerint)
    if username~=nil and username~="" and not IsAIName(username) then
      result[peerint] = username
    end
  end
  return result
end
local function Inactive(PID)
  local active,result = names(Peers()),{}
  for peerint,username in pairs(EveractiveUsernames()) do
    if active[peerint]==nil and (PID==nil or PeerToPID[peerint]==PID) then
      result[peerint] = username
    end
  end
  return result
end

local PeersFields = {
  PID = LocalPID,
  PeerInt = function() return (ext.mp.localPeer()) end,
  Username = function() return names(Peers())[ext.mp.localPeer()] end,
  CoopFinished = function() return true end,
  FullFinished = function() return true end,
  ActivePeers = function() return names(Peers()) end, -- ActivePeers[PeerInt] = Username
  ActiveCoopPeers = function() return names(Peers(LocalPID())) end,
  InactivePeers = function() return Inactive() end,
  InactiveCoopPeers = function() return Inactive(LocalPID()) end,
  Everactive_Usernames = EveractiveUsernames,
}

local function GetCoopCount()
  return #Peers(LocalPID())
end
local function first_in_session(peers,checksession)
  for _,peer in ipairs(peers) do
    if ts.MetaGameManager.GetActiveSessionGUIDOfPeerInt(peer.Peer)==checksession then
      return peer.Peer
    end
  end
  return false
end
-- true only for the first active peer from the local coop team
local function AmIFirstActiveCoopPeer()
  local first = Peers(LocalPID())[1]
  return first~=nil and first.Peer==ext.mp.localPeer()
end
local function AmIFirstActivePeer()
  local first = Peers()[1]
  return first~=nil and first.Peer==ext.mp.localPeer()
end
-- these two return the number of the peer or false
local function IsAnyActiveCoopInSession(checksession)
  return first_in_session(Peers(LocalPID()),checksession)
end
local function IsAnyActiveInSession(checksession)
  return first_in_session(Peers(),checksession)
end
local function AmIFirstActiveCoopPeerInSession(checksession)
  return IsAnyActiveCoopInSession(checksession)==ext.mp.localPeer()
end
local function AmIFirstActivePeerInSession(checksession)
  return IsAnyActiveInSession(checksession)==ext.mp.localPeer()
end

-- ForPeers: nil or "Everyone", "FirstActivePeer", "FirstActiveCoopPeer", "Human0" to "Human3", "Human0_FirstPeer" to "Human3_FirstPeer"
 -- each optionally with "_Session_180023" at the end: only peers who are in this session,
  -- and with First: the first one of those who are in this session.
-- or a list of peer numbers
-- FirstActiveCoopPeer means one per coop team
-- returns true/false, or nil if ForPeers is invalid
local function AmIMeant(ForPeers)
  if ForPeers==nil then
    return true
  elseif type(ForPeers)=="table" then
    return LTL.table_contains_value(ForPeers,ext.mp.localPeer())~=false
  elseif type(ForPeers)~="string" then
    return nil
  end
  local who,SessionGuid = string.match(ForPeers,"^(.-)_Session_(%d+)$")
  who,SessionGuid = who or ForPeers,math.tointeger(tonumber(SessionGuid))
  local function in_session()
    return SessionGuid==nil or session.getSessionGUID()==SessionGuid
  end
  local function first(all)
    if SessionGuid~=nil then
      return (all and AmIFirstActivePeerInSession or AmIFirstActiveCoopPeerInSession)(SessionGuid)
    end
    return (all and AmIFirstActivePeer or AmIFirstActiveCoopPeer)()
  end
  local PID,firstpeer = string.match(who,"^Human([0-3])(.*)$")
  if who=="Everyone" then
    return in_session()
  elseif who=="FirstActivePeer" then
    return first(true)
  elseif who=="FirstActiveCoopPeer" then
    return first(false)
  elseif PID~=nil and firstpeer=="" then
    return LocalPID()==tonumber(PID) and in_session()
  elseif PID~=nil and firstpeer=="_FirstPeer" then
    return LocalPID()==tonumber(PID) and first(false)
  end
  return nil
end

local Pending,CallID = {},0
-- Executes a function on the chosen computers. All of them start it in the same tick, about one tick after the call.
-- The function needs g_LTM_Native_Serp.AllowForEveryone(funcname) on all computers.
-- Every call is executed: if a trigger starts your script on several computers, first check AmIFirstActiveCoopPeer.
-- Functions with Net at the end only for one peer (one of the First options), otherwise they are executed once per computer.
-- waitforfinish: only from within a thread, returns after the function was started everywhere
-- returns true if it was sent, or false and the reason
local function t_ExecuteFnWithArgsForPeers(funcname,waitforfinish,ForPeers,...)
  local reason
  if not LTM._IsAllowed(funcname) then
    reason = "the function was not allowed with AllowForEveryone"
  elseif AmIMeant(ForPeers)==nil then
    reason = "invalid ForPeers "..tostring(ForPeers)
  end
  CallID = CallID + 1
  local ID = CallID
  if reason==nil then
    local ok
    ok,reason = ext.mp.send(ModID.."_peers",{funcname,table.pack(...),ForPeers,ID})
    if ok then
      if waitforfinish then
        Pending[ID] = true
        for _=1,100 do -- never wait forever, eg. if the game ends
          if not Pending[ID] then
            break
          end
          coroutine.yield()
        end
        Pending[ID] = nil
      end
      return true
    end
  end
  LTL.modlog("t_ExecuteFnWithArgsForPeers "..tostring(funcname)..": "..tostring(reason),ModID)
  return false,reason
end
ext.mp.receiver(ModID.."_peers",function(data,info)
  if AmIMeant(data[3]) then
    LTM._RunAllowed(data[1],data[2])
  end
  if info.mine then
    Pending[data[4]] = nil
  end
end)

g_PeersInfo_Native_Serp = setmetatable({
  PeerToPID = PeerToPID,
  GetCoopCount = GetCoopCount,
  AmIFirstActiveCoopPeer = AmIFirstActiveCoopPeer,
  AmIFirstActiveCoopPeerInSession = AmIFirstActiveCoopPeerInSession,
  IsAnyActiveCoopInSession = IsAnyActiveCoopInSession,
  AmIFirstActivePeer = AmIFirstActivePeer,
  AmIFirstActivePeerInSession = AmIFirstActivePeerInSession,
  IsAnyActiveInSession = IsAnyActiveInSession,
  t_ExecuteFnWithArgsForPeers = t_ExecuteFnWithArgsForPeers,
},{__index=function(_,name)
  local field = PeersFields[name]
  return field and field()
end})

-- ###################################################################################################
-- Save g_LTM_Native_Serp.Shared_Cache in the savegame and share it between the computers
-- ###################################################################################################
-- Use g_LTM_Native_Serp.Shared_Cache[YourModID] = {...}, with numbers, text, true/false and tables of these.
-- It is loaded when the tools start and after every loaded savegame. Every 10 minutes and on SyncAndSaveSharedCache it is saved.
-- It reaches the savegame file when the player saves, so call SyncAndSaveSharedCache after important changes.
-- Entries are merged: removing one does not remove it from the savegame. If you need this, use g_LuaExt_Serp.save directly.

local LastSaved -- what this computer knows to be in the savegame

local function _LoadSharedCache()
  local saved,reason = ext.save.get(ModID)
  if saved==nil and reason~=nil then
    LTL.modlog("could not load Shared_Cache: "..tostring(reason),ModID)
  end
  LastSaved = saved
  LTM.Shared_Cache = LTL.MergeMapsDeep(LTM.Shared_Cache,saved or {})
end

-- sends the cache (or only the part of sModID) to all computers, they merge it into theirs.
-- true if it was sent, or false and the reason
local function send_cache(sModID,save)
  local Cache = LTM.Shared_Cache
  if sModID~=nil then
    Cache = {[sModID]=Cache[sModID]}
  end
  if next(Cache)==nil then
    return true
  end
  local ok,reason = ext.mp.send(ModID.."_cache",{Cache,save})
  if not ok then
    LTL.modlog("could not share Shared_Cache: "..tostring(reason),ModID)
    return false,reason
  end
  return true
end
local function SyncSharedCacheToEveryone(sModID)
  return send_cache(sModID,false)
end
local function SyncAndSaveSharedCache()
  if LastSaved~=nil and LTL.tables_equal(LastSaved,LTM.Shared_Cache) then
    return true -- nothing new
  end
  return send_cache(nil,true)
end
ext.mp.receiver(ModID.."_cache",function(data,info)
  if not info.mine then
    LTM.Shared_Cache = LTL.MergeMapsDeep(LTM.Shared_Cache,data[1])
  end
  if data[2] and info.mine then -- one computer writes, the extension sends it to the others
    local ok,reason = ext.save.set(ModID,LTM.Shared_Cache)
    if ok then
      LastSaved = LTL.deepcopy(LTM.Shared_Cache)
    else
      LTL.modlog("could not save Shared_Cache: "..tostring(reason),ModID)
    end
  end
end)

g_SaveLuaStuff_Native_Serp = {
  SyncAndSaveSharedCache = SyncAndSaveSharedCache,
  SyncSharedCacheToEveryone = SyncSharedCacheToEveryone,
  LoadingDone = true,
}

g_LTU_Native_Serp = {
  SaveLuaStuff = g_SaveLuaStuff_Native_Serp,
  PeersInfo = g_PeersInfo_Native_Serp,
}

local function start_autosave()
  LTL.start_thread("save Shared_Cache",ModID,function()
    while true do
      LTL.waitForTimeDelta(600000)
      SyncAndSaveSharedCache()
    end
  end)
end
LTM._LoadSharedCache = function() -- called by the medium tools after every loaded savegame, before the functions of the mods
  _LoadSharedCache()
  start_autosave()
end
if LTL.Available then
  LTM._LoadSharedCache()
end
