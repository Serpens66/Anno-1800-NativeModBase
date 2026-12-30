-- LuaTools Light Native: the light tools for mods that use the Lua Extension (Serp_LuaExtension).
-- Independent of shared_LuaTools_Light_Serp: other names, other files, no GUIDs. Both can be active at the same time.
-- What is different from the version without extension is listed in README.md.

-- usage:
-- if g_LTL_Native_Serp==nil then
  -- console.startScript("data/scripts_serp/native/lighttools.lua")
-- end
-- Everything is ready directly after that line, there is nothing to wait for.
-- Scroll to bottom for a list of functions you can use.

if g_LTL_Native_Serp~=nil then return end -- keep threads and callbacks if a mod starts the script again

local ModID = "shared_LuaTools_Light_Native_Serp"

if g_LuaExt_Serp==nil then
  console.startScript("data/scripts_serp/luaext.lua")
end
local ext = g_LuaExt_Serp

-- #########################################################################################
-- General Lua helper functions
-- #########################################################################################

local sort, rep, concat = table.sort, string.rep, table.concat

-- invalid signs/zeichen in strings (to save it into nameable): " \ , [ ] and () if both used. and better do not use - because it might hurt gsub?
local function replace_chars_for_Name(str) -- string should not contain these characters
  str = tostring(str)
  -- str = str:gsub("%,", "-")
  str = str:gsub("%,", "") -- removing , might fit better
  str = str:gsub("%=", "-")
  str = str:gsub("%[", "*")
  str = str:gsub("%]", "*")
  str = str:gsub("%{", "*")
  str = str:gsub("%}", "*")
  str = str:gsub("%(", "*")
  str = str:gsub("%)", "*") -- as soon as this bracket closes, the rest is not shown anymore for whatever reason
  str = str:gsub("%\\", "/")
  return str
end

-- source: https://stackoverflow.com/questions/65482605/how-to-print-all-values-in-a-lua-table
local sort, rep, concat = table.sort, string.rep, table.concat
local function TableToFormattedString(var, sorted, indent)
    if type (var) == 'string' then
        return "'" .. var .. "'"
    elseif type (var) == 'table' then
        local keys = {}
        for key, _ in pairs (var) do
            keys[#keys + 1] = key
        end
        if sorted then
            sort (keys, function (a, b)
                if type (a) == type (b) and (type (a) == 'number' or type (a) == 'string') then
                    return a < b
                elseif type (a) == 'number' and type (b) ~= 'number' then
                    return true
                else
                    return false
                end
            end)
        end
        local strings = {}
        local indent = indent or 0
        for _, key in ipairs (keys) do
            strings [#strings + 1]
                = rep ('\t', indent + 1)
               .. TableToFormattedString(key, sorted, indent + 1)
               .. ' = '
               .. TableToFormattedString(var [key], sorted, indent + 1)
        end
        return 'table (\n' .. concat (strings, '\n') .. '\n' .. rep ('\t', indent) .. ')'
    else
        return tostring (var)
    end
end

local function deepcopy(orig, copies)
  copies = copies or {}
  local orig_type = type(orig)
  local copy
  if orig_type == 'table' then
      if copies[orig] then
          copy = copies[orig]
      else
          copy = {}
          copies[orig] = copy
          for orig_key, orig_value in next, orig, nil do
              copy[deepcopy(orig_key, copies)] = deepcopy(orig_value, copies)
          end
          setmetatable(copy, deepcopy(getmetatable(orig), copies))
      end
  else -- number, string, boolean, etc
      copy = orig
  end
  return copy
end

local function table_len(t)
  local c = 0
  for k,v in pairs(t) do
    c = c + 1
  end
  return c
end
-- returns the first key from table with value x
local function table_contains_value(tbl, x)
  for k,v in pairs(tbl) do
    if v == x then 
      return k -- also 0 is considered true in lua. and false/nil wont be used as key for sure. so its fine to return k here
    end
  end
  return false
end

-- special cases not all split functions on the net can handle: seperator = "." and seperator = "Session" in Human0_Session_1234. Now this hopefully can handle both...
local function mysplit(pString, pPattern)
   if pPattern=="." or pPattern=="(" or pPattern==")" then
     pPattern = "%"..pPattern
   end
   local Table = {}
   local fpat = "(.-)" .. pPattern
   local last_end = 1
   local s, e, cap = pString:find(fpat, 1)
   while s do
      if s ~= 1 or cap ~= "" then
     table.insert(Table,cap)
      end
      last_end = e+1
      s, e, cap = pString:find(fpat, last_end)
   end
   if last_end <= #pString then
      cap = pString:sub(last_end)
      table.insert(Table, cap)
   end
   return Table
end

local function myreplace(source,repl,with) -- repl has to be at least 2 characters long
    if repl=="." then
      repl = "%"..repl
    end
    return string.gsub(source,repl, with)
end

-- rounding of numbers
local function myround(num, idp)
  if idp and idp>0 then
    local mult = 10^idp
    return math.floor(num * mult + 0.5) / mult
  end
  return math.floor(num + 0.5)
end


local function my_to_type(value,to_type)
  if to_type~=nil then
    if to_type=="string" then
      return tostring(value)
    elseif to_type=="number" then
      return tonumber(value)
    elseif to_type=="boolean" then
      if value=="false" then return false end
      if value=="true" then return true end
      return value~=nil and value~=false
    elseif to_type=="integer" then -- attention: returns nil for eg 4.1 or "4.1", so "number" and/or myround may be what you want
      return math.tointeger(value)
    end
  end
  return value
end



-- source: util.lua from the the game "Don't Starve Together" (much nice functions)
-- merge two map-style tables, overwriting duplicate keys with the latter map's value
-- subtables are recursed into
local function MergeMapsDeep(...)
    local keys = {}
    for i,map in ipairs({...}) do
        for k,v in pairs(map) do
            if keys[k] == nil then
                keys[k] = type(v)
            else
                assert(keys[k] == type(v), "Attempting to merge incompatible tables.")
            end
        end
    end
    local ret = {}
    for k,t in pairs(keys) do
        if t == "table" then
            local subtables = {}
            for i,map in ipairs({...}) do
                if map[k] ~= nil then
                    table.insert(subtables, map[k])
                end
            end
            ret[k] = MergeMapsDeep(table.unpack(subtables))
        else
            for i,map in ipairs({...}) do
                if map[k] ~= nil then
                    ret[k] = map[k]
                end
            end
        end
    end
    return ret
end

-- choices = {choice1=10,choice2=20} --> choice2 as double chance to be chosen.
-- the same choice can be chosen multiple times
local function weighted_random_choices(choices, num_choices)
  local function weighted_total(choices)
    local total = 0
    for choice, weight in pairs(choices) do
      total = total + weight
    end
    return total
  end
  local picks = {}
  for i = 1, num_choices do
    local pick
    local threshold = math.random() * weighted_total(choices)
    for choice, weight in pairs(choices) do
      threshold = threshold - weight
      pick = choice
      if threshold <= 0 then
        break
      end
    end
    table.insert(picks, pick)
  end
  return picks
end
-- choices = {"a","b","c"}
local function random_choice(choices)
  return choices[math.random(#choices)]
end

-- https://stackoverflow.com/a/32660766
---@param o1 any|table First object to compare
---@param o2 any|table Second object to compare
---@param ignore_mt boolean True to ignore metatables (a recursive function to tests tables inside tables)
-- can not handle self references witin the table and maybe also no pointers
local function tables_equal(o1, o2, ignore_mt)
    if o1 == o2 then return true end
    local o1Type = type(o1)
    local o2Type = type(o2)
    if o1Type ~= o2Type then return false end
    if o1Type ~= 'table' then return false end
    if not ignore_mt then
        local mt1 = getmetatable(o1)
        if mt1 and mt1.__eq then
            --compare using built in method
            return o1 == o2
        end
    end
    local keySet = {}
    for key1, value1 in pairs(o1) do
        local value2 = o2[key1]
        if value2 == nil or tables_equal(value1, value2, ignore_mt) == false then
            return false
        end
        keySet[key1] = true
    end
    for key2, _ in pairs(o2) do
        if not keySet[key2] then return false end
    end
    return true
end

-- old version, just for reference how one can use _G
-- local function myeval(str,as_table_pointer)
  -- local name_parts = g_LTL_Native_Serp.mysplit(str, ".")
  -- local last_key
  -- local Var = _G
  -- if as_table_pointer then
    -- last_key = table.remove(name_parts) -- remove the last part of it to get a pointer
  -- end
  -- for i,name_part in ipairs(name_parts) do
    -- Var = Var[name_part]
  -- end
  -- if Var~=_G and Var~=nil then
    -- return Var,last_key
  -- end
  -- return nil,nil
-- end

-- there is for sure a better way, but it works
-- Converting eg "true" to true. and "g_LTL_Native_Serp.modlog" to function (only knows global variables)
-- use as_table_pointer if you dont want the value returned, but the last table pointer and the last key.
 -- so if it is MyTable.MySubTable.MyKey = Value and you dont want only the Value, but reference to the table, then set as_table_pointer=true
  -- and it will return two things: MyTable.MySubTable , MyKey  so you can access it yourself and have the reference
local function myeval(str,as_table_pointer)
  local last_key
  if as_table_pointer then
    local name_parts = g_LTL_Native_Serp.mysplit(str, ".")
    last_key = table.remove(name_parts) -- remove the last part of it to get a pointer
    str = table.concat(name_parts,".")
  end
  local fn = load("return "..str)
  if fn==nil then -- no valid code, so its meant to be a string
    return str,last_key
  end
  local status,ret = xpcall(fn,g_LTL_Native_Serp.log_error)
  if status==false then -- err
    ret = str -- then maybe its meant to be a string
  end
  return ret,last_key
end

-- small to big number is default
local function SortFnBigToSmall(a,b) return a>b end

-- https://www.lua.org/pil/19.3.html
-- f is optional sorting function
local function pairsByKeys (t, f)
  local a = {}
  for n in pairs(t) do table.insert(a, n) end
  table.sort(a, f)
  local i = 0      -- iterator variable
  local iter = function ()   -- iterator function
    i = i + 1
    if a[i] == nil then return nil
    else return a[i], t[a[i]]
    end
  end
  return iter
end

-- sort the table by key and then return the key,value pair at postion i (starting with 1)
local function GetPairAtIndSortedKeys(t,i,f)
  local _ = 1
  for k,v in g_LTL_Native_Serp.pairsByKeys(t,f) do
    if _==i then
      return k,v
    end
    _ = _ + 1
  end
end

-- credit http://richard.warburton.it
-- convert a number to a string like 1000000000 -> 1.000.000.000
local function comma_value(n,sep)
  sep = sep or ","
  local left,num,right = string.match(n,'^([^%d]*%d)(%d*)(.-)$')
  return left..(num:reverse():gsub('(%d%d%d)','%1'..tostring(sep)):reverse())..right
end


local function GetOS()
  return package.config:sub(1,1) == "\\" and "win" or "unix"
end

local function argstotext(sep,...)
  local ret = ""
  local sep = sep or " , "
  local args = {...}
  for _,arg in pairs(args) do -- pairs instead of ipairs to also allow a value of nil
    ret = ret..tostring(arg)..tostring(sep)
  end
  return ret
end

-- #########################################################################################
-- technical Anno functions
-- #########################################################################################

-- \Ubisoft\Ubisoft Game Launcher\games\Anno 1800\logs\lualog_native.txt
-- own file, because the tools without extension empty theirs on start
local LOGFILE = "logs/lualog_native.txt"
local function modlog(text,_ModID)
  text = tostring(text)
  if _ModID~=nil then
    text = tostring(_ModID)..": "..text
  end
  local file = io.open(LOGFILE, "a")
  if file~=nil then
    file:write(tostring(os.date())," ",text,"\n")
    file:close()
  end
end
local file = io.open(LOGFILE, "w") -- empty the file on every game start
if file~=nil then
  file:close()
end

-- can be used as error_handler for xpcall. only within xpcall error_handler we can access the full traceback
local function log_error(err)
  local traceback = debug.traceback~=nil and debug.traceback() or "nil"
  local fullerr = tostring(err)..", traceback:\n"..traceback
  g_LTL_Native_Serp.modlog("ERROR : "..fullerr,ModID)
  return fullerr
end

-- The extension returns nil and a reason if something is not possible. Writes the reason into the log.
local function logged(where,value,reason)
  if value==nil and reason~=nil then
    g_LTL_Native_Serp.modlog(where..": "..tostring(reason),ModID)
  end
  return value
end

local OwnThreads = {} -- names of the threads started here, so StopAllThreads leaves those of other mods alone

-- starts a "thread" with system.start(fn,threadname). But uses pcall to start the function and logs the error if one happens
 -- (otherwise any lua error is just swallowed without notification)
-- "_random_" in the name makes it unique. "_nodouble_" does nothing if a thread with this name is running.
-- "NoStopGameLeft" keeps it running when another savegame is loaded.
local function start_thread(threadname,_ModID,fn,...)
  local args = table.pack(...) -- pack keeps nil arguments
  _ModID = _ModID or ""
  if string.find(threadname,"_random_") then
    threadname = g_LTL_Native_Serp.myreplace(threadname,"_random_",tostring(math.random()))
  end
  local final_threadname = tostring(_ModID)..": "..tostring(threadname)
  if system.internal.coroutines[final_threadname]~=nil then -- no need to check status, because done threads are already set nil again
    if string.find(threadname,"_nodouble_") then
      return false
    end
    g_LTL_Native_Serp.modlog("WARNING start_thread: A thread with the name "..final_threadname.." is currently running and gets replaced. Include _random_ in the name if you dont want this",ModID)
  end
  OwnThreads[final_threadname] = true
  return system.start(function()
    local status,err = xpcall(fn,g_LTL_Native_Serp.log_error,table.unpack(args,1,args.n))
    if status==false then
      error(err)
    end
  end,final_threadname)
end

-- wait realtime (system.waitForGameTimeDelta waits for ingame time, so is faster on fast-forward. While we want to wait for syncing stuff to happen, which usually takes the same real time)
-- called from within a thread (coroutine)
-- best only use to ~ max of 6 seconds (6000), because its not saved to savegame. And may continue to be executed in another savegame (wehn going to main menu and load another game)
-- Attention: the coroutines started with system.start() in Anno1800 are resumed on GameTick (~ one per 100ms on default gamespeed). So on Pause/in Main Menu these coroutines are pausing, so it also does not help to wait for realtime.
local function waitForTimeDelta(waittime)
  local startime = os.clock()*1000
  while os.clock()*1000-waittime < startime do
    coroutine.yield()
  end
end

-- Runs fn at once, in the same tick. If fn waits (coroutine.yield), the rest continues as thread.
-- For code that all computers have to start in the same tick, eg. in a receiver of g_LuaExt_Serp.mp.
local function run_now(threadname,_ModID,fn,...)
  local co = coroutine.create(function(...)
    xpcall(fn,g_LTL_Native_Serp.log_error,...)
  end)
  coroutine.resume(co,...)
  if coroutine.status(co)=="suspended" then
    g_LTL_Native_Serp.start_thread(threadname.."_random_",_ModID,function()
      while coroutine.status(co)=="suspended" do
        coroutine.yield()
        coroutine.resume(co)
      end
    end)
  end
end

-- Stops all threads started with start_thread of this tool. Include "NoStopGameLeft" in the name if yours should continue.
-- The Medium tools call it when a savegame was loaded.
local function StopAllThreads()
  for name,_ in pairs(OwnThreads) do
    if not string.find(name,"NoStopGameLeft") then
      system.internal.coroutines[name] = nil
      OwnThreads[name] = nil -- changing existing fields to nil is allowed in pairs
    end
  end
end

-- you can call this function to find out if a game was just newly started (by checking ts.GameClock.CorporationTime)
local function WasNewGameJustStarted() -- call it within the first 30 seconds of a new game for it to work
  return ts.GameClock.CorporationTime < 30000 -- if the game is not older than 30 seconds, we consider it new
end

local function IsHuman(PID)
  return (PID<4)
end


-- eg. path="GUID" or "Attacker.DPS" or "Area.Economy.GetStorageAmount(1010017)"
local function ToTextembed(path)
  local path_parts = g_LTL_Native_Serp.mysplit(path,".")
  local path_textemb = ""
  for _,path_part in ipairs(path_parts) do
    if string.sub(path_part,1,3)=="Get" or string.sub(path_part,1,3)=="Set" then
      path_part = string.sub(path_part,4,-1) -- for textembed, remove the first 3 letters if they are Get/Set
    end
    path_textemb = path_textemb.." "..path_part
  end
  return path_textemb
end

local function SplitNumberFromName(name)
  local name_parts = g_LTL_Native_Serp.mysplit(name, "_") -- eg. "The Shipname_2300" or simply "0.5"
  local namevalue,restname = nil, ""
  for _,part in ipairs(name_parts) do
    local asnumber = tonumber(part)
    if namevalue==nil and asnumber~=nil then
      namevalue = asnumber
    end
    if asnumber==nil then
      restname = restname..part
    end
  end
  return restname,namevalue
end

local maxdisplayedlength = 16 -- this is the max for Anno1800
local function GetNameInvisible(name)
  local splits = g_LTL_Native_Serp.mysplit(name,"‎")
  local result = {}
  for _,v in ipairs(splits) do
    if v~="" then
      table.insert(result,v)
    end
  end
  return result[2],result[1] -- first the invisible part (expect it containing # as seperator), because this is what we are most liklely interested in
end
-- to support adding multiple invisible strings to the name, it adds "#" as seperator
local function AddToNameInvisible(origname,addstring,onlifnotaddedyet)
  local new_name = origname
  if not onlifnotaddedyet or not string.find(origname,addstring) then
    local invis,name = g_LTL_Native_Serp.GetNameInvisible(origname)
    if invis==nil or invis=="" then
      new_name = name
      for i=name:len() ,maxdisplayedlength-1,2 do -- can not add spaces, because the game handles them very strange...
        new_name = "‎" .. new_name .. "‎" -- -- add spaces front and back until we reached the max displayed length (so the position of the displayed text does not change)
      end
      new_name = new_name .. "‎" -- add one at the end, so even if it is already 16 chars, we have one to use the split on in GetNameInvisible
    else
      new_name = origname
    end
    new_name = new_name .. addstring .. "#" -- # used as seperator
  end
  return new_name
end


-- plays one of the sounds on the sounds list. key is the sound GUID and value is a weight:
 -- sounds = {[Sound1GUID]=10,[Sound2GUID]=20}
local function play_random_sound(sounds)
  local picks = g_LTL_Native_Serp.weighted_random_choices(sounds,1)
  local pick = next(picks)
  if pick~=nil then
    game.playSound(pick) -- macht kein desync und wird scheinbar nur für den peer abgespielt der den lua cde ausführt. alternative: game.GUIManager.playAudioText(GUID) (nicht getestet im MP)
  end
end

-- ###############################################################
-- ID Converter   OID stuff
-- ###############################################################

-- OIDtable = {ObjectID=33,AreaID={SessionID=2,IslandID=0,AreaIndex=0}}, eg. from userdata:getOID()
-- An OID is always a whole number here. Preplaced objects (EditorFlag) have a negative one: these are the same 64 bits,
 -- only shown with a sign. The functions here and in g_LuaExt_Serp accept it. So there is no bint library and no string anymore.
 -- For ts.GetGameObject use GetGameObjectPath instead, and for textembeds g_LuaExt_Serp.objects.oidText(OID).

local function AreatableToAreaID(Areatable)
  if type(Areatable)=="table" then
    local AreaIndex,IslandID,SessionID = Areatable["AreaIndex"],Areatable["IslandID"],Areatable["SessionID"]
    if type(AreaIndex)=="number" and type(IslandID)=="number" and type(SessionID)=="number" then
      return ((AreaIndex << 13)+(IslandID << 6)+SessionID)
    end
  end
end
local function AreaIDToAreatable(AreaID)
  if type(AreaID)~="table" then
    return {AreaIndex=((AreaID & 0xE000) >> 13), IslandID=((AreaID & 0x1FC0) >> 6), SessionID=(AreaID & 0x3F)}
  end
end

-- number or text, also the big positive text of preplaced objects -> whole number. nil if it is no OID
local function ToOID(OID)
  if type(OID)=="string" then
    if string.find(OID,"^%-%d+$") then
      return math.tointeger(tonumber(OID))
    elseif not string.find(OID,"^%d+$") then
      return nil
    end
    local number = 0
    for digit in string.gmatch(OID,"%d") do -- tonumber would make an inexact float out of big numbers
      number = number*10 + math.tointeger(tonumber(digit))
    end
    return number
  end
  return math.type(OID) and math.tointeger(OID) or nil
end

local function OIDtableToOID(OIDtable)
  if type(OIDtable)=="table" then
    local AreaID = OIDtable["AreaID"]
    if type(AreaID)=="table" then
      AreaID = g_LTL_Native_Serp.AreatableToAreaID(AreaID)
    end
    if AreaID==nil or OIDtable["ObjectID"]==nil then
      return nil
    end
    return (OIDtable["ObjectID"] & 0xFFFFFFFF) | (AreaID & 0xFFFF) << 32
      | ((OIDtable["EditorChunkID"] or 0) & 0xFF) << 50 | ((OIDtable["EditorFlag"] or 0) & 1) << 63
  end
end
local function OIDToOIDtable(OID)
  if type(OID)~="table" then
    OID = g_LTL_Native_Serp.ToOID(OID)
    if OID==nil then
      return nil
    end
    return {ObjectID=OID & 0xFFFFFFFF, AreaID=g_LTL_Native_Serp.AreaIDToAreatable((OID >> 32) & 0xFFFF),
      EditorFlag=(OID >> 63) & 1, EditorChunkID=(OID >> 50) & 0xFF} -- named AreaID although its a table, because this is what the game expects
  end
end

local function get_OID(userdata)
  local Namestring = userdata:getName() -- returns eg. "GameObject, oid 8589934647"
  if type(Namestring)=="string" then
    return g_LTL_Native_Serp.ToOID(string.match(Namestring, "oid (%-?%d+)"))
  end
end

-- ########################################################################################################
-- Reading the game
-- ########################################################################################################

-- Reads a textembed, eg. "[MetaObjects SessionGameObject("..OID..") Area CityName]", or executes it if doreturnstring is not set.
-- nil if the object or value does not exist, the reason is in the log then.
local function DoForSessionGameObject(ts_embed_string,doreturnstring,keepasstring)
  if doreturnstring then
    local value,reason,kind
    if keepasstring then
      value,reason,kind = ext.text.get(ts_embed_string)
    else
      value,reason,kind = ext.text.value(ts_embed_string)
    end
    if kind==2 then -- object does not exist is a normal answer, no need to log it
      return nil
    end
    return logged("DoForSessionGameObject "..tostring(ts_embed_string),value,reason)
  end
  game.TextSourceManager.setDebugTextSource(ts_embed_string)
end

-- ts_embed_string with "Count" at the end, eg. "[MetaObjects SessionGameObject("..OID..") ItemContainer Cargo Count]"
-- InfoToInclude eg. {Guid="string",Value="number"}. Use {[""]="integer"} if the list directly consists of values.
-- The result starts at 0 like the slots of the game, so use pairs()
local function GetVectorGuidsFromSessionObject(ts_embed_string,InfoToInclude)
  InfoToInclude = InfoToInclude or {Guid="string",Value="number"}
  local base = string.match(ts_embed_string,"^%[?(.-)%s+Count%s*%]?$")
  local results = {}
  if base==nil then
    g_LTL_Native_Serp.modlog("GetVectorGuidsFromSessionObject: no Count at the end of "..tostring(ts_embed_string),ModID)
    return results
  end
  local names
  if InfoToInclude[""]==nil then
    names = {}
    for name,_ in pairs(InfoToInclude) do
      table.insert(names,name)
    end
  end
  local list,reason,kind = ext.text.list(base,names)
  if kind~=2 then
    logged("GetVectorGuidsFromSessionObject "..ts_embed_string,list,reason)
  end
  for i,entry in ipairs(list or {}) do
    results[i-1] = {}
    if names==nil then
      results[i-1][""] = g_LTL_Native_Serp.my_to_type(entry,InfoToInclude[""])
    else
      for name,typ in pairs(InfoToInclude) do
        if entry[name]~=nil then
          results[i-1][name] = g_LTL_Native_Serp.my_to_type(entry[name],typ)
        end
      end
    end
  end
  return results
end

-- "Fertilities" or "Lodes". Not limited to the current session anymore.
local function GetFertilitiesOrLodesFromArea(AreaID,FertilitiesOrLodesString)
  local results = {}
  local ok,reason = ext.inContext({AreaID=AreaID},function()
    for _,info in pairs(g_LTL_Native_Serp.GetVectorGuidsFromSessionObject("[Area AreaFromID("..tostring(AreaID)..") "..tostring(FertilitiesOrLodesString).." Count]",{Guid="integer"})) do
      results[info.Guid] = true -- use it as key, so you can easily check for a specific fertility without looping over the list
    end
  end)
  logged("GetFertilitiesOrLodesFromArea",ok,reason)
  return results
end

-- only returns active coop players viewing the same object like you, not yourself!
-- UIState eg. 176 for the statistics menu, 119 for ships. RefOid = 0 for whole menus
local function GetCoopPeersAtMarker(UIState,RefOid)
  local peerints = {}
  for _,info in pairs(g_LTL_Native_Serp.GetVectorGuidsFromSessionObject("[Online GetCoopPeersAtMarker("..tostring(UIState)..","..tostring(RefOid)..") Count]",{[""]="integer"})) do
    peerints[info[""]] = true
  end
  return peerints
end

-- eg. flamethrower ship against woodenships. key is the pool (eg all wooden ships) and value is the percentage, eg. 510 (%)
local function GetEffectivities(GUID)
  local Effectivities = {}
  if ts.ToolOneHelper.GetHasEffectivitiy(GUID) then
    local Groups = g_LTL_Native_Serp.GetVectorGuidsFromSessionObject("[ToolOneHelper EffectivityTargetGroups("..tostring(GUID)..") Count]",{[""]="integer"})
    local Percentages = g_LTL_Native_Serp.GetVectorGuidsFromSessionObject("[ToolOneHelper EffectivityPercentages("..tostring(GUID)..") Count]",{[""]="integer"})
    for k,info in pairs(Groups) do
      Effectivities[info[""]] = Percentages[k] and Percentages[k][""]
    end
  end
  return Effectivities
end

-- For the content of pools use g_LuaExt_Serp.assets.poolContent(GUID)
local function GetItemOrBuffEffectTargets(GUID)
  local list = g_LTL_Native_Serp.GetVectorGuidsFromSessionObject("[ToolOneHelper ItemOrBuffEffectTargets("..tostring(GUID)..") Count]",{[""]="integer"})
  local ItemOrBuffEffectTargets = {}
  for i=0,g_LTL_Native_Serp.table_len(list)-1 do
    table.insert(ItemOrBuffEffectTargets,list[i][""])
  end
  return ItemOrBuffEffectTargets
end

local function GetAssetCosts(GUID)
  local Costs = {}
  for _,info in pairs(g_LTL_Native_Serp.GetVectorGuidsFromSessionObject("[ToolOneHelper BuildCost("..tostring(GUID)..") Costs Count]",{ProductGUID="integer",Amount="integer"})) do
    Costs[info["ProductGUID"]] = info["Amount"]
  end
  return Costs
end

-- eg. path="GUID" or "Attacker.DPS" or "Area.Economy.GetStorageAmount(1010017)". Works in all loaded sessions.
-- nil if the object does not exist (the version without extension returns 0 in some of these cases).
local function GetGameObjectPath(OID,path)
  OID = g_LTL_Native_Serp.ToOID(OID)
  if OID==nil or OID==0 then
    return nil
  end
  local object = ext.text.object(OID)
  if not ext.text.exists(object.." GUID") then
    return nil
  end
  if OID>0 then
    local fn,err = load("return ts.GetGameObject("..tostring(OID)..")."..path)
    if fn==nil then
      g_LTL_Native_Serp.modlog("GetGameObjectPath "..tostring(path)..": "..tostring(err),ModID)
      return nil
    end
    return fn()
  end
  return (ext.text.value(object..g_LTL_Native_Serp.ToTextembed(path))) -- preplaced objects, only plain values possible
end

-- returns a list of IDs of active quests. you can get the QuestInstance via ts.Quests.GetQuest(ID)
-- DescriptionTextGUID as before. New and better: GUID of the quest and the participant who has it. All optional.
local function GetActiveQuestInstances(DescriptionTextGUID,firstfound,QuestGUID,PID)
  local QuestIndices = {}
  local quests = logged("GetActiveQuestInstances",ext.quests.list({GUID=QuestGUID,Participant=PID}))
  for _,quest in ipairs(quests or {}) do
    local ID = quest.QuestID
    if (quest.State=="Active" or quest.State=="Reachable") and (DescriptionTextGUID==nil or ts.Quests.GetQuest(ID).QuestDescriptionText==DescriptionTextGUID) then
      table.insert(QuestIndices,ID)
      if firstfound then
        break
      end
    end
  end
  return QuestIndices
end

-- Objects of the local player in the current session having a property. With userdata.
-- For other players or sessions use g_LuaExt_Serp.objects.list
  local function GetCurrentSessionObjectsFromLocaleByProperty(Property)
    local PropertyID
    if type(Property)=="number" then
      PropertyID = Property
    elseif type(Property)=="string" then
      PropertyID = g_LTL_Native_Serp.PropertiesStringToID[Property]
    end
    local GUID,OID
    local Objects = {}
    local SessionGuid = session.getSessionGUID() -- only current session is found by getObjectGroupByProperty
    local ParticipantID = ts.Participants.GetGetCurrentParticipantID() -- finds only objects from local player
    if PropertyID~=nil then
      local userdatas = session.getObjectGroupByProperty(PropertyID) -- game.MetaGameManager finds the same like session...
      if type(userdatas)=="table" and #userdatas>0 then
        for k,userdata in ipairs(userdatas) do
          if userdata~=nil and g_LTL_Native_Serp.IsUserdataValid(userdata) then -- is never nil, but nullpointer if not assigned. but here it should always be assigned
            OID = g_LTL_Native_Serp.get_OID(userdata)
            GUID =  ts.Objects.GetObject(OID).GUID
            if GUID~=0 then -- is not the case here, but just to be save
              Objects[OID] = {GUID=GUID, userdata=userdata,OID=OID,ParticipantID=ParticipantID,SessionGuid=SessionGuid}
            end
          end
        end
      end
    end
    return Objects
  end

-- ########################################################################################################
-- Trickster Anno Helpers
-- ########################################################################################################

-- Call your lua function from a place that only accepts textembeds, eg. <Command> of a button in a CharacterNotification:
 -- <Command>[Participants Participant(123) Profile SetCompanyName(LTL|g_MyMod_Serp.MyFunction|5|true)]</Command>
 -- "LTL" always stands first, then the function and its arguments, all separated by "|".
-- No Trigger, no unlock and no waiting for a free slot needed. It is called with the next tick, only on the computer that hit the button.
-- It is started as thread, so it may use coroutine.yield.
-- Do not use textembeds in there. If you need one, put only this one into Participant(124) before and write usetextembed as argument:
 -- <Command>[Participants Participant(124) Profile SetCompanyName([NotificationContext ...])];[Participants Participant(123) Profile SetCompanyName(LTL|g_MyMod_Serp.MyFunction|usetextembed)]</Command>
-- Arguments: numbers, true, false and names of global variables arrive as such, everything else as text. A textembed is a number or text.
-- The script of your mod has to be started already, this also starts these tools.
local OriginalNames = {} -- the names are only changed on this computer, so they always have to be put back
-- Always the whole path: a stored "Profile" silently does nothing from the second use on
local function get_name(PID)
  return ts.Participants.GetParticipant(PID).Profile.CompanyName
end
local function set_name(PID,name)
  ts.Participants.GetParticipant(PID).Profile.SetCompanyName(name)
end
local function CheckTextEmbedCall()
  local TaskString = get_name(123)
  if type(TaskString)~="string" or string.sub(TaskString,1,4)~="LTL|" then
    OriginalNames[123],OriginalNames[124] = TaskString,get_name(124)
    return
  end
  local TextValue = get_name(124)
  set_name(123,OriginalNames[123] or "-")
  if OriginalNames[124]~=nil and TextValue~=OriginalNames[124] then
    set_name(124,OriginalNames[124])
  end
  local parts = g_LTL_Native_Serp.mysplit(string.sub(TaskString,5),"|")
  local funcname = table.remove(parts,1)
  local func = g_LTL_Native_Serp.myeval(funcname)
  local args = {n=#parts}
  for i,part in ipairs(parts) do
    if part=="usetextembed" then
      args[i] = tonumber(TextValue) or TextValue -- never execute it, it can be a name written by a player
    else
      args[i] = g_LTL_Native_Serp.myeval(part)
      if args[i]==nil and part~="nil" then
        args[i] = part
      end
    end
  end
  if type(func)~="function" then
    g_LTL_Native_Serp.modlog("ERROR: the textembed wants to call a function that does not exist: "..TaskString,ModID)
    return
  end
  g_LTL_Native_Serp.start_thread("textembed call "..tostring(funcname).."_random_",ModID,func,table.unpack(args,1,args.n))
end

-- A function to make PID destroy all objects with GUID in the current active session, eg. to cause the reaction of the owner.
 -- spawn the GUID as owner PID, call this function and change the owner to the participant that should react.
 -- (For ships of others you do not need this: use g_LuaExt_Serp.mp.call)
  local function DestroyGUIDByLocal(PID,GUID,Property)
    if PID == ts.Participants.GetGetCurrentParticipantID() then -- functions called via ActionExecuteScript need this check
      g_LTL_Native_Serp.modlog("DestroyGUIDByLocal: GUID "..tostring(GUID).." called",ModID)
      g_LTL_Native_Serp.start_thread("DestroyGUIDByLocal_random_",ModID,function()
        local Property = Property or "ShipMaintenance" -- best for finding ships
        local objects = g_LTL_Native_Serp.GetCurrentSessionObjectsFromLocaleByProperty(Property)
        local victims = {}
        for OID,objectinfo in pairs(objects) do
          if objectinfo.GUID == GUID then
            table.insert(victims,OID)
          end
        end
        if next(victims)~=nil then
          for i,OID in ipairs(victims) do
            local owner = ts.GetGameObject(OID).Owner -- while we wait the session might change, so using GetGameObject is good
            local notstop = 0
            while owner==PID do -- wait for owner to change
              coroutine.yield() -- 100ms
              owner = ts.GetGameObject(OID).Owner
              notstop = notstop + 1
              if notstop > 100 then -- 100 times 100ms, so 10 seconds
                break
              end
            end
            if notstop > 100 then
              g_LTL_Native_Serp.modlog("DestroyGUIDByLocal: GUID "..tostring(GUID).." did not change owner within 10 seconds.. abort",ModID)
            else
              coroutine.yield() -- just to be sure owner change was completely done
              ts.GetGameObject(OID).Attackable.SetAddDamagePercent(100,PID)
              g_LTL_Native_Serp.modlog("DestroyGUIDByLocal: GUID "..tostring(GUID).." success, should be destroyed now",ModID)
            end
          end
        else
          g_LTL_Native_Serp.modlog("DestroyGUIDByLocal: did not find GUID "..tostring(GUID).." owned by local player in current session (normal in coop, but at least one from the coop team should find it, unless you called this fn with an GUID you did not spawn just to save scripts)",ModID)
        end
      end)
    end
  end

-- called whenever the local peer hits the "Confirm" Button on a "Do you really want to delete the object" PopUp
-- add your function to this list with ModID of your mod as key. It gets the GUID.
-- To get notified about every destroyed object use g_LuaExt_Serp.event.OnObjectDestroyed
local EventOnObjectDeletionConfirmed = {}
local function _OnObjectDeletionConfirmed(GUID)
  for modname,fn in pairs(EventOnObjectDeletionConfirmed) do
    if type(fn)=="function" then
      xpcall(fn,g_LTL_Native_Serp.log_error,GUID)
    end
  end
end

    local function ChangeGUIStateIf(PID,allowedOwner,allowedselectedGUIDs,GUIState)
      if PID==nil or PID == ts.Participants.GetGetCurrentParticipantID() then
        if (allowedOwner==nil or ts.Selection.Object.Owner==allowedOwner) and (allowedselectedGUIDs==nil or g_LTL_Native_Serp.table_contains_value(allowedselectedGUIDs,ts.Selection.Object.GUID)) then
          ts.Interface.ToggleStateVisibility(GUIState)
        end
      end
    end

-- ########################################################################################################
-- CheckObjectHelpers
-- ########################################################################################################

-- userdata is only valid if the object still exists and if the local player is in the same session like the object
local function IsUserdataValid(userdata,OID)
  userdata = userdata or game.MetaGameManager.getObjectByID(OID)
  local name = userdata:getName() -- expected sth like: "GameObject, oid 8589934647"
  if not name:find("oid") then -- eg "GameObject unassigned" or "Invalid gameObject id"
    return nil
  end
  return userdata
end

  local PropertiesStringToID = {AudioTextPool=0,DevTestProp=1,Position=2,Standard=3,Text=4,TextPool=5,ObjectFilter=6,ObjectiveScaling=7,ObjectList=8,ObjectTargetFilter=9,ParticipantRelation=10,SessionFilter=11,SpawnArea=12,TradingStation=13,ConditionObjectAnywhere=14,ConditionObjectClientQuestObject=15,ConditionObjectiveSignsAndFeedback=16,ConditionObjectPlayerKontor=17,ConditionObjectPrebuiltObject=18,ConditionObjectSpawnedObject=19,ConditionObjectStarterObject=20,
    ConditionObjectUseDefaultSettings=21,ConditionScanner=22,ConditionActiveRegion=23,ConditionActiveSession=24,ConditionAlwaysFalse=25,ConditionAlwaysTrue=26,ConditionAreaClaimed=27,ConditionAttractiveness=28,ConditionBuildingsInBlueprintmode=29,ConditionBurningObject=30,ConditionBusActivationNeedSaturation=31,ConditionCameraMovement=32,ConditionCorporationDifficulty=33,ConditionDecision=34,ConditionDecisionOption=35,ConditionDiplomaticState=36,ConditionDiplomaticStateChanged=37,
    ConditionEvaluateTextSource=38,ConditionEvent=39,ConditionExpeditionFinished=40,ConditionExportGoodsLeveled=41,ConditionFactoryProductivity=42,ConditionFestival=43,ConditionFiniteResource=44,ConditionFirstTimeEventHappened=45,ConditionGameEnded=46,ConditionGamePadAction=47,ConditionGoodsInRange=48,ConditionGUIEvent=49,ConditionHaciendaDecreesActive=50,ConditionHaciendaModuleCount=51,ConditionHappinessMood=52,ConditionInPalaceRange=53,ConditionInStorage=54,ConditionIrrigatedModules=55,
    ConditionIrrigationCapacityExceeded=56,ConditionIsBuffed=57,ConditionIsCampaign=58,ConditionIsCraftingInProgress=59,ConditionIsCreativeMode=60,ConditionIsDiscovered=61,ConditionIsDLCActive=62,ConditionIsDocklandsExportPyramidFull=63,ConditionIsGamepadMode=64,ConditionIsIndustrialized=65,ConditionIslandsDiscovered=66,ConditionIslandsWithFertility=67,ConditionIsMultiplayer=68,ConditionIsParticipantInGame=69,ConditionIsPaused=70,ConditionIsTutorial=71,ConditionItemActionCompleted=72,
    ConditionItemUsed=73,ConditionMetagameLoaded=74,ConditionModuleBuildingEfficiency=75,ConditionModuleCount=76,ConditionMonoCulture=77,ConditionMonumentEventsActive=78,ConditionMonumentProgress=79,ConditionMutualAreaInSubconditions=80,ConditionNewspaperPossible=81,ConditionNewspaperPublished=82,ConditionObjectPosition=83,ConditionObjectSelected=84,ConditionObjHPCheck=85,ConditionOverlapsAABB=86,ConditionPalaceItemEquipBonusActive=87,ConditionPalaceUnlocks=88,ConditionPhotographObject=89,
    ConditionPlayerCounter=90,ConditionProductCapacityReached=91,ConditionProductivity=92,ConditionQuestPoolQuestRunning=93,ConditionQuestState=94,ConditionRecipeResearchCompleted=95,ConditionReminderMessage=96,ConditionReputation=97,ConditionResearchPointLimitReached=98,ConditionResidentsInBuilding=99,ConditionSeason=100,ConditionSelectionHappinessDebuffActive=101,ConditionSessionLoading=102,ConditionShipsInRange=103,ConditionShipsOwnedInSession=104,ConditionShipyardState=105,ConditionStaticResult=106,
    ConditionTextPopupClosed=107,ConditionTextPopupPagesViewed=108,ConditionThreshold=109,ConditionTimePassed=110,ConditionTimer=111,ConditionTradeRouteCount=112,ConditionTutorialInteraction=113,ConditionUnlocked=114,ConditionUnlockList=115,Condition=116,ConditionPropsExecutionPlaceSettings=117,ConditionPropsNegatable=118,ConditionPropsSessionSettings=119,PreConditionList=120,Trigger=121,TriggerSequence=122,TriggerSetup=123,TriggerProgress=124,ConditionMoveVehicle=125,ConditionQuestBringVehicleToObject=126,
    ConditionQuestBusActivationNeedSaturation=127,ConditionQuestCameraMovement=128,ConditionQuestDecision=129,ConditionQuestDelivery=130,ConditionQuestDestroy=131,ConditionQuestDivingBell=132,ConditionQuestEscort=133,ConditionQuestExpedition=134,ConditionQuestFactoryProductivity=135,ConditionQuestFakeObjective=136,ConditionQuestFollowShip=137,ConditionQuestGamePadAction=138,ConditionQuestHitMovingTarget=139,ConditionQuestIslandsWithFertility=140,ConditionQuestItemUsed=141,ConditionQuestModuleBuildingEfficiency=142,
    ConditionQuestMonumentDestroyed=143,ConditionQuestPhotography=144,ConditionQuestPickup=145,ConditionQuestPicturePuzzle=146,ConditionQuestRecipeResearchCompleted=147,ConditionQuestResolveConfirmation=148,ConditionQuestSelectObject=149,ConditionQuestSellObjectToParticipant=150,ConditionQuestSmuggler=151,ConditionQuestStatusQuo=152,ConditionQuestSubQuest=153,ConditionQuestSustain=154,ConditionQuestTutorial=155,ConditionQuestUseItemInArea=156,ConditionStarterObject=157,ConditionQuestAirdrop=158,ConditionQuestObjective=159,
    ActionAddGoodsToItemContainer=160,ActionAddReputation=161,ActionAddResource=162,ActionApplyMemorization=163,ActionBankrupt=164,ActionBindItemToQuest=165,ActionBuff=166,ActionBuildObject=167,ActionChangeIncident=168,ActionChangeParticipant=169,ActionChangeSkin=170,ActionDelayedActions=171,ActionDeleteItem=172,ActionDeleteObjects=173,ActionDeleteStreets=174,ActionDiscoverIsland=175,ActionDiscoverParticipant=176,ActionEmptyFiniteResource=177,ActionEnableQuest=178,ActionEnableTicks=179,ActionEndQuest=180,ActionEnterSession=181,
    ActionExecuteActionByChance=182,ActionExecuteDiplomaticAction=183,ActionExecuteScript=184,ActionFinishMemorization=185,ActionForceDiplomaticRelation=186,ActionForceNewspaper=187,ActionHostileTakeover=188,ActionLoadSession=189,ActionLockAsset=190,ActionLoseGame=191,ActionMenuVisibility=192,ActionModifyVariable=193,ActionMoveObject=194,ActionMoveRiverLevel=195,ActionNotification=196,ActionPauseBuilding=197,ActionPlayCameraSequence=198,ActionPlayMovie=199,ActionPlaySound=200,ActionQueueNewspaperArticle=201,ActionRegisterTrigger=202,
    ActionRemoveFertility=203,ActionRemoveTrees=204,ActionReplaceItem=205,ActionResetBasin=206,ActionResetTrigger=207,ActionSetAudioState=208,ActionSetCamera=209,ActionSetIslandName=210,ActionSetIslandReservation=211,ActionSetObjectGUID=212,ActionSetObjectHitpoints=213,ActionSetObjectPosition=214,ActionSetObjectVariation=215,ActionSetObjectVisibility=216,ActionSetObjectVisualDamage=217,ActionSetQuestPoolEnablement=218,ActionSetSelection=219,ActionSetWeather=220,ActionSpawnObjects=221,ActionSpeechBubble=222,ActionStartFestival=223,
    ActionStartIncident=224,ActionStartObjectSequence=225,ActionStartQuest=226,ActionStartTreasureMapQuest=227,ActionStopIncident=228,ActionStopObjectMovement=229,ActionTimerAddTime=230,ActionTimerPause=231,ActionTriggerMinimapPing=232,ActionTriggerPopup=233,ActionTriggerTextBook=234,ActionTriggerTextPopup=235,ActionUnloadSession=236,ActionUnlockAsset=237,ActionUnlockIrrigationTypeForIsland=238,ActionWinGame=239,ActionSendUbisoftEvent=240,ActionOverwriteSeason=241,ActionSetNewSeasonPool=242,ActionMoveCameraSequence=243,Action=244,
    ActionLink=245,ActionList=246,OptionAudioSlider=247,OptionCombobox=248,OptionGrid=249,OptionSeparator=250,OptionSlider=251,OptionToggle=252,OptionHeadline=253,OptionGamepadButtonMapping=254,Matcher=255,MatcherCriterion=256,MatcherCriterionAnd=257,MatcherCriterionDiplomacyState=258,MatcherCriterionDropTarget=259,MatcherCriterionGuardable=260,MatcherCriterionGUID=261,MatcherCriterionHappinessMood=262,MatcherCriterionInteractable=263,MatcherCriterionIsland=264,MatcherCriterionMoveable=265,MatcherCriterionObjectState=266,
    MatcherCriterionObjectType=267,MatcherCriterionOr=268,MatcherCriterionOwner=269,MatcherCriterionProperty=270,CorporationScalingValue=271,CustomizableButtonConfig=272,EmptyAutoCreateValue=273,Blocking=274,Bridge=275,Building=276,BuildingModule=277,BuildingUnique=278,BusActivation=279,BusStop=280,Constructable=281,Culture=282,DistributionCenter=283,Dockland=284,FloorStackOwner=285,Hacienda=286,InfluenceSource=287,ItemCrafterBuilding=288,LoadingPier=289,MetaItemStorageAccess=290,ModuleOwner=291,Monument=292,Ornament=293,
    PalaceMonumentTracker=294,RepairCrane=295,Shipyard=296,Slot=297,StreetActivation=298,ThirdPartyObject=299,Upgradable=300,VisitorHarbor=301,WorkforceConnector=302,AnimalBase=303,AnimalFlock=304,FishShoal=305,Herd=306,ChannelTarget=307,DivingBellObject=308,FollowSpline=309,QuestObject=310,QuestTracker=311,Scanner=312,VisibilityRange=313,AssetPool=314,Attackable=315,Attacker=316,Bombarder=317,CampaignBehaviour=318,Collectable=319,Collector=320,CommandQueue=321,Craftable=322,DayNightReaction=323,DelayedConstruction=324,DivingBell=325,
    Draggable=326,Drifting=327,Dying=328,EcoSystemProvider=329,Exploder=330,FeedbackController=331,IceFloe=332,IceFloeDestroyer=333,Infolayer=334,InfotipObject=335,ItemReplacer=336,Lifetime=337,Mesh=338,MetaGameObjectReference=339,MetaPersistent=340,MinimapToken=341,MinimapTokenReplacement=342,MinimapTokenSettings=343,Nameable=344,Object=345,Painter=346,Pausable=347,PositionMarker=348,Projectile=349,ProjectileIncident=350,Prop=351,RandomDummySpawner=352,RandomMapObject=353,Rentable=354,ResearchCenter=355,Seamine=356,Selection=357,
    Sellable=358,ShipIncident=359,ShipMaintenance=360,Skin=361,Stance=362,Street=363,TradeRouteVehicle=364,Trailer=365,Tree=366,Walking=367,MusicInfluencer=368,Notes=369,CriticalError=370,DynamicVariation=371,NonCriticalError=372,Target=373,TargetGroup=374,ValueAssetMap=375,VariableValue=376,AmbientArea=377,BezierPath=378,Coastline=379,CommentBox=380,DistributionCenterMarker=381,FogBank=382,IslandUndiscover=383,Lake=384,MusicArea=385,River=386,WorkAreaPath=387,FeedbackBuildingGroup=388,FeedbackParametersGlobal=389,FeedbackSessionDescription=390,
    FeedbackSessionDescriptionOverwritable=391,TrafficFeedbackClass=392,TrafficFeedbackUnit=393,AnimalParametersGlobal=394,AnimalSessionDescription=395,RiverFeature=399,ActiveTradeFeature=400,AttractivenessFeature=401,BlacklistFeature=402,BuildModeFeature=403,ConstructionAIFeature=404,CoopFeature=405,DayNightFeature=406,DiscoveryFeature=407,EconomyStatisticFeature=408,EcoSystemFeature=409,ElectricityFeature=410,FirstPersonFeature=411,GameSpeedFeature=412,GameUpdateFeature=413,HappinessFeature=414,HarborPropFeature=415,HardFarmsFeature=416,HeatFeature=417,
    HighscoreFeature=418,HostileTakeoverFeature=419,InfluenceFeature=420,IrrigationConfig=421,ItemTransferFeature=422,KontorFeature=423,MilitaryFeature=424,MovementFeature=425,ParticipantRepresentationFeature=426,PassiveTradeFeature=427,PlayerCounterConfig=428,RailwayFeature=429,RealWindFeature=430,ResearchFeature=431,RiverSlotFeature=432,RuinNotificationFeature=433,SelectionFeature=434,SessionTransferFeature=435,SettlementRights=436,SkinDescriptionFeature=437,StreetFeature=438,StreetOverlayFeature=439,TourismFeature=440,TrackingFeature=441,TradeContractFeature=442,
    TradeRouteFeature=443,WeatherFeature=444,WinLoseFeature=445,WorkforceTransferFeature=446,WorldMarketFeature=447,ScenarioItemTradeFeature=448,FlotsamFeature=449,PlaystationActivitiesFeature=450,SeasonFeature=396,Season=397,SeasonPool=398,FertilitySet=451,MapGeneratorInput=452,MapTemplate=453,MineSlotResourceSet=454,RandomIsland=455,ResourceSetCondition=456,CharacterInteractionConfig=457,DiplomacyConfig=458,CityAttractivenessNewsTracker=459,DiplomacyNewsTracker=460,HostileTakeoverNewsTracker=461,IncidentNewsTracker=462,IncomeBalanceNewsTracker=463,
    IslandSettledNewsTracker=464,MilitaryNewsTracker=465,MonumentNewsTracker=466,NeedsSatisfactionNews=467,NeedsSatisfactionNewsTracker=468,NewsTrackerBase=469,ObjectBuildNewsTracker=470,OverallSatisfactionNewsTracker=471,QuestNewsTracker=472,ShipBuiltNewsTracker=473,UnlockNewsTracker=474,WorkforceNewsTracker=475,WorkforceSliderNewsTracker=476,NewsArticleList=477,NewspaperArticle=478,NewspaperBalancing=479,NewspaperImage=480,NewspaperSpecialEditionArticle=481,OnlineMarketBalancing=482,OnlineMarketVisual=483,FirstPartyConfig=484,OnlineConfig=485,PlatformServicesConfig=486,
    Available=487,Computer=488,DifficultySetup=489,GameSetup=490,Human=491,Map=492,RandomMap=493,BannerConfig=494,CampaignSetupUnlocks=495,Chat=496,Quickmatch=497,MultiplayerConfig=498,Godlike=499,ResearchSubcategory=500,BuildingBaseTiles=501,BuildPermit=502,BuildPermitGroup=503,CameraSettings=504,ColorConfig=505,Cost=506,DifficultySettings=507,GlobalConfig=508,GoodValueBalancing=509,GUIConfig=510,InputConfig=511,ItemInfotipTextFeature=512,Locked=513,ObjectPool=514,ProgressBalancing=515,ProgressLevel=516,QuestConfig=517,RewardConfig=518,CreativeModeBalancing=519,
    AttractivenessNotification=520,AudioNotification=521,BaseNotification=522,CampaignNotification=523,CharacterNotification=524,MainNotification=525,NotificationSubtitle=526,OnScreenNotification=527,PalaceNotification=528,SideNotification=529,Notification=530,NotificationConfiguration=531,IncidentBuffConfig=532,IncidentOverlayConfig=533,MaintenanceBarConfig=534,ObjectMenuBlueprintScene=535,ObjectmenuCityInstitutionScene=536,ObjectmenuCommuterHarbourScene=537,ObjectMenuGuildHouseScene=538,ObjectmenuHeader=539,ObjectmenuKontorScene=540,ObjectmenuPalace=541,
    ObjectmenuPierScene=542,ObjectmenuProductionScene=543,ObjectmenuResearchCentreScene=544,ObjectMenuResidenceHappinessSceneConfig=545,ObjectmenuResidenceScene=546,ObjectMenuScenarioRuinScene=547,ObjectmenuShipScene=548,ObjectMenuShipYardScene=549,ObjectmenuVisitorHarborScene=550,DropGoodPopup=551,ObjectMenuCoalOilHarbour=552,ConstructionMenu=553,ShipListConfig=554,ItemCategory=555,ItemFilter=556,ItemKeywords=557,ItemSearchConfig=558,KeywordFilter=559,ProductFilter=560,ProductList=561,ScenarioGameOverScene=562,ScenarioLoadingScene=563,RightClickMenu=564,
    ActiveTradeScene=565,AttractivenessPopup=566,CharacterNotificationScene=567,ChatNotificationScene=568,ConstructionRadialScene=569,CraftingPopup=570,CreateGameScene=571,CreditsScene=572,CursorScene=573,DecisionQuestNarrativeBook=574,DLCPromotionScene=575,DifficultySettingsScene=576,DiplomacyScene=577,DocklandsScene=578,ExpeditionOverviewScene=579,IconInfolayerScene=580,InfluencePopup=581,IslandBarPollutionScene=582,IslandBarScene=583,IslandStorage=584,ItemFiltersScene=585,LoadingScene=586,MinimapScene=587,MonumentScene=588,MPLobbyScene=589,MPQuickMatchLobbyScene=590,
    NavigationMenuScene=591,NewspaperScene=592,OnlineMarketScene=593,OnScreenNotificationScene=594,OptionsScene=595,PauseMenuScene=596,ProfileSelectionScene=597,QuestBookScene=598,QuestTrackerScene=599,RecipeBuildingScene=600,ResearchCentreScene=601,ResourceBarScene=602,SessionScene=603,SessionTradeRouteOverviewScene=604,SessionTradeRoutesScene=605,SessionTradeTransfer=606,ShipMenuRadial=607,SideNotificationsArchive=608,SideNotificationScene=609,StatisticMenu=610,StrategicMapScene=611,TreasureMapScene=612,WorkforceMenu=613,OnScreenIconScene=614,ItemTransferScene=615,
    RubberDotsIcon=616,ScenarioWorkshopScene=617,MonumentEventScene=618,HostileTakeoverScene=619,ScreenCaptureScene=620,CustomizeModeScene=621,TitleScene=622,DesyncScene=623,FilteredSelectionPopup=624,GenericPopup=625,NegotiationPopup=626,TextPopup=627,TextPopupLayoutData=628,ModPopup=629,SettingsMenu=630,StaticHelpConfig=631,StaticHelpTopic=632,TutorialUiElement=633,TutorialUiBalancing=634,ConstructionCategory=635,FontRendering=636,GamepadCursor=637,InfolayerConfig=638,InfoLayerIcon=639,InfoTip=640,InfoTipBalancing=641,InteractionFeedback=642,MainMenuNavigationConfig=643,
    MouseCursor=644,NewspaperEffectIcon=645,PassiveTradeWindow=646,ProductionChain=647,ShipList=648,Startup=649,WorldMapCardConfig=650,WorldMapConfig=651,AmbientMoodProvider=652,Audio=653,AudioLink=654,AudioText=655,GameParameter=656,GlobalSoundEventConfig=657,MetaSoundConfig=658,MusicSoundConfig=659,RequiredSoundBanks=660,RFX=661,RFXList=662,SessionSoundConfig=663,SoundBank=664,SoundEmitter=665,SoundEmitterCommandBarks=666,StateChoice=667,StateGroup=668,SwitchChoice=669,SwitchGroup=670,UISoundConfig=671,WorldMapDynamicSoundEmitter=672,WorldMapSound=673,WwiseStandard=674,
    WwiseTrigger=675,Expedition=676,ExpeditionAttribute=677,ExpeditionDecision=678,ExpeditionEvent=679,ExpeditionEventPool=680,ExpeditionFeature=681,ExpeditionMapOption=682,ExpeditionOption=683,ExpeditionSlot=684,ExpeditionThreat=685,ExpeditionTrade=686,QPCDMultiplerHappiness=687,QPCDMultiplierBase=688,DecisionQuestFixer=689,Objectives=690,PlayerCounterContextPool=691,Quest=692,QuestDynamicPriority=693,QuestLine=694,QuestMain=695,QuestOptional=696,QuestPool=697,RegionRewardPool=698,ResourceRewardPool=699,Reward=700,RewardPool=701,Island=702,Region=703,Session=704,
    TransitionConfig=705,WorldMap=706,Video=707,VideoSubtitle=708,CorporationProfile=709,PlayerLogo=710,Portrait=711,ConstructionAI=712,EventTrader=713,ItemCrafter=714,MilitaryAI=715,Pirate=716,ThirdParty=717,Trader=718,BuyShares=719,Diplomacy=720,ExpeditionUser=721,Highscore=722,Interaction=723,ItemTransferHandler=724,KontorOwner=725,MetaBuffHandler=726,MetaBuildPermits=727,MetaInfluence=728,ParticipantMessageObject=729,ParticipantMessages=730,Profile=731,ProfileCounter=732,UniqueBuildingHandler=733,CraftableItem=734,EffectContainer=735,EffectForward=736,Item=737,
    ItemAction=738,ItemConfig=739,ItemContainer=740,ItemEffect=741,ItemEffectTargetPool=742,ItemReplacementPool=743,ItemSocketSet=744,ItemStartExpedition=745,ItemWithUI=746,SpecialAction=747,VisualEffectWhenActive=748,CameraSequence=749,Achievement=750,AchievementBalancing=751,AchievementReward=752,UplayAction=753,UbisoftChallenge=754,DlcController=755,UplayProduct=756,UplayProductPromotion=757,UplayReward=758,MapGenerator=759,JiraManager=760,Recipe=761,RecipeBuilding=762,RecipeList=763,BombardmentAmmo=764,BuffFactory=765,Distribution=766,EconomyFeature7=767,
    Electrifiable=768,Factory7=769,FactoryBase=770,Fertility=771,FreeAreaProductivity=772,Heated=773,HeatProvider=774,Industrializable=775,IrrigationSource=776,ItemTransfer=777,LogisticNode=778,Maintenance=779,Market=780,ModuleIrrigation=781,MonoCulture=782,Motorizable=783,Palace=784,PalaceMinistry=785,PopulationGroup7=786,PopulationLevel7=787,Postbox=788,Powerplant=789,Product=790,ProductStorageList=791,PublicService=792,Residence7=793,StorageBase=794,TrainStation=795,Transporter7=796,Warehouse=797,Watered=798,GeneralIncidentConfiguration=799,Incident=800,
    IncidentArcticIllness=801,IncidentCommunication=802,IncidentEffectConfiguration=803,IncidentExplosion=804,IncidentFestival=805,IncidentFire=806,IncidentIllness=807,IncidentInfectable=808,IncidentInfluencer=809,IncidentResolver=810,IncidentResolverUnit=811,IncidentResolverUpkeep=812,IncidentRiot=813,AttackableUpgrade=814,AttackerUpgrade=815,Buff=816,BuildingUpgrade=817,CultureSet=818,CultureUpgrade=819,DistributionUpgrade=820,DivingBellUpgrade=821,EcoSystemProviderUpgrade=822,EcoSystemUpgrade=823,FactoryUpgrade=824,HeaterUpgrade=825,IncidentInfectableUpgrade=826,
    IncidentInfluencerUpgrade=827,IndustrializableUpgrade=828,InfluenceSourceUpgrade=829,IrrigationUpgrade=830,ItemContainerUpgrade=831,KontorUpgrade=832,ModuleOwnerUpgrade=833,MonumentUpgrade=834,NewspaperUpgrade=835,PassiveTradeGoodGenUpgrade=836,PierUpgrade=837,PopulationUpgrade=838,PowerplantUpgrade=839,ProjectileUpgrade=840,RepairCraneUpgrade=841,ResidenceUpgrade=842,ResourceUpgrade=843,ShipyardUpgrade=844,TradeShipUpgrade=845,UpgradeList=846,VehicleUpgrade=847,VisitorHarborUpgrade=848,VisitorUpgrade=849,WarehouseUpgrade=850,TextSourceFormatting=851,RatingAdjacentBlocks=852,
    RatingBlockRegularity=853,RatingBuildableWithinRadius=854,RatingCityBlockOverride=855,RatingCompactness=856,RatingConnectorDistanceToPipe=857,RatingDistance=858,RatingFragmentation=859,RatingFreeformInnerRatio=860,RatingFreeStanding=861,RatingHarborConnected=862,RatingHarborDefense=863,RatingHarborOffice=864,RatingHindersBlockExpansions=865,RatingInsideTiles=866,RatingNearestBuilding=867,RatingNeighborTiles=868,RatingNotIrrigatedTiles=869,RatingOverwrittenBlocks=870,RatingProductionChainProximity=871,RatingProvideBoosterCoverage=872,RatingProvideLogisticCoverage=873,
    RatingProvidePublicCoverage=874,RatingPublicCoverage=875,RatingPublicOverlap=876,RatingStreetPointsToWarehouse=877,RatingSubRect=878,GlobalConstructionAIBalancing=879,PlacementScore=880,OnlineEvent=881,MonumentEvent=882,MonumentEventCategory=883,Test234=884,Test345=885,Test456=886,TestVisibility=887,TestVisibilityACA=888,AttractivenessConsoleScene=889,NewspaperConsoleScene=890,SessionTradeRouteConsoleScene=891,StrategicMapConsoleScene=892,SystemPopupConsoleScene=893,MonumentConsoleScene=894,RuinedStateBalancing=895,TransferGoodsConsoleScene=896,IslandDetailConsoleScene=897,
    GamepadButtonPromptScene=898,WorkforceConsoleScene=899,CulturalBuildingPopupConsoleScene=900,ObjectMenuShipYardConsoleScene=901,ConsoleOptionScene=902,AdvancedDifficultiesConsoleScene=903,MPLobbyConsoleScene=904,DLCOverviewConsoleScene=905,DLCPromotionPopupConsoleScene=906,ResidenceUpgradeFeature=907,BuildModeBalancing=908,ErrorMessageBalancing=909,SelectionsBalancing=910,TargetBalancing=911,GamepadWorldmapConfig=912,VirtualKeyboardBalancing=913,PlatformBalancing=914,ButtonPromptAppearanceConfig=915,GamepadButtonMapping=916,GamepadConfig=917,GamepadVibrationEffect=918,
    ScenarioBalancing=919,ScenarioMetaInfo=920,ScenarioMetaInfoInternal=921,ScenarioSelectionMarker=922,ScenarioCurrencyFixer=923,ScenarioWorkshopItem=924,ScenarioWorkshopPackage=925}

-- Works for all properties and in all loaded sessions. Provide userdata or OID, and the name or ID of the property.
-- true or false, nil if the object or property does not exist
local function HasProperty(userdata,Property,OID)
  local PropertyID = type(Property)=="number" and Property or g_LTL_Native_Serp.PropertiesStringToID[Property]
  if OID==nil and userdata~=nil then
    OID = g_LTL_Native_Serp.get_OID(userdata)
  end
  OID = g_LTL_Native_Serp.ToOID(OID)
  if PropertyID==nil or OID==nil then
    return nil
  end
  local properties = ext.objects.properties(OID)
  if properties==nil then
    return nil
  end
  return properties[PropertyID]==true
end
local function HasWalking(OID,userdata)
  return g_LTL_Native_Serp.HasProperty(userdata,"Walking",OID)
end
local function HasCommandQueue(OID,userdata)
  return g_LTL_Native_Serp.HasProperty(userdata,"CommandQueue",OID)
end
local function HasAttacker(OID,userdata)
  return g_LTL_Native_Serp.HasProperty(userdata,"Attacker",OID)
end
local function HasAttackable(OID,userdata) -- we can not check if and by what it can be attacked though
  return g_LTL_Native_Serp.HasProperty(userdata,"Attackable",OID)
end
local function HasBombarder(OID,userdata) -- most likely also means it is an airship
  return g_LTL_Native_Serp.HasProperty(userdata,"Bombarder",OID)
end
local function NeedsBuildPermit(OID,GUID)
  GUID = GUID or OID~=nil and g_LTL_Native_Serp.GetGameObjectPath(OID,"GUID")
  return ts.BuildPermits.GetNeedsBuildPermit(GUID)
end

-- Any buff: from items in guildhouse/townhall/ship, addUpgrade and also status effects of projectiles.
-- returns how often the buff is there, or false
-- A chain of status effects is only found with the GUID of the step that is currently active.
local function HasBuff(OID,BuffGUID)
  OID = g_LTL_Native_Serp.ToOID(OID)
  local count = 0
  for _,GUID in ipairs(OID~=nil and ext.objects.buffs(OID) or {}) do
    if GUID==BuffGUID then
      count = count + 1
    end
  end
  return count>0 and count
end

-- list of the ModIDs of all active mods, including submods
local function GetActiveMods()
  local ModIDs = {}
  for _,mod in ipairs(logged("GetActiveMods",ext.mods()) or {}) do
    table.insert(ModIDs,mod.ModID)
  end
  return ModIDs
end

-- ##################################################################################################################
-- ##################################################################################################################

local available,reason = ext.available()

g_LTL_Native_Serp = {
  -- false and a reason if the extension does not run (eg. NativeModBase is missing). Most Anno functions do not work then.
  Available = available==true,
  Reason = reason,

  -- general lua helpers
  replace_chars_for_Name = replace_chars_for_Name,
  TableToFormattedString = TableToFormattedString,
  deepcopy = deepcopy,
  table_len = table_len,
  table_contains_value = table_contains_value,
  mysplit = mysplit,
  myreplace = myreplace,
  myround = myround,
  my_to_type = my_to_type,
  MergeMapsDeep = MergeMapsDeep,
  weighted_random_choices = weighted_random_choices,
  random_choice = random_choice,
  tables_equal = tables_equal,
  myeval = myeval,
  SortFnBigToSmall = SortFnBigToSmall,
  pairsByKeys = pairsByKeys,
  comma_value = comma_value,
  GetOS = GetOS,
  GetPairAtIndSortedKeys = GetPairAtIndSortedKeys,
  argstotext = argstotext,

  -- technical Anno1800 helpers
  modlog = modlog,
  log_error = log_error,
  start_thread = start_thread,
  run_now = run_now,
  waitForTimeDelta = waitForTimeDelta,
  StopAllThreads = StopAllThreads,
  WasNewGameJustStarted = WasNewGameJustStarted,
  IsHuman = IsHuman,
  ToTextembed = ToTextembed,
  SplitNumberFromName = SplitNumberFromName,
  AddToNameInvisible = AddToNameInvisible,
  GetNameInvisible = GetNameInvisible,
  play_random_sound = play_random_sound,

  -- ID Converter
  AreatableToAreaID = AreatableToAreaID,
  AreaIDToAreatable = AreaIDToAreatable,
  ToOID = ToOID,
  OIDtableToOID = OIDtableToOID,
  OIDToOIDtable = OIDToOIDtable,
  get_OID = get_OID,

  -- Some constants
  PIDs = {
    Human0={PID=0,GUID=41},Human1={PID=1,GUID=600069},Human2={PID=2,GUID=600070},Human3={PID=3,GUID=42},
    General_Enemy={PID=9,GUID=44},Neutral={PID=8,GUID=34},Third_party_01_Queen={PID=15,GUID=75},
    Second_ai_01_Jorgensen={PID=25,GUID=47},Second_ai_02_Qing={PID=26,GUID=79},Second_ai_03_Wibblesock={PID=27,GUID=80},
    Second_ai_04_Smith={PID=28,GUID=81},Second_ai_05_OMara={PID=29,GUID=82},Second_ai_06_Gasparov={PID=30,GUID=83},
    Second_ai_07_von_Malching={PID=31,GUID=11},Second_ai_08_Gravez={PID=32,GUID=48},Second_ai_09_Silva={PID=33,GUID=84},
    Second_ai_10_Hunt={PID=34,GUID=85},Second_ai_11_Mercier={PID=64,GUID=220},
    Third_party_03_Pirate_Harlow={PID=17,GUID=73},Third_party_04_Pirate_LaFortune={PID=18,GUID=76},
    Third_party_02_Blake={PID=16,GUID=45},Third_party_06_Nate={PID=22,GUID=77},Third_party_05_Sarmento={PID=19,GUID=29},
    Third_party_07_Jailor_Bleakworth={PID=23,GUID=46},Third_party_08_Kahina={PID=24,GUID=78},Africa_Ketema={PID=80,GUID=119051},Arctic_Inuit={PID=72,GUID=237},
    Scenario3_Editor={GUID=100131,PID=117},Scenario3_Challenger1={GUID=100132,PID=118},Scenario3_Challenger2={GUID=100938,PID=119},
    Scenario3_Challenger3={GUID=100939,PID=120},Scenario3_Challenger4={GUID=101507,PID=121},Scenario3_Challenger5={GUID=101508,PID=122},
    Scenario3_Challenger6={GUID=101509,PID=123},Scenario3_Challenger7={GUID=101517,PID=124},Scenario3_Challenger8={GUID=101518,PID=125},
    Scenario3_Challenger9={GUID=101519,PID=126},Scenario3_Challenger10={GUID=101520,PID=127},Scenario3_Challenger11={GUID=101521,PID=128},
    Scenario3_Challenger12={GUID=101522,PID=129},Scenario3_Eli={GUID=103130,PID=136},Scenario3_Ketema={GUID=103129,PID=137},
    Scenario3_Archie={GUID=103131,PID=138},Scenario_Item_Trader={GUID=4387,PID=139},Scenario3_Queen={GUID=101523,PID=130},
    
    -- ={PID=,GUID=},={PID=,GUID=},={PID=,GUID=},
  },
  ShipNameGUIDs = { -- eg to choose a random name via lua g_LTL_Native_Serp.weighted_random_choices(g_LTL_Native_Serp.ShipNameGUIDs, 1)[1] (SetName("") does not work, although it should generate a random name...)
    [2302]=1,[2303]=1,[2304]=1,[2305]=1,[2306]=1,[2307]=1,[2308]=1,[2309]=1,[2310]=1,[2311]=1,[2312]=1,[2313]=1,[2314]=1,
    [2315]=1,[2316]=1,[2317]=1,[2318]=1,[2319]=1,[10715]=1,[10716]=1,[10717]=1,[10718]=1,[10719]=1,[10720]=1,[10721]=1,
    [10722]=1,[10723]=1,[10724]=1,[10725]=1,[10726]=1,[10727]=1,[10728]=1,[10729]=1,[10730]=1,[10731]=1,[10732]=1,[10733]=1,
    [10734]=1,[10735]=1,[10736]=1,[10737]=1,[10738]=1,[10739]=1,[10740]=1,[10741]=1,[10742]=1,[10743]=1,[10744]=1,[10745]=1,
    [10746]=1,[10747]=1,[10748]=1,[10749]=1,[10750]=1,[10751]=1,[10752]=1,[10753]=1,[10754]=1,[10755]=1,[10756]=1,[10757]=1,
    [10758]=1,[10759]=1,[10760]=1,[10761]=1,[10762]=1,[10763]=1,[10764]=1,[10765]=1,[10766]=1,[10767]=1,[10768]=1,[10769]=1,
    [10770]=1,[10771]=1,[10772]=1,[10773]=1,[10774]=1,[10775]=1,[10776]=1,[10777]=1,[10778]=1,[10779]=1,[10780]=1,[10781]=1,
    [10782]=1,[10783]=1,[10784]=1,[10785]=1,[10786]=1,[10787]=1,[10788]=1,[10789]=1,[10790]=1,[10791]=1,[10792]=1,[10793]=1,
    [10794]=1,[10795]=1,[10796]=1,[10797]=1,[10798]=1,[10799]=1,[10800]=1,[10801]=1,[10802]=1,[10803]=1,[10804]=1,[10805]=1,
    [10806]=1,[10807]=1,[10808]=1,[10809]=1,[10810]=1,[10811]=1,[10812]=1,[10813]=1,[10814]=1,[20495]=1,[20496]=1,[20497]=1,
    [20498]=1,[20499]=1,[20500]=1,[20501]=1,[20502]=1,[20503]=1,[20504]=1,[20505]=1,[20506]=1,[20507]=1,[20508]=1,[20509]=1,
    [20510]=1,[20511]=1,[20512]=1,[20513]=1,[20514]=1,[20515]=1,[20516]=1,[20517]=1,[20518]=1,[20519]=1,[20520]=1,[20521]=1,
    [20522]=1,[20523]=1,[20524]=1,[20525]=1,[20526]=1,[20527]=1,[20528]=1,[20529]=1,[20530]=1,[20531]=1,[20532]=1,[20533]=1,
    [20534]=1,[20535]=1,[20536]=1,[20537]=1,[20538]=1,[20539]=1,[20540]=1,[20541]=1,[20542]=1,[20543]=1,[20544]=1,[20545]=1,
    [20546]=1,[20547]=1,[20548]=1,[20549]=1,[20550]=1,[20551]=1,[20552]=1,[20553]=1,[20554]=1,[20555]=1,[20556]=1,[20557]=1,
    [20558]=1,[20559]=1,[20560]=1,[20561]=1,[20562]=1,[20563]=1,[20564]=1,[20565]=1,[20566]=1,[20567]=1,[20568]=1,[20569]=1,
    [20570]=1,[20571]=1,[20572]=1,[20573]=1,[20574]=1,[20575]=1,[20576]=1,[20577]=1,[20578]=1,[20579]=1,[20580]=1,[20581]=1,
    [20582]=1,[20583]=1,[20584]=1,[20585]=1,[20586]=1,[20587]=1,
  },
  Languages = {[0]="English",[1]="French",[2]="Polish",[3]="Russian",[4]="Spanish",[5]="German",[6]="Chinese",[7]="Taiwanese",[8]="Japanese",[9]="Korean",[10]="Italian"},
  -- GetTopLevelDiplomacyStateTo only returns 0 to 3. to check CeaseFire/NonAttack use GetCheckDiplomacyStateTo
  DiplomacyState = {War=0,Peace=1,TradeRights=2,Alliance=3,CeaseFire=4,NonAttack=5}, -- from datasets.xml
   -- for StatisticsMenu UIState = 176, for ships it is 119 (it is called RefGuid in infotips for whatever reason), get them eg with adding your log function to table event.OnLeaveUIState and log the one paramater of this function
  -- CompynaMenu (hitting on your profile) is UIState = 0, diplomenu=29, TradeRoutemenu is 165 or 177, ESC Menü 132, Optionsmenü 129, Annopedia 174, EinflussFenster ist 52, Stadt Attraktivität ist 3, 
    -- buildings (hängt vom GUIType ab): 116 Bauernhaus, 103 Marktplatz, 102 Kontor/Lagerhaus,97 handelskammer UI, 113 Kirche, 120 Werft, 192/193 oder 194 ist Movie beenden
  -- RefOid = 0 for whole menus , for ships/buildings: g_LTL_Native_Serp.get_OID(session.getSelectedFactory()) 
  
  -- related to GUIType , but not the same like UIState from datasets.xml. There is no datasets.xml for this
   -- but it is the thing returned from event.OnLeaveUIState and used eg for GetCoopPeersAtMarker
  -- TODO vervollständigen
  UITypeState = {Statistics=176,Shipyard=120},

  -- Reading the game
  DoForSessionGameObject = DoForSessionGameObject,
  GetVectorGuidsFromSessionObject = GetVectorGuidsFromSessionObject,
  GetFertilitiesOrLodesFromArea = GetFertilitiesOrLodesFromArea,
  GetCoopPeersAtMarker = GetCoopPeersAtMarker,
  GetEffectivities = GetEffectivities,
  GetItemOrBuffEffectTargets = GetItemOrBuffEffectTargets,
  GetAssetCosts = GetAssetCosts,
  GetGameObjectPath = GetGameObjectPath,
  GetActiveQuestInstances = GetActiveQuestInstances,
  GetCurrentSessionObjectsFromLocaleByProperty = GetCurrentSessionObjectsFromLocaleByProperty,
  GetActiveMods = GetActiveMods,

  -- Trickster Anno Helpers
  _CheckTextEmbedCall = CheckTextEmbedCall, -- internal use!
  DestroyGUIDByLocal = DestroyGUIDByLocal,
  EventOnObjectDeletionConfirmed = EventOnObjectDeletionConfirmed,
  _OnObjectDeletionConfirmed = _OnObjectDeletionConfirmed, -- internal use!
  ChangeGUIStateIf = ChangeGUIStateIf,

  -- CheckObjectHelpers
  IsUserdataValid = IsUserdataValid,
  HasProperty = HasProperty,
  PropertiesStringToID = PropertiesStringToID,
  HasWalking = HasWalking,
  HasCommandQueue = HasCommandQueue,
  HasAttacker = HasAttacker,
  HasAttackable = HasAttackable,
  HasBombarder = HasBombarder,
  NeedsBuildPermit = NeedsBuildPermit,
  HasBuff = HasBuff,
}

if not g_LTL_Native_Serp.Available then
  g_LTL_Native_Serp.modlog("The Lua Extension (Serp) does not run: "..tostring(reason),ModID)
  print(ModID..": the Lua Extension (Serp) does not run: "..tostring(reason))
end

-- One small check per tick for calls from textembeds.
local function start_textembed_check()
  g_LTL_Native_Serp.start_thread("textembed check_nodouble_NoStopGameLeft",ModID,function()
    while true do
      xpcall(g_LTL_Native_Serp._CheckTextEmbedCall,g_LTL_Native_Serp.log_error)
      coroutine.yield()
    end
  end)
end
start_textembed_check()
if event~=nil and event.OnSessionEnter~=nil then -- coroutines can be lost when a game is loaded
  table.insert(event.OnSessionEnter,function()
    pcall(start_textembed_check)
  end)
end
