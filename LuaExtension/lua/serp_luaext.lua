-- Serp_LuaExtension: adds to Lua what only the game's Python offered so far, and functions of our own.
-- Ergebnis: globale Tabelle g_LuaExt_Serp. Nutzung und Grenzen stehen in README.md.
-- Errors: functions return nil and a message. Only a wrong event name or a missing requirement raises an error.
if g_LuaExt_Serp and g_LuaExt_Serp.version then return g_LuaExt_Serp end   -- keep one set of subscriptions on reload

local ext = { version = 17 }
local pack, unpack = string.pack, string.unpack

function ext.on_error(where, message)   -- replace it to use your own log
    print("[LuaExt] " .. where .. ": " .. tostring(message))
end
local forget = {}   -- functions that drop what belongs to the game that has just ended. Lua itself survives loading

----------------------------------------------------------------------
-- DLL
----------------------------------------------------------------------
local dll = {}
local function load_dll()
    if dll.ext_info then return true end
    local tries = {
        -- Only the copy NativeModBase has already loaded: it asks the player first, and it owns the events.
        -- So no search in the mods folder here, that would load the file even after a "no".
        "serp_luaext.asi", "serp_luaext.dll",
    }
    if g_LuaExt_Serp_Dir then tries[3] = g_LuaExt_Serp_Dir .. "serp_luaext.dll" end   -- for tests
    local reasons = {}
    for _, path in ipairs(tries) do
        local found = {}
        for _, name in ipairs{ "ext_info", "ext_write", "ext_call", "ext_read", "ext_watch", "ext_event", "ext_objects",
            "ext_text", "ext_peers", "ext_send", "ext_look", "ext_context", "ext_owner",
            "ext_popup", "ext_label", "ext_notify", "ext_route", "ext_quiet", "ext_spawn", "ext_notice", "ext_trigger", "ext_game" } do
            local f, why = package.loadlib(path, name)
            if not f then found = nil reasons[#reasons + 1] = path .. ": " .. tostring(why):gsub("%s+$", "") break end
            found[name] = f
        end
        if found then
            local version = found.ext_info()
            if version == ext.version then dll = found return true end
            reasons[#reasons + 1] = path .. (version and ": wrong version" or ": unknown game version")
        end
    end
    return nil, "NativeModBase has not loaded serp_luaext.asi. It must be installed, the game restarted and the module allowed ("
        .. table.concat(reasons, "; ") .. ")"
end

----------------------------------------------------------------------
-- Python part, runs in its own module inside the game's Python
----------------------------------------------------------------------
local SOURCE = [==[
import _struct, builtins, sys
from _collections import deque
_main = sys.modules['__main__'].__dict__
if '_objects' not in globals():        # survives a second installation
    _objects, _last, _handlers, _queue, _lost, _user = {}, [0], {}, deque(), [0], {}
_LIMIT = 4096

def _enc(v, out, depth=0):
    if depth > 32: raise ValueError('nested too deeply')
    if v is None: out.append(b'n')
    elif v is True: out.append(b't')
    elif v is False: out.append(b'f')
    elif type(v) is int and -2**63 <= v < 2**64:
        out.append(b'i' + _struct.pack('<Q', v & (2**64 - 1)))      # Lua integers are signed, same bits
    elif isinstance(v, float): out.append(b'd' + _struct.pack('<d', v))
    elif isinstance(v, (str, bytes)) or type(v) is int:
        b = v if isinstance(v, bytes) else str(v).encode('utf-8', 'replace')
        out.append(b's' + _struct.pack('<I', len(b)) + b)
    elif isinstance(v, (list, tuple, set, frozenset)):
        out.append(b'l' + _struct.pack('<I', len(v)))
        for x in list(v): _enc(x, out, depth + 1)
    elif isinstance(v, dict):
        out.append(b'm' + _struct.pack('<I', len(v)))
        for k, x in list(v.items()): _enc(k, out, depth + 1); _enc(x, out, depth + 1)
    else:                              # anything else stays here, Lua gets a handle
        _last[0] += 1
        _objects[_last[0]] = v
        try: text = str(v)
        except Exception: text = type(v).__name__
        b = text.encode('utf-8', 'replace')
        out.append(b'o' + _struct.pack('<QI', _last[0], len(b)) + b)

def _dec(b, p):
    t = b[p:p + 1]; p += 1
    if t == b'n': return None, p
    if t == b't': return True, p
    if t == b'f': return False, p
    if t == b'i': return _struct.unpack_from('<q', b, p)[0], p + 8
    if t == b'd': return _struct.unpack_from('<d', b, p)[0], p + 8
    if t in (b's', b'r'):
        n = _struct.unpack_from('<I', b, p)[0]; p += 4
        s = b[p:p + n].decode('utf-8', 'surrogateescape')
        return (_resolve(s) if t == b'r' else s), p + n
    n = _struct.unpack_from('<I', b, p)[0]; p += 4
    if t == b'l':
        r = []
        for _ in range(n): v, p = _dec(b, p); r.append(v)
        return r, p
    if t == b'm':
        r = {}
        for _ in range(n): k, p = _dec(b, p); r[k], p = _dec(b, p)
        return r, p
    raise ValueError('bad request')

def _static(v, name):                  # static property of the game: normal access fails there
    for c in type(v).__mro__:
        s = c.__dict__.get(name)
        if s is not None: return s if type(s).__name__ == 'pybind11_static_property' else None

def _attr(v, name):
    s = _static(v, name)
    if s is None: return getattr(v, name)
    try: return s.fget()
    except TypeError: return s.fget(v)

def _resolve(path):
    names = path.split('.')
    first = names[0]
    if first[:1] == '#': v = _objects[int(first[1:])]
    elif first in _main: v = _main[first]
    elif hasattr(builtins, first): v = getattr(builtins, first)
    else: v = __import__(first)
    for name in names[1:]: v = _attr(v, name)
    return v

def _split(path):
    owner, dot, name = path.rpartition('.')
    if not dot: raise ValueError('a path like object.name is needed')
    return _resolve(owner), name

def _plain(v): return v if v is None or isinstance(v, (int, float, str)) else str(v)

def _handler(name):
    def handler(*args):                # must never raise: the game's error path is not proven
        try:
            if len(_queue) < _LIMIT: _queue.append([name] + [_plain(a) for a in args])
            else: _lost[0] += 1
        except Exception: _lost[0] += 1
    return handler

def _watch(name, queued):
    # Reading the attribute subscribes in the game. A fresh read also repairs a list the game has replaced.
    handlers = getattr(_main['gameevents'], name)
    if queued:
        h = _handlers.get(name) or _handlers.setdefault(name, _handler(name))
        if h not in handlers: handlers.append(h)
    return True

def _unwatch(name):
    h = _handlers.get(name)
    if h:
        handlers = getattr(_main['gameevents'], name)
        while h in handlers: handlers.remove(h)
    return True

def _poll(limit):
    r = []
    while _queue and len(r) < limit: r.append(_queue.popleft())
    return r, _lost[0]

def _run(code):
    for k, v in _main.items():
        if k[:2] != '__': _user[k] = v
    _user['result'] = None
    exec(code, _user)
    return _user['result']

def _set(path, value):
    owner, name = _split(path)
    s = _static(owner, name)
    if s is None: setattr(owner, name, value)
    else: s.fset(value)
    return True

def _release(ids):
    for i in ids: _objects.pop(i, None)

_ops = {'call': lambda path, args: _resolve(path)(*args), 'get': _resolve, 'set': _set, 'run': _run,
        'watch': _watch, 'unwatch': _unwatch, 'poll': _poll, 'release': _release}

def dispatch(data):
    try:
        request = _dec(data, 0)[0]
        out = [b'K']
        _enc(_ops[request[0]](*request[1:]), out)
        return b''.join(out)
    except BaseException as e:         # includes SystemExit, nothing may escape into the game
        return ('E%s: %s' % (type(e).__name__, e)).encode('utf-8', 'replace')
]==]

local Handle = {}          -- metatable of Python objects
local Args = {}            -- metatable of argument lists: t.n counts nil as well
local function args(...) return setmetatable(table.pack(...), Args) end
local released = {}        -- handles collected by Lua, told to Python with the next request

local function encode(v, out, depth)
    if depth > 32 then error("table is nested too deeply or contains itself", 0) end
    local t = math.type(v) or type(v)
    if t == "nil" then out[#out + 1] = "n"
    elseif t == "boolean" then out[#out + 1] = v and "t" or "f"
    elseif t == "integer" then out[#out + 1] = pack("<c1i8", "i", v)
    elseif t == "float" then out[#out + 1] = pack("<c1d", "d", v)
    elseif t == "string" then out[#out + 1] = pack("<c1s4", "s", v)
    elseif t == "table" and getmetatable(v) == Handle then out[#out + 1] = pack("<c1s4", "r", rawget(v, "path"))
    elseif t == "table" then
        local n, size = 0, getmetatable(v) == Args and v.n or #v
        for _ in pairs(v) do n = n + 1 end
        if getmetatable(v) == Args or n == size then
            out[#out + 1] = pack("<c1I4", "l", size)
            for i = 1, size do encode(v[i], out, depth + 1) end
        else
            out[#out + 1] = pack("<c1I4", "m", n)
            local keys = {}
            for k in pairs(v) do keys[#keys + 1] = k end
            table.sort(keys, function(a, b)   -- same bytes on every computer
                if type(a) == type(b) and (type(a) == "number" or type(a) == "string") then return a < b end
                return type(a) < type(b)
            end)
            for _, k in ipairs(keys) do encode(k, out, depth + 1) encode(v[k], out, depth + 1) end
        end
    else error("cannot pass a " .. t .. " to Python", 0) end
end

-- plain: data from another computer. It must not contain handles, their release would hit Python objects of this one.
local function decode(s, p, plain)
    local t = s:sub(p, p)
    p = p + 1
    if t == "n" then return nil, p end
    if t == "t" then return true, p end
    if t == "f" then return false, p end
    if t == "i" then return unpack("<i8", s, p) end
    if t == "d" then return unpack("<d", s, p) end
    if t == "s" then return unpack("<s4", s, p) end
    if t == "o" and not plain then
        local id, text
        id, text, p = unpack("<I8s4", s, p)
        return setmetatable({ id = id, path = "#" .. id, text = text }, Handle), p
    end
    local n, k, v
    n, p = unpack("<I4", s, p)
    local r = {}
    if t == "l" then
        for i = 1, n do r[i], p = decode(s, p, plain) end
    elseif t == "m" then
        for _ = 1, n do
            k, p = decode(s, p, plain)
            v, p = decode(s, p, plain)
            if k ~= nil then r[k] = v end
        end
    else error("bad answer", 0) end
    return r, p
end

-- String <-> integers, because the DLL touches integers only.
local function write(data)
    dll.ext_write(0)
    for p = 1, #data, 128 do
        local part = data:sub(p, p + 127)
        local words = (#part + 7) // 8
        local size = #part
        part = part .. ("\0"):rep(words * 8 - size)
        local t = { unpack("<" .. ("i8"):rep(words), part) }
        t[words + 1] = nil   -- unpack also returns the next position
        if not dll.ext_write(size, table.unpack(t)) then return nil, "request is too large" end
    end
    return true
end
local function read(size)
    local parts = {}
    for p = 0, size - 1, 128 do
        local t = table.pack(dll.ext_read(p))
        parts[#parts + 1] = pack("<" .. ("i8"):rep(t.n), table.unpack(t, 1, t.n))
    end
    return table.concat(parts):sub(1, size)
end
-- One request to Python
local function transfer(kind, data)
    local ok, why = write(data)
    if not ok then return nil, why end
    local status, size = dll.ext_call(kind)
    if status == -1 then return nil, "the game's Python is not running" end
    if not status or status < 0 then return nil, "the DLL refused the request" end
    local answer = read(size)
    if status == 0 then return nil, answer end
    return answer
end

local installed
local function request(...)
    local ok, why = load_dll()
    if not ok then return nil, why end
    if not installed then
        ok, why = transfer(1, SOURCE)
        if not ok then return nil, why end
        installed = true
    end
    if #released > 0 then
        local ids = released
        released = {}
        request("release", ids)
    end
    local out = {}
    ok, why = pcall(encode, args(...), out, 0)
    if not ok then return nil, why end
    local answer
    answer, why = transfer(2, table.concat(out))
    if not answer then return nil, why end
    if answer:sub(1, 1) ~= "K" then return nil, answer:sub(2) end
    return (decode(answer, 2))
end

----------------------------------------------------------------------
-- ext.python: the only way to anything that belongs to the game's Python.
-- No second name for single functions here. Functions of our own go directly into ext.
----------------------------------------------------------------------
local python = {}
ext.python = python
-- Path: name in the game's Python, for example "utils.getPauseTime" or "Anno6.LogLevel.Error"
function python.call(path, ...) return request("call", path, args(...)) end
function python.get(path) return request("get", path) end
function python.set(path, value) return request("set", path, value) end
function python.run(code) return request("run", code) end   -- returns the Python variable "result"
-- Names a Python value without fetching it, for enum arguments
function python.ref(path) return setmetatable({ path = path, text = path }, Handle) end

local methods = {}
function methods:get(name) return python.get(self.path .. "." .. name) end
function methods:set(name, value) return python.set(self.path .. "." .. name, value) end
function methods:call(name, ...) return python.call(self.path .. "." .. name, ...) end
Handle.__index = methods
Handle.__tostring = function(h) return "Python: " .. tostring(rawget(h, "text")) end
Handle.__gc = function(h)
    local id = rawget(h, "id")
    if id then released[#released + 1] = id end
end

----------------------------------------------------------------------
-- ext.objects: all objects of the loaded sessions, any owner. Only reads. See docs/object-list.md.
----------------------------------------------------------------------
local objects = {}
ext.objects = objects
local REASONS = {
    [-2] = "the DLL refused the request",
    [-3] = "not possible at this moment, call it from system.start",   -- the game has not given this thread its scripting role
    [-4] = "session is not loaded",
    [-5] = "the game is changing its object lists, try again next tick",
    [-6] = "unexpected data in the object lists",
    [-7] = "not enough memory",
    [-8] = "the mod Serp_LuaExtension is not active or another mod has changed its window",
}
local function integer(v, name, low, high)
    local i = math.type(v) and math.tointeger(v)
    if not i or i < low or i > high then
        error(name .. " must be a whole number from " .. low .. " to " .. high, 0)
    end
    return i
end
-- number, list or nil -> list
local function numbers(v, name, high)
    if v == nil then return {} end
    if type(v) ~= "table" then return { integer(v, name, 0, high) } end
    if #v == 0 then error(name .. " is an empty list", 0) end   -- would otherwise mean "all"
    local r = {}
    for i = 1, #v do r[i] = integer(v[i], name, 0, high) end
    return r
end
local KNOWN = { SessionGUID = true, GUID = true, Owner = true, AreaID = true, AllStates = true, Property = true }
local function filter(f)
    if f == nil then f = {} elseif type(f) ~= "table" then error("filter must be a table", 0) end
    for k in pairs(f) do if not KNOWN[k] then error("unknown filter " .. tostring(k), 0) end end
    local session = f.SessionGUID == nil and 0 or f.SessionGUID == "all" and -1 or integer(f.SessionGUID, "SessionGUID", 1, 0xFFFFFFFF)
    local area = f.AreaID == nil and -1 or integer(f.AreaID, "AreaID", 0, 0xFFFF)
    local guids, owners = numbers(f.GUID, "GUID", 0xFFFFFFFF), numbers(f.Owner, "Owner", 0xFFFF)
    local properties = numbers(f.Property, "Property", 0xFFFF)
    local out = { pack("<i8i4I4I4I4I4I4", session, area, f.AllStates and 0xFFFFFFFF or 1, #guids, #owners, #properties, 0) }
    for _, list in ipairs{ guids, owners, properties } do
        for _, v in ipairs(list) do out[#out + 1] = pack("<I4", v) end
    end
    return table.concat(out)
end
local function ask(kind, data)
    local ok, why = load_dll()
    if not ok then return nil, why end
    ok, why = write(data)
    if not ok then return nil, why end
    local status, size = dll.ext_objects(kind)
    if status ~= 1 then return nil, REASONS[status] or REASONS[-2] end
    return size
end
-- {SessionGUID, GUID, Owner, AreaID, Property, AllStates}, all optional -> list, or nil and the reason
function objects.list(f)
    local ok, data = pcall(filter, f)
    if not ok then return nil, data end
    local size, why = ask(0, data)
    if not size then return nil, why end
    data = read(size)
    local r = {}
    for p = 1, size, 40 do
        local o = {}
        o.OID, o.GUID, o.SessionGUID, o.Owner, o.Kind, o.SessionID, o.AreaID, o.x, o.y, o.z, o.Flags =
            unpack("<i8I4I4I2I2I2I2fffI4", data, p)
        o.ObjectID, o.IslandID, o.AreaIndex = o.OID & 0xFFFFFFFF, o.AreaID >> 6 & 0x7F, o.AreaID >> 13
        r[#r + 1] = o
    end
    return r
end
-- Same filter, only the number. Much faster than #list for many objects.
function objects.count(f)
    local ok, data = pcall(filter, f)
    if not ok then return nil, data end
    local size, why = ask(0, data)
    if not size then return nil, why end
    return size // 40
end
-- Loaded sessions: { SessionID, SessionGUID, Shown }, sorted by SessionID
function objects.sessions()
    local size, why = ask(1, "")
    if not size then return nil, why end
    local r, data = {}, read(size)
    for p = 1, size, 16 do
        local id, shown, guid = unpack("<I4I4i8", data, p)
        r[#r + 1] = { SessionID = id, SessionGUID = guid, Shown = shown == 1 }
    end
    table.sort(r, function(a, b) return a.SessionID < b.SessionID end)
    return r
end
-- OIDs of preplaced objects are negative in Lua. Text expressions need the positive form.
function objects.oidText(oid)
    if oid >= 0 then return ("%d"):format(oid) end
    local tenth = (oid >> 1) // 5   -- unsigned division by ten
    return ("%d%d"):format(tenth, oid - tenth * 10)
end

----------------------------------------------------------------------
-- Looking up single things in the running game. Only reads. See docs/functions.md
----------------------------------------------------------------------
-- kind as in luaext.c, answer: list of integers, or text. false if the asked thing does not exist.
local function look(kind, value, as_text)
    local ok, why = load_dll()
    if not ok then return nil, why end
    local status, size = dll.ext_look(kind, value)
    if status == 0 then return false end
    if status ~= 1 then
        return nil, status == -4 and "not available before a game is loaded" or status == -6 and "unexpected data in the game"
            or REASONS[status] or REASONS[-2]
    end
    local data = read(size)
    if as_text then return data end
    local r = {}
    for p = 1, size, 8 do r[#r + 1] = unpack("<i8", data, p) end
    return r
end
local function set_of(list)
    local r = {}
    for _, v in ipairs(list) do r[v] = true end
    return r
end
local function guid_argument(v) return pcall(integer, v, "GUID", 1, 0x7FFFFFFF) end

-- Both by property number, as in session.getObjectGroupByProperty: objects.properties(oid)[289] -> true or nil
-- nil and the reason if there is no such object
function objects.properties(oid)
    local ok, value = pcall(integer, oid, "OID", math.mininteger, math.maxinteger)
    if not ok then return nil, value end
    local r, why = look(4, value)
    if not r then return nil, why or "object does not exist" end
    return set_of(r)
end
-- GUIDs of all buffs (items, sets, policies, status effects ...) acting on the object, sorted. {} if there are none.
function objects.buffs(oid)
    local ok, value = pcall(integer, oid, "OID", math.mininteger, math.maxinteger)
    if not ok then return nil, value end
    local r, why = look(5, value)
    if not r then return nil, why or "object does not exist" end
    table.sort(r)
    return r
end

local assets = {}
ext.assets = assets
local function asset(kind, guid, as_text)
    local ok, value = guid_argument(guid)
    if not ok then return nil, value end
    local r, why = look(kind, value, as_text)
    if r == false then return nil, "no asset has this GUID" end
    return r, why
end
function assets.template(guid) return asset(2, guid, true) end
function assets.properties(guid)
    local r, why = asset(3, guid)
    if not r then return nil, why end
    return set_of(r)
end
-- Direct entries of any pool: { { GUID, Weight, Group }, ... }. Weight only where the pool has one, otherwise nil.
-- Group: number of the group in assets.xml that brought the asset into the pool. Its Weight then counts for the whole group.
function assets.pool(guid)
    local r, why = asset(1, guid)
    if not r then return nil, why end
    if r[1] == 0 then return nil, "asset is not a pool" end
    local list = {}
    for i = 2, #r, 3 do
        list[#list + 1] = { GUID = r[i], Weight = r[i + 1] >= 0 and r[i + 1] or nil, Group = r[i + 2] ~= 0 and r[i + 2] or nil }
    end
    return list
end
-- All GUIDs in the pool and in the pools inside it, each once, in the order of the assets
function assets.poolContent(guid)
    local ok, value = guid_argument(guid)
    if not ok then return nil, value end
    guid = value
    local result, seen, reason = {}, {}, nil
    local function walk(pool, depth)
        local list, why = assets.pool(pool)
        if not list then return why end
        for _, e in ipairs(list) do
            if not seen[e.GUID] then
                seen[e.GUID] = true
                local not_pool = depth > 50 and "nested too deeply" or walk(e.GUID, depth + 1)
                if not_pool == "asset is not a pool" then result[#result + 1] = e.GUID
                elseif not_pool and not_pool ~= "no asset has this GUID" then reason = not_pool end
            end
        end
    end
    seen[guid] = true
    local why = walk(guid, 1) or reason
    if why then return nil, why end
    return result
end

local STATES = { [0] = "Triggered", "Active", "Reachable", "Reached", "Failed", "AbortedAutomatically", "AbortedManually" }
-- Running quests of all participants. QuestID is the number for ts.Quests.GetQuest and the quest functions.
-- filter: { GUID, Participant, State }, all optional
ext.quests = {}
function ext.quests.list(f)
    f = f or {}
    if type(f) ~= "table" then return nil, "filter must be a table" end
    for k in pairs(f) do
        if k ~= "GUID" and k ~= "Participant" and k ~= "State" then return nil, "unknown filter " .. tostring(k) end
    end
    local r, why = look(6, 0)
    if not r then return nil, why end
    local list = {}
    for i = 1, #r, 9 do
        local q = { QuestID = r[i], GUID = r[i + 1], State = STATES[r[i + 2]] or r[i + 2], Participant = r[i + 3],
                    GiverGUID = r[i + 4], SessionGUID = r[i + 5], StartTime = r[i + 6], EndTime = r[i + 7], ActiveTime = r[i + 8] }
        if (f.GUID or q.GUID) == q.GUID and (f.Participant or q.Participant) == q.Participant and (f.State or q.State) == q.State then
            list[#list + 1] = q
        end
    end
    table.sort(list, function(a, b) return a.QuestID < b.QuestID end)
    return list
end

-- Areas of all loaded sessions: { AreaID, SessionID, SessionGUID, IslandID, Owner, KontorOID, WasEverOwned }
-- Owner is nil for an unsettled area, KontorOID as well. AreaID as in ext.objects.
ext.areas = {}
function ext.areas.list()
    local r, why = look(7, 0)
    if not r then return nil, why end
    local list = {}
    for i = 1, #r, 6 do
        list[#list + 1] = { AreaID = r[i], IslandID = r[i] >> 6 & 0x7F, Owner = r[i + 1] >= 0 and r[i + 1] or nil,
                            KontorOID = r[i + 2] ~= 0 and r[i + 2] or nil, WasEverOwned = r[i + 3] == 1,
                            SessionID = r[i + 4], SessionGUID = r[i + 5] }
    end
    table.sort(list, function(a, b) if a.SessionID ~= b.SessionID then return a.SessionID < b.SessionID end return a.AreaID < b.AreaID end)
    return list
end

-- Map file and label of the island an area is on: { MapFilePath, Label }. Both stay the same in every game,
-- AreaIDs and IslandIDs do not. Label is nil for most islands. Two islands of one session may share a map file.
function ext.areas.island(area)
    local ok, value = pcall(integer, area, "AreaID", 0, 0xFFFF)
    if not ok then return nil, value end
    local r, why = look(8, value, true)
    if not r then return nil, why or "island does not exist" end
    local path, label = r:match("^(%Z*)%z(.*)$")
    return { MapFilePath = path, Label = label ~= "" and label or nil }
end

-- What the mouse points at in the session shown on this computer: { SessionID, SessionGUID, x, y, z, AreaID, IslandID, OID }
-- AreaID and IslandID are nil outside of islands, OID is nil if there is no object. Differs between computers.
function ext.mouse()
    local r, why = look(9, 0)
    if why == "not available before a game is loaded" then why = "no session is shown (world map, or no game is loaded)" end
    if not r then return nil, why end
    local x, y, z = unpack("<fff", pack("<I4I4I4", r[5], r[6], r[7]))
    local area = r[3] ~= 0 and r[3] or nil
    return { SessionID = r[1], SessionGUID = r[2], x = x, y = y, z = z, AreaID = area, IslandID = area and area >> 6 & 0x7F,
             OID = r[4] ~= 0 and r[4] or nil }
end

local ROUTE_TYPES = { [0] = "Normal", "Charter", "Oil", "Mail" }
local ROUTE_ERRORS = { [0] = "NotEnoughSlots", "NotEnoughStations", "IslandUnderSiege", "NoValidPier", "NoTradeRights", "ConfiguredGoodNotTraded",
    "LoadedGoodNeverUnloaded", "UnloadedGoodNeverLoaded", "GoodsDontMatch", "StorageFull", "NoGoods", "NoShips", "AllShipsPaused",
    [14] = "StorageEmpty", [15] = "LongWaitingTime" }
-- Trade routes of all participants, sorted by RouteID, the number for ts.TradeRoute.GetRoute. Fields: docs/functions.md
-- filter: { Participant, RouteID }, both optional
ext.tradeRoutes = {}
function ext.tradeRoutes.list(f)
    f = f or {}
    if type(f) ~= "table" then return nil, "filter must be a table" end
    for k in pairs(f) do if k ~= "Participant" and k ~= "RouteID" then return nil, "unknown filter " .. tostring(k) end end
    local data, why = look(10, 0, true)
    if not data then return nil, why end
    local list, p = {}, 1
    local function number() local v v, p = unpack("<i8", data, p) return v end
    while p <= #data do
        local route = { RouteID = number(), FolderID = number(), Participant = number(), Type = number(), Errors = {}, Ships = {}, Stations = {} }
        if route.FolderID < 0 then route.FolderID = nil end
        route.Type = ROUTE_TYPES[route.Type] or route.Type
        local errors, ships, stations, name = number(), number(), number(), number()
        for i = 0, 15 do if errors >> i & 1 == 1 then route.Errors[#route.Errors + 1] = ROUTE_ERRORS[i] or i end end
        for i = 1, ships do route.Ships[i] = number() end
        for i = 1, stations do
            local s = { StationID = number(), AreaID = number(), Goods = {} }
            local flags = number()
            s.WaitUntilFull, s.WaitUntilEmpty, s.ThrowOverboard = flags & 1 ~= 0, flags & 2 ~= 0, flags & 4 ~= 0
            s.HasTradeRights = number() == 1
            for k = 1, number() do s.Goods[k] = { GUID = number(), Amount = number(), Loading = number() == 1, Slot = number() } end
            route.Stations[i] = s
        end
        route.Name = data:sub(p, p + name - 1)
        p = p + name + (-name & 7)
        if (f.Participant or route.Participant) == route.Participant and (f.RouteID or route.RouteID) == route.RouteID then list[#list + 1] = route end
    end
    table.sort(list, function(a, b) return a.RouteID < b.RouteID end)
    return list
end

-- Mods the game has loaded at its start, in loading order: { ModID, Name, Version, Path }. Version may be nil.
-- Reads the mod loader's log, the only place with the ModIDs.
function ext.mods()
    local path = (os.getenv("USERPROFILE") or "") .. "\\Documents\\Anno 1800\\log\\mod-loader.log"
    local file, why = io.open(path, "r")
    if not file then return nil, why end
    local list, complete
    for line in file:lines() do
        if line:find("Load mods", 1, true) then list, complete = {}, false
        elseif list and line:find("Loading complete", 1, true) then complete = true
        elseif list then
            local name, version, id, where = line:match("%[info%] Load (.+) %((%S-), (.+)%) from (.-)%s*$")
            if name then list[#list + 1] = { ModID = id, Name = name, Version = version ~= "unversioned" and version or nil, Path = where } end
        end
    end
    file:close()
    if not list or not complete then return nil, "the mod loader's log is incomplete" end
    return list
end

----------------------------------------------------------------------
-- ext.text: reads text expressions like "[Participants Participant(0) Profile CompanyName]" directly.
-- See docs/functions.md. Only for reading: expressions with Set... change the game.
----------------------------------------------------------------------
local text = {}
ext.text = text
local KINDS = { [0] = "invalid expression", "missing argument", "object or property does not exist", "no value, only an object" }
-- Text and kind 4, or nil, reason, kind. Kind 0 to 3 as in KINDS
-- The game's own parser is not made for broken input
local function balanced(s, brackets)
    local depth = 0
    for c in s:gmatch(brackets) do
        depth = depth + ((c == "[" or c == "(") and 1 or -1)
        if depth < 0 or depth > 16 then return false end
    end
    return depth == 0
end
local function evaluate(expression)
    if type(expression) ~= "string" then return nil, "expression must be a string" end
    if expression:sub(1, 1) ~= "[" then expression = "[" .. expression .. "]" end
    if not balanced(expression, "[%[%]%(%)]") then return nil, "brackets do not match or are nested too deeply" end
    if #expression > 4096 or expression:find("\0", 1, true) then
        return nil, "expression is too long or contains a zero byte"
    end
    local ok, why = load_dll()
    if not ok then return nil, why end
    ok, why = write(expression)
    if not ok then return nil, why end
    local status, size, kind = dll.ext_text()
    if status == 0 then return nil, "the game failed to evaluate the expression" end
    if status ~= 1 then
        return nil, status == -4 and "text expressions are not available yet" or REASONS[status] or REASONS[-2]
    end
    if kind ~= 4 then return nil, KINDS[kind] or "unknown result " .. tostring(kind), kind end
    return read(size), nil, kind
end
-- Always text, an empty one is "". Or nil and the reason
function text.get(expression)
    local r, why, kind = evaluate(expression)
    if r then return r end
    return nil, why, kind
end
-- true if the object or value exists, false if not, nil and the reason if that cannot be said
function text.exists(expression)
    local r, why, kind = evaluate(expression)
    if r or kind == 3 then return true end
    if kind == 2 then return false end
    return nil, why
end
-- "true" and "false" as boolean, numbers as number, anything else as text. A company named "5" becomes a number too.
function text.value(expression)
    local r, why, kind = text.get(expression)
    if r == "true" then return true elseif r == "false" then return false end
    if r and r:find("^%-?%d+$") then return math.tointeger(tonumber(r)) or r end   -- larger numbers stay text
    if r and r:find("^%-?%d+%.%d+$") then return tonumber(r) end
    return r, why, kind
end
-- Start of an expression for any object, also for negative OIDs: text.get(text.object(oid) .. " Nameable Name")
function text.object(oid) return "MetaObjects SessionGameObject(" .. objects.oidText(integer(oid, "OID", math.mininteger, math.maxinteger)) .. ")" end
-- Lists of the game: base has Count and At(i). members: names below At(i), or nil if At(i) itself is the value.
-- text.list(text.object(oid) .. " ItemContainer Cargo", { "Guid", "Value" }) -> { { Guid = 1010196, Value = 5 }, ... }
function text.list(base, members)
    if type(base) ~= "string" then return nil, "base must be a string" end
    base = base:match("^%[(.*)%]$") or base
    local count, why, kind = text.value(base .. " Count")
    if not count then return nil, why, kind end
    if math.type(count) ~= "integer" or count < 0 or count > 100000 then return nil, "Count is not a usable number" end
    local r = {}
    for i = 0, count - 1 do
        local at = base .. " At(" .. i .. ")"
        if members then
            local o = {}
            for _, name in ipairs(members) do o[name] = text.value(at .. " " .. name) end
            r[i + 1] = o
        else
            r[i + 1] = text.value(at)
            if r[i + 1] == nil then r[i + 1] = false end   -- keeps the list without gaps
        end
    end
    return r
end

-- Texts of the game by GUID (texts_*.xml), in the language of this computer. Unlike get, expressions stay as they are.
-- text.label(guid) -> text, or nil and the reason
function text.label(guid)
    local ok, value = guid_argument(guid)
    if not ok then return nil, value end
    local loaded, why = load_dll()
    if not loaded then return nil, why end
    local status, size = dll.ext_label(value, 0)
    if status == 0 then return nil, "no text has this GUID" end
    if status ~= 1 then return nil, REASONS[status] or REASONS[-2] end
    return read(size)
end
-- Changes a text of the game, on this computer and until the game is closed or its language changes. nil brings the
-- original back. The GUID needs a text already. May contain expressions like [AssetData([ToolOneHelper ...
-- true, or nil and the reason
local originals = {}
function text.setLabel(guid, new)
    local old, why = text.label(guid)
    if not old then return nil, why end
    guid = math.tointeger(guid)
    if new == nil then
        new = originals[guid]
        if not new then return true end
    end
    if type(new) ~= "string" then return nil, "text must be a string" end
    if not balanced(new, "[%[%]]") then return nil, "square brackets do not match" end
    if #new > 4000 or new:find("\0", 1, true) then return nil, "text is too long or contains a zero byte" end
    originals[guid] = originals[guid] or old
    local ok
    ok, why = write(new)
    if not ok then return nil, why end
    local status = dll.ext_label(guid, 1)
    if status ~= 1 then return nil, status == -2 and "text is not valid UTF-8" or REASONS[status] or REASONS[-2] end
    return true
end

----------------------------------------------------------------------
-- ext.mp: computers of the match, and data for all of them in the same game tick.
----------------------------------------------------------------------
local mp = {}
ext.mp = mp
local function peers()
    local ok, why = load_dll()
    if not ok then return nil, why end
    local status, own, multiplayer, size = dll.ext_peers()
    if status ~= 1 then
        return nil, status == -4 and "no match is running" or status == -6 and "unexpected data in the player list"
            or REASONS[status] or REASONS[-2]
    end
    local r, data = {}, read(size)
    for p = 1, size, 24 do
        local number, participant, host = unpack("<i8i8i8", data, p)
        if participant < 4 then     -- 0 to 3 are humans. The game lists its AI players here too, without a computer
            r[#r + 1] = { Peer = number, Participant = participant, Host = host == 1 }
        end
    end
    table.sort(r, function(a, b) return a.Peer < b.Peer end)
    return r, own, multiplayer == 1
end
-- Number of this computer, 0 to 15, or nil and the reason. Differs between coop partners.
function mp.localPeer()
    local r, own = peers()
    if not r then return nil, own end
    return own
end
function mp.isMultiplayer()
    local r, why, multiplayer = peers()
    if not r then return nil, why end
    return multiplayer
end
-- All computers connected now: { Peer, Participant, Host, Name }, sorted by Peer
function mp.peers()
    local r, why, multiplayer = peers()
    if not r then return nil, why end
    for _, p in ipairs(r) do
        if multiplayer then
            local ok, name = pcall(function() return ts.Online.GetUsername(p.Peer) end)
            p.Name = ok and name or nil
        end
    end
    return r
end

-- Random numbers that are the same on every computer, as long as all use them in the same order.
function mp.newRandom(seed)
    local state = integer(seed, "seed", math.mininteger, math.maxinteger)
    return function(low, high)                 -- whole numbers from low to high
        low, high = integer(low, "low", math.mininteger, math.maxinteger), integer(high, "high", math.mininteger, math.maxinteger)
        if high < low then error("high is smaller than low", 0) end
        state = state + 0x9E3779B97F4A7C15     -- SplitMix64
        local z = state
        z = (z ~ z >> 30) * 0xBF58476D1CE4E5B9
        z = (z ~ z >> 27) * 0x94D049BB133111EB
        z = z ~ z >> 31
        local range = high - low + 1
        if range <= 0 then error("range is too large", 0) end
        return low + (z >> 1) % range
    end
end

-- Only characters that need no care inside a text. Ranges, because %w depends on the language settings of the program.
local function hex_escape(v) return (v:gsub("[^A-Za-z0-9_.-]", function(c) return ("%%%02x"):format(c:byte()) end)) end
local function hex_unescape(v) return (v:gsub("%%(%x%x)", function(h) return string.char(tonumber(h, 16)) end)) end
local receivers, sequence, incoming = {}, 0, {}
local PART, MAX_PARTS = 3700, 16
forget[#forget + 1] = function() incoming = {} end
-- callback(data, info), info = { peer, participant, mine, random }. One callback per name.
-- Runs in the same tick on every computer that has registered the name. A new callback replaces the old one.
function mp.receiver(name, callback)
    if type(name) ~= "string" or name == "" then error("name must be a text", 2) end
    if callback ~= nil and type(callback) ~= "function" then error("callback must be a function", 2) end
    receivers[name] = callback
end
-- data: nil, boolean, number, text or tables of these. true, or nil and the reason. Arrives with the next tick, here as well.
function mp.send(name, data)
    if type(name) ~= "string" or name == "" then return nil, "name must be a text" end
    local list, own = peers()
    if not list then return nil, own end
    local participant
    for _, p in ipairs(list) do if p.Peer == own then participant = p.Participant end end
    -- Not math.random: its state belongs to the whole game
    local seed = os.time() << 24 ~ math.floor(os.clock() * 1000000) ~ sequence << 44 ~ own << 60
    local out = {}
    local ok, why = pcall(encode, { name, participant, seed, args(data) }, out, 0)
    if ok then ok, why = pcall(decode, table.concat(out), 1, true) end      -- refuses what the others could not read
    if not ok then return nil, "cannot send this data: " .. tostring(why) end
    local packed = hex_escape(table.concat(out))
    local parts = (#packed + PART - 1) // PART
    if parts > MAX_PARTS then return nil, "data is too large" end
    sequence = sequence % 1000000 + 1
    for i = 1, parts do
        ok, why = write(("%d;%d;%d;%d;%s"):format(own, sequence, i, parts, packed:sub((i - 1) * PART + 1, i * PART)))
        if not ok then return nil, why end
        local status = dll.ext_send()
        if status ~= 1 then
            return nil, status == -4 and "no match is running" or status == -6 and "the game's command list is not ready"
                or REASONS[status] or REASONS[-2]
        end
    end
    return true
end
local direct_save      -- see ext.save
-- Called by the game itself (luaext.c, send_message). Everything here comes from another computer: never raise, never run it.
function mp.receive(message)
    local ok, why = pcall(function()
        local peer, number, part, parts, data = message:match("^(%d+);(%d+);(%d+);(%d+);(.*)$")
        peer, number, part, parts = tonumber(peer), tonumber(number), tonumber(part), tonumber(parts)
        if not peer or peer > 15 or part < 1 or part > parts or parts > MAX_PARTS then error("bad message", 0) end
        if part == 1 then incoming[peer] = { number = number, parts = parts } end
        local m = incoming[peer]
        if not m or m.number ~= number or m.parts ~= parts or #m ~= part - 1 then incoming[peer] = nil return end   -- incomplete
        m[part] = data
        if part < parts then return end
        incoming[peer] = nil
        local name, participant, seed, values = table.unpack((decode(hex_unescape(table.concat(m)), 1, true)), 1, 4)
        local callback = receivers[name]
        if not callback then return end
        local info = { peer = peer, participant = participant, mine = mp.localPeer() == peer, random = mp.newRandom(seed) }
        local close
        info.save, close = direct_save()
        local ok, why = pcall(callback, values[1], info)
        close()
        if not ok then error(why, 0) end
    end)
    if not ok then pcall(ext.on_error, "mp", why) end
end

----------------------------------------------------------------------
-- ext.notify: the game's side notifications, without the desync of ui.showNotification.
----------------------------------------------------------------------
local NOTIFY = { GUID = true, OID = true, x = true, y = true, z = true, SessionGUID = true, Participant = true, Peer = true,
    Text = true, Profile = true, Buttons = true, OnClose = true, CloseIf = true }     -- character notifications, see below
local CARD, CARD_TEXTS, CARD_LIMIT, CARD_BUTTONS = 1500009968, 1500009960, 8, 3   -- as in assets.xml, texts and luaext.c. The game shows no fourth button
local function check_text(s, name)
    if type(s) == "string" and #s <= 4000 and not s:find("\0", 1, true) and balanced(s, "[%[%]]") then return s end
    if math.type(s) then return integer(s, name, 1, 0x7FFFFFFF) end
    error(name .. " must be a text GUID, or a text of up to 4000 bytes with matching square brackets", 0)
end
local function check_buttons(list)
    if type(list) ~= "table" or #list > CARD_BUTTONS then error("Buttons must be a list of up to " .. CARD_BUTTONS, 0) end
    local r = {}
    for k in pairs(list) do if not (math.type(k) == "integer" and k >= 1 and k <= #list) then error("Buttons must be a list", 0) end end
    for i, b in ipairs(list) do
        if type(b) ~= "table" then error("button " .. i .. " must be a table", 0) end
        for k in pairs(b) do
            if k ~= "Icon" and k ~= "Infotip" and k ~= "OnClick" and k ~= "StaysOpen" then error("unknown field in button " .. i .. ": " .. tostring(k), 0) end
        end
        if b.OnClick ~= nil and type(b.OnClick) ~= "function" then error("OnClick must be a function", 0) end
        r[i] = { Icon = integer(b.Icon, "Icon", 1, 0x7FFFFFFF), Infotip = b.Infotip and integer(b.Infotip, "Infotip", 1, 0x7FFFFFFF) or 0,
                 OnClick = b.OnClick, StaysOpen = b.StaysOpen and 1 or 0 }
    end
    return r
end
local function check_notify(n)
    if type(n) ~= "table" then error("needs a table", 0) end
    for k in pairs(n) do if not NOTIFY[k] then error("unknown field " .. tostring(k), 0) end end
    local card = n.Text ~= nil or n.Profile ~= nil or n.Buttons ~= nil or n.OnClose ~= nil or n.CloseIf ~= nil
    if card and n.GUID == nil and (n.Text == nil or n.Profile == nil) then error("without GUID it needs Text and Profile", 0) end
    local r = { GUID = card and n.GUID == nil and CARD or integer(n.GUID, "GUID", 1, 0x7FFFFFFF),
                OID = n.OID and integer(n.OID, "OID", math.mininteger, math.maxinteger),
                SessionGUID = n.SessionGUID and integer(n.SessionGUID, "SessionGUID", 1, 0xFFFFFFFF),
                Participant = n.Participant and integer(n.Participant, "Participant", 0, 0xA8),
                Peer = n.Peer and integer(n.Peer, "Peer", 0, 15) }
    for _, k in ipairs{ "x", "y", "z" } do
        local v = n[k]
        if v ~= nil and not (math.type(v) and v > -100000 and v < 100000) then error(k .. " must be a number in the map", 0) end
        r[k] = v
    end
    if (n.x == nil) ~= (n.z == nil) or n.y and not n.x then error("a position needs x and z", 0) end
    if n.OID and (n.x or n.SessionGUID) then error("OID excludes SessionGUID, x and z", 0) end
    if (n.x == nil) ~= (n.SessionGUID == nil) then error("a position needs SessionGUID, x and z", 0) end
    if not card then return r end
    if n.OID or n.x then error("a character notification has no place", 0) end
    r.card = true
    r.Text = n.Text ~= nil and check_text(n.Text, "Text") or nil
    r.Profile = n.Profile and integer(n.Profile, "Profile", 1, 0x7FFFFFFF)
    r.Buttons = n.Buttons ~= nil and check_buttons(n.Buttons) or n.GUID == nil and {} or nil     -- those of our template are only placeholders
    for _, k in ipairs{ "OnClose", "CloseIf" } do
        if n[k] ~= nil and type(n[k]) ~= "function" then error(k .. " must be a function", 0) end
        r[k] = n[k]
    end
    if (n.Participant or n.Peer) and (r.Buttons and #r.Buttons > 0 or r.OnClose or r.CloseIf) then
        error("functions stay on this computer: send a message with ext.mp.send and call ext.notify in its receiver", 0)
    end
    return r
end

-- Character notifications: portrait, text and buttons with an icon. cards: those Lua still has to look after.
local cards, card_key = {}, 0
forget[#forget + 1] = function() cards = {} end
local listen                            -- see ext.popup
local function card_error(why) pcall(ext.on_error, "notify", why) end
-- A savegame keeps open notifications, but neither their text nor their functions. Closes those nobody looks after
local function close_leftovers()
    local k = 0
    while true do
        local status, id, object = dll.ext_notice(k)
        if status ~= 1 then return end
        local known = false
        for _, c in pairs(cards) do known = known or c.id == id and c.object == object end
        local s, open = 1, 1
        if not known then s, open = dll.ext_notice(id, object, 1) end
        if s ~= 1 or open == 1 then k = k + 1 end
    end
end
local function show_card(n)
    local ok, why = load_dll()
    if not ok then return nil, why end
    close_leftovers()                   -- they would show the new text
    if n.Buttons and #n.Buttons > 0 and dll.ext_watch(34, 1) ~= 1 then
        return nil, "buttons need NativeModBase (it is missing, or it rejected this part)"
    end
    local guid, slot = n.Text, nil
    if type(guid) == "string" then      -- the notification shows the text of a GUID, so each open one needs its own
        local used = {}
        for _, c in pairs(cards) do if c.slot then used[c.slot] = true end end
        for i = CARD_TEXTS + CARD_LIMIT - 1, CARD_TEXTS, -1 do if not used[i] then slot = i end end
        if not slot then return nil, "already " .. CARD_LIMIT .. " notifications with own text are open", true end
        ok, why = text.setLabel(slot, guid)
        if not ok then return nil, why == "no text has this GUID" and "the mod Serp_LuaExtension is not active" or why end
        guid = slot
    end
    card_key = card_key + 1
    local key, values = card_key, {}
    for _, b in ipairs(n.Buttons or {}) do
        for _, v in ipairs{ b.Icon, b.Infotip, b.StaysOpen } do values[#values + 1] = v end
    end
    local status, id, size, object = dll.ext_notice(n.GUID, guid or 0, n.Profile or 0, key, n.Buttons and #n.Buttons or -1, table.unpack(values))
    if status == 0 then return nil, "the game did not show it" .. (size > 0 and ": " .. read(size) or ""), true end
    if status ~= 1 then
        return nil, status == -8 and "no character notification with this GUID, or it has too few buttons (is the mod Serp_LuaExtension active?)"
            or status == -6 and "unexpected data in the game" or REASONS[status] or REASONS[-2]
    end
    if slot or n.Buttons or n.OnClose or n.CloseIf then
        cards[key] = { id = id, object = object, slot = slot, buttons = n.Buttons or {}, OnClose = n.OnClose, CloseIf = n.CloseIf }
        listen()
    end
    return {
        isOpen = function() local s, open = dll.ext_notice(id, object) return s == 1 and open == 1 end,
        close = function() local s, open = dll.ext_notice(id, object, 1) return s == 1 and open == 0 end,
    }
end
-- Runs with every tick and, if possible, also during pause
local function look_after_cards()
    if not next(cards) then return end
    while true do
        local key, button = dll.ext_notice()
        if not key then break end
        local c = cards[key]
        local b = c and not c.done and c.buttons[button]
        if b then
            c.done = b.StaysOpen == 0
            local ok, why = pcall(b.OnClick or function() end)
            if not ok then card_error(why) end
        end
    end
    local keys = {}
    for key in pairs(cards) do keys[#keys + 1] = key end
    table.sort(keys)
    for _, key in ipairs(keys) do
        local c = cards[key]
        local status, open = dll.ext_notice(c.id, c.object)
        if status == 1 and open == 1 and c.CloseIf and not c.done then
            local ok, result = pcall(c.CloseIf)
            if not ok then c.CloseIf = nil card_error(result) end      -- once is enough
            if ok and result then status, open = dll.ext_notice(c.id, c.object, 1) end
        end
        if status == 1 and open == 0 or status == -6 then
            cards[key] = nil
            if c.OnClose and not c.done then
                local ok, why = pcall(c.OnClose)
                if not ok then card_error(why) end
            end
        end
    end
end
local function show_notification(n)     -- on this computer
    if n.card then return show_card(n) end
    local ok, why = load_dll()
    if not ok then return nil, why end
    local status, size
    if n.OID or n.x then
        local x, y, z = unpack("<I4I4I4", pack("<fff", n.x or 0, n.y or 0, n.z or 0))
        status, size = dll.ext_notify(n.GUID, n.SessionGUID or 0, n.OID or 0, x, y, z, n.x and 1 or 0)
    else
        status, size = dll.ext_notify(n.GUID)
    end
    if status == 1 then return true end
    if status == 0 then     -- not an error: the game shows the same one again only after a while, for example
        return nil, "the game did not show it: " .. (size > 0 and read(size) or "no notification with this GUID, or it cannot have a target"), true
    end
    return nil, status == -8 and "object does not exist" or status == -6 and "unexpected data in the game" or REASONS[status] or REASONS[-2]
end
-- n = { GUID }, GUID of a SideNotification asset. Its jump button leads to OID, or to SessionGUID, x, z.
-- Without Participant and Peer: only on this computer, at once. true, or nil and the reason if it is not shown.
-- With Participant (all coop partners) or Peer (one computer): call it on one computer, it appears on the chosen ones
-- with the next tick. true means sent.
-- With Text (text or its GUID), Profile, Buttons = { { Icon, Infotip, OnClick, StaysOpen } }, OnClose or CloseIf: a character
-- notification. GUID is then a Notification asset used as template, or left out. Returns { isOpen(), close() }.
-- The functions run on this computer only: change the world with ext.mp.send.
function ext.notify(n)
    local ok, r = pcall(check_notify, n)
    if not ok then return nil, r end
    if r.Participant or r.Peer then r.card = nil return mp.send("Serp_LuaExt_notify", r) end
    local shown, why = show_notification(r)
    return shown, why
end
mp.receiver("Serp_LuaExt_notify", function(message)
    local n = check_notify(message)
    local list, own = peers()
    if not list then error("notify: " .. tostring(own), 0) end
    for _, p in ipairs(list) do
        if p.Peer == own and (n.Peer or own) == own and (n.Participant or p.Participant) == p.Participant then
            local shown, why, refused = show_notification(n)
            if not shown and not refused then error("notify: " .. why, 0) end
        end
    end
end)

----------------------------------------------------------------------
-- Working on things outside the session shown on this computer.
-- The game starts every script with that session and the local participant, which differ between computers.
----------------------------------------------------------------------
-- Runs f(...) for an object, an area or a participant: where = { OID, AreaID, Participant }, OID and AreaID exclude
-- each other. Then "session" and ts.Objects work there. true and the results of f, or nil and the reason.
-- f must not yield. Everything is put back afterwards, also after an error.
function ext.inContext(where, f, ...)
    if type(where) ~= "table" or type(f) ~= "function" then return nil, "needs a table and a function" end
    for k in pairs(where) do
        if k ~= "OID" and k ~= "AreaID" and k ~= "Participant" then return nil, "unknown field " .. tostring(k) end
    end
    if where.OID and where.AreaID then return nil, "OID and AreaID exclude each other" end
    local ok, area, participant = pcall(function()
        local a = where.OID and integer(where.OID, "OID", math.mininteger, math.maxinteger) >> 32 & 0xFFFF
            or where.AreaID and integer(where.AreaID, "AreaID", 0, 0xFFFF) or -1
        return a, where.Participant and integer(where.Participant, "Participant", 0, 0xA8) or -1
    end)
    if not ok then return nil, area end
    local why
    ok, why = load_dll()
    if not ok then return nil, why end
    -- Its own coroutine: a yield inside would otherwise leave all other scripts in this context
    local thread = coroutine.create(f)
    local status = dll.ext_context(participant, area)
    if status ~= 1 then return nil, status == 0 and "there is no such area" or REASONS[status] or REASONS[-2] end
    local r = table.pack(coroutine.resume(thread, ...))
    dll.ext_context()
    if not r[1] then return nil, tostring(r[2]) end
    if coroutine.status(thread) ~= "dead" then return nil, "the function must not yield" end
    return table.unpack(r, 1, r.n)
end

----------------------------------------------------------------------
-- ext.mp.call: commands of the game that change it without telling the other computers.
-- ext.mp.callLocal: display commands that would otherwise leave a differing record. See docs/functions.md
-- Both take only commands whose code was checked: a command that sends itself would take effect once per computer.
----------------------------------------------------------------------
local function whole(low, high) return function(v, name) return integer(v, name, low, high) end end
local GUID, PARTICIPANT, SMALL = whole(1, 0x7FFFFFFF), whole(0, 0xA8), whole(0, 0x7FFF)
local function place(v, name)
    if not (math.type(v) and v > -100000 and v < 100000) then error(name .. " must be a number in the map", 0) end
    return v
end
local function place_int(v, name) return math.floor(place(v, name)) end       -- moveTo takes whole numbers only
local function userdata(oid) return session.getObjectByID(objects.oidText(oid)) end
-- command = { arguments, function(oid, ...), property the object needs }
-- by_state: on an object the game has not finished setting up, the command sends itself. Then one computer must do it.
local SHARED = {
    ["Object.addUpgrade"] = { { GUID }, function(oid, guid) userdata(oid):addUpgrade(guid) end, by_state = true },
    ["Object.removeUpgrade"] = { { GUID }, function(oid, guid) userdata(oid):removeUpgrade(guid) end, by_state = true },
    ["Object.moveTo"] = { { place_int, place_int }, function(oid, x, z) userdata(oid):moveTo(x, z) end, 367 },      -- Walking
    ["Object.kill"] = { {}, function(oid) userdata(oid):kill() end },
    ["Object.SetMove"] = { { place, place, place }, function(oid, x, y, z) ts.Objects.GetObject(oid).SetMove(x, y, z) end },
    ["Object.ItemContainer.SetClearSlot"] = { { SMALL }, function(oid, slot) ts.Objects.GetObject(oid).ItemContainer.SetClearSlot(slot) end, 740 },
    ["Object.ItemContainer.SetCheatItemInSocket"] = { { GUID, SMALL },
        function(oid, guid, socket) ts.Objects.GetObject(oid).ItemContainer.SetCheatItemInSocket(guid, socket) end, 740 },
    ["Object.PalaceMinistry.SetMinistryType"] = { { SMALL }, function(oid, v) ts.Objects.GetObject(oid).PalaceMinistry.SetMinistryType(v) end, 785 },
    ["Object.PalaceMinistry.SetDecreeTier"] = { { SMALL }, function(oid, v) ts.Objects.GetObject(oid).PalaceMinistry.SetDecreeTier(v) end, 785 },
    ["ts.Participants.SetChangeParticipantReputationTo"] = { { PARTICIPANT, PARTICIPANT, whole(-1000, 1000) },
        function(_, from, to, change) ts.Participants.SetChangeParticipantReputationTo(from, to, change) end },
    -- a trader exists once per session, so this one needs an area of the session meant
    ["ts.SessionParticipants.GetParticipant.Trader.ForceBuild"] = { { PARTICIPANT },
        function(_, participant) ts.SessionParticipants.GetParticipant(participant).Trader.ForceBuild() end, area = true },
}
local SELF = "sends itself to all computers, call it directly and on one computer only"
local REFUSED = {
    ["Object.debugStop"] = SELF, ["Object.setDebugInvincible"] = SELF, ["Object.addDamagePercent"] = SELF,
    ["Object.addHealPercent"] = SELF, ["Object.changeGUID"] = SELF,
    ["ts.Unlock.SetUnlock"] = "use ts.Unlock.SetUnlockNet", ["ts.Unlock.SetRelock"] = "use ts.Unlock.SetRelockNet",
    ["condition.changeOwnerOfSelected"] = "depends on the selection of each computer, use ext.objects.setOwner",
    ["session.setStance"] = "depends on the selection of each computer",
    ["session.unloadSession"] = "can crash a computer that shows the session, use ActionUnloadSession",
}
local function arguments_of(command, given)
    if given == nil then given = {} elseif type(given) ~= "table" then error("arguments must be a list", 0) end
    local n, r = 0, {}
    for _ in pairs(given) do n = n + 1 end
    if n ~= #command[1] or n ~= #given then error("needs " .. #command[1] .. " arguments", 0) end
    for i, check in ipairs(command[1]) do r[i] = check(given[i], "argument " .. i) end
    return r
end
local function check_call(name, given, where)
    local command = SHARED[name]
    if not command then
        error(tostring(name) .. ": " .. (REFUSED[name] or "not one of the checked commands, see docs/functions.md"), 0)
    end
    if where ~= nil and type(where) ~= "table" then error("the third argument must be a table", 0) end
    where = where or {}
    local needs = name:find("^Object%.") and "OID" or command.area and "AreaID"
    for k in pairs(where) do if k ~= needs then error("this command takes no " .. tostring(k), 0) end end
    local oid = needs == "OID" and integer(where.OID, "OID", math.mininteger, math.maxinteger) or nil
    local area = needs == "AreaID" and integer(where.AreaID, "AreaID", 0, 0xFFFF) or nil
    -- ts takes the number as a signed one. Whether it finds these objects is not known.
    if oid and oid < 0 and name:find("^Object%.%u") then error("not possible for this object, its OID is negative", 0) end
    return command, arguments_of(command, given), oid, area
end
-- Call it on one computer. The command runs on all of them with the next tick, for the participant of the caller.
-- true (checked and sent), or nil and the reason.
function mp.call(name, given, where)
    local ok, command, list, oid, area = pcall(check_call, name, given, where)
    if not ok then return nil, command end
    if oid then
        local there, why = look(4, oid)
        if not there then return nil, why or "object does not exist" end
        if command[3] and not set_of(there)[command[3]] then return nil, "this object does not have what the command changes" end
    end
    if area then
        local there, why = ext.inContext({ AreaID = area }, function() end)
        if not there then return nil, why end
    end
    return mp.send("Serp_LuaExt_call", { name = name, list = list, where = { OID = oid, AreaID = area } })
end
mp.receiver("Serp_LuaExt_call", function(message, info)
    local command, list, oid, area = check_call(message.name, message.list, message.where)
    if oid then
        local there, why = look(4, oid)
        if not there then
            if why then error("call: " .. why, 0) end
            return          -- sunk or demolished meanwhile, on all computers alike
        end
        if command.by_state and not info.mine then
            local state, reason = look(11, oid)
            if not state then error("call: " .. tostring(reason), 0) end
            if state[1] ~= 4 then return end
        end
    end
    local ok, why = ext.inContext({ OID = oid, AreaID = area, Participant = info.participant }, command[2], oid, table.unpack(list))
    if not ok then error("call: " .. message.name .. ": " .. why, 0) end
end)

-- The camera is a matter of each computer, only the event about it is not.
local LOCAL = {
    ["session.switchCameraControl"] = { { whole(0, 6) }, function(v) session.switchCameraControl(v) end },
    ["session.toggleResidentView"] = { {}, function() session.toggleResidentView() end },
    ["session.togglePostcardView"] = { {}, function() session.togglePostcardView() end },
    ["game.restoreCameraView"] = { { whole(0, 9) }, function(v) game.restoreCameraView(v) end },
}
local NO_SEQUENCE = "the game starts no camera sequences in multiplayer"
local DIRECT = "leaves no record, call it directly"
local NOT_LOCAL = {
    ["session.startSequence"] = NO_SEQUENCE, ["session.startSequenceByAsset"] = NO_SEQUENCE,
    ["session.startIslandSequence"] = NO_SEQUENCE, ["game.startLoopSequence"] = NO_SEQUENCE,
    ["ui.showNotification"] = "use ext.notify", ["ui.showCharacterNotification"] = DIRECT, ["ui.playAudioText"] = DIRECT,
    ["ui.playCharacterAudioMessage"] = DIRECT, ["ui.showDebugOnScreenText"] = DIRECT,
    ["game.gainAchievement"] = "not a display command",
}
-- Runs at once and only on this computer. true, or nil and the reason.
function mp.callLocal(name, given)
    local command = LOCAL[name]
    if not command then return nil, tostring(name) .. ": " .. (NOT_LOCAL[name] or "not one of the checked commands, see docs/functions.md") end
    local ok, list = pcall(arguments_of, command, given)
    if not ok then return nil, list end
    local why
    ok, why = load_dll()
    if not ok then return nil, why end
    local status, before = dll.ext_quiet(0)
    if status ~= 1 then return nil, REASONS[status] or REASONS[-2] end
    ok, why = pcall(command[2], table.unpack(list))
    dll.ext_quiet(before)
    if not ok then return nil, tostring(why) end
    return true
end

-- Gives a ship to another participant, without money or trade rights. Call it on one computer, it takes effect on
-- all of them with the next tick. true, or nil and the reason. Buildings are refused, their island would keep its owner.
function objects.setOwner(oid, participant)
    local ok, why = pcall(function()
        integer(oid, "OID", math.mininteger, math.maxinteger)
        integer(participant, "participant", 0, 0xA8)
    end)
    if not ok then return nil, why end
    if oid >> 38 & 0x3FF ~= 0 then return nil, "only for ships, not for objects on an island" end
    local there
    there, why = look(4, oid)
    if not there then return nil, why or "object does not exist" end
    if not set_of(there)[367] then return nil, "only for ships" end      -- 367: Walking. Diplomacy profiles are objects as well
    return mp.send("Serp_LuaExt_owner", { oid, participant })
end
mp.receiver("Serp_LuaExt_owner", function(message)
    local oid, participant = message[1], message[2]
    if math.type(oid) ~= "integer" or math.type(participant) ~= "integer" then return end
    -- mp.receive has loaded it already. This only gives the real reason if that failed.
    local ok, why = load_dll()
    if not ok then error("owner: " .. tostring(why), 0) end
    local status = dll.ext_owner(oid, participant)
    if status ~= 1 and status ~= 0 then error("owner: " .. (REASONS[status] or REASONS[-2]), 0) end   -- 0: sunk meanwhile
end)

----------------------------------------------------------------------
-- Changing trade routes. Call these on one computer, they take effect on all of them with the next tick.
-- true, or nil and the reason. true means: checked and sent. See docs/functions.md
-- done(RouteID, reason): optional, runs afterwards on the calling computer only. RouteID is nil if it failed.
----------------------------------------------------------------------
local SET, CREATE, REMOVE, ONLY_CHECK, KEEP = 1, 2, 3, 4, 2        -- as in luaext.c
local ROUTE_REASONS = { "trade route does not exist", "not a normal route of a participant", "this type of route does not exist",
    "a StationID is not on this route", "a StationID is on another island, leave it out for a new station", "an AreaID is not an island of a loaded session",
    "a GUID is not a product", "a product is not allowed on this type of route", "an Amount is outside the limits of this type of route",
    "a Slot is outside the limits of this type of route", "a Slot is used twice", "a ship does not exist", "a ship belongs to another participant",
    "a ship cannot serve this route", "a ship is not available at the moment", "a StationID is used twice" }
local function only(t, name, fields)
    if type(t) ~= "table" then error(name .. " must be a table", 0) end
    for k in pairs(t) do if not fields[k] then error("unknown field " .. tostring(k) .. " in " .. name, 0) end end
end
local function list_of(t, name, most)
    if type(t) ~= "table" then error(name .. " must be a list", 0) end
    local n = 0
    for _ in pairs(t) do n = n + 1 end
    if n ~= #t or n > most then error(name .. " must be a list of at most " .. most, 0) end
    return t
end
local function flag(v, name)
    if v == nil then return KEEP end
    if type(v) ~= "boolean" then error(name .. " must be true or false", 0) end
    return v and 1 or 0
end
local STATION = { StationID = true, AreaID = true, Goods = true, WaitUntilFull = true, WaitUntilEmpty = true, ThrowOverboard = true,
                  HasTradeRights = true }      -- the last one only so that the result of list fits in
local GOOD = { GUID = true, Amount = true, Loading = true, Slot = true }
-- The order of these numbers is the one of RouteRequest, RouteStation and RouteGood in luaext.c
local function route_request(action, id, route)
    local stations, ships, name = route.Stations, route.Ships, route.Name
    if name ~= nil then
        if type(name) ~= "string" or name:find("[\0-\31\127]") then error("Name must be a text without control characters", 0) end
        -- counted as the game does: UTF-16, where characters of four bytes take two places
        local _, size = name:gsub("[^\128-\191]", "")
        local _, large = name:gsub("[\240-\247]", "")
        if size + large > 64 or #name > 192 then error("Name must be a text of at most 64 characters", 0) end
    end
    if stations and #list_of(stations, "Stations", 64) == 0 then error("a route needs at least one station, use remove to delete it", 0) end
    if ships then list_of(ships, "Ships", 256) end
    local type_id = 0
    if route.Type ~= nil then
        type_id = nil
        for k, v in pairs(ROUTE_TYPES) do if v == route.Type and v ~= "Charter" then type_id = k end end
        if not type_id then error("Type must be Normal, Oil or Mail", 0) end
    end
    local out = { action, id, type_id, route.Participant or 0, (stations and 1 or 0) + (ships and 2 or 0) + (name and 4 or 0),
                  stations and #stations or 0, ships and #ships or 0, name and #name or 0 }
    local function add(v) out[#out + 1] = v end
    for _, s in ipairs(stations or {}) do
        only(s, "a station", STATION)
        add(s.StationID ~= nil and integer(s.StationID, "StationID", 0, 0x7FFFFFFF) or -1)
        if s.AreaID == nil and s.StationID == nil then error("a new station needs an AreaID", 0) end
        add(s.AreaID ~= nil and integer(s.AreaID, "AreaID", 0, 0xFFFF) or -1)
        add(flag(s.WaitUntilFull, "WaitUntilFull")) add(flag(s.WaitUntilEmpty, "WaitUntilEmpty")) add(flag(s.ThrowOverboard, "ThrowOverboard"))
        add(s.Goods and #list_of(s.Goods, "Goods", 64) or -1)
        local used = { [true] = {}, [false] = {} }        -- loading and unloading have slots of their own
        for _, w in ipairs(s.Goods or {}) do
            only(w, "a good", GOOD)
            if type(w.Loading) ~= "boolean" then error("Loading must be true or false", 0) end
            if w.Slot ~= nil then used[w.Loading][integer(w.Slot, "Slot", 0, 63)] = true end
        end
        for _, w in ipairs(s.Goods or {}) do
            local slot = w.Slot
            if slot == nil then
                slot = 0
                while used[w.Loading][slot] do slot = slot + 1 end
                used[w.Loading][slot] = true
            end
            add(integer(w.GUID, "GUID", 1, 0x7FFFFFFF)) add(w.Amount ~= nil and integer(w.Amount, "Amount", 0, 0x7FFFFFFF) or -1)
            add(w.Loading and 1 or 0) add(math.tointeger(slot))
        end
    end
    local seen = {}
    for _, oid in ipairs(ships or {}) do
        oid = integer(oid, "OID of a ship", math.mininteger, math.maxinteger)
        if seen[oid] then error("a ship is listed twice", 0) end
        seen[oid] = true
        add(oid)
    end
    for i, v in ipairs(out) do out[i] = ("%d"):format(v) end
    return table.concat(out, "_"), name or ""       -- characters that need no care on the way
end
-- number of the route, or nil and the reason
local function run_route(numbers, name, only_check)
    local ok, why = load_dll()
    if not ok then return nil, why end
    local out = {}
    for v in numbers:gmatch("[^_]+") do out[#out + 1] = pack("<i8", math.tointeger(tonumber(v)) + (only_check and #out == 0 and ONLY_CHECK or 0)) end
    ok, why = write(table.concat(out) .. name)
    if not ok then return nil, why end
    local status, answer = dll.ext_route()
    if status == 1 then return answer end
    return nil, status == 0 and ROUTE_REASONS[answer] or status == -4 and "not available before a game is loaded"
        or status == -6 and "unexpected data in the game" or REASONS[status] or REASONS[-2]
end
local waiting, ticket = {}, 0
forget[#forget + 1] = function() waiting = {} end
local function send_route(action, id, route, done)
    if done ~= nil and type(done) ~= "function" then return nil, "done must be a function" end
    local ok, numbers, name = pcall(route_request, action, id, route)
    if not ok then return nil, numbers end
    local there, why = run_route(numbers, name, true)
    if not there then return nil, why end
    ticket = ticket + 1
    ok, why = mp.send("Serp_LuaExt_route", { numbers, name, ticket })
    if ok then waiting[ticket] = done end
    return ok, why
end
mp.receiver("Serp_LuaExt_route", function(message, info)
    local numbers, name = message[1], message[2]
    if type(numbers) ~= "string" or type(name) ~= "string" or numbers:find("[^%d_-]") then return end
    local id, why = run_route(numbers, name)
    local done = info.mine and waiting[message[3]]
    if done then waiting[message[3]] = nil done(id, why)
    elseif not id then error("trade route: " .. why, 0) end
end)

-- changes = { Stations, Ships, Name }, what is left out stays. A list replaces the old one completely.
-- Stations with their StationID are kept, so ships on their way to them go on. Fields as in ext.tradeRoutes.list
function ext.tradeRoutes.set(id, changes, done)
    local ok, why = pcall(function()
        id = integer(id, "RouteID", 0, 0x7FFFFFFF)
        only(changes, "changes", { Stations = true, Ships = true, Name = true })
        if next(changes) == nil then error("nothing to change", 0) end
    end)
    if not ok then return nil, why end
    return send_route(SET, id, changes, done)
end
-- route = { Participant, Stations } and optionally Type ("Normal", "Oil", "Mail"), Ships, Name
function ext.tradeRoutes.create(route, done)
    local ok, why = pcall(function()
        only(route, "route", { Participant = true, Type = true, Stations = true, Ships = true, Name = true })
        integer(route.Participant, "Participant", 0, 0xA8)
        if not route.Stations then error("a route needs at least one station", 0) end
    end)
    if not ok then return nil, why end
    return send_route(CREATE, -1, route, done)
end
-- The ships stay where they are and have no route any more.
function ext.tradeRoutes.remove(id, done)
    local ok, why = pcall(function() id = integer(id, "RouteID", 0, 0x7FFFFFFF) end)
    if not ok then return nil, why end
    return send_route(REMOVE, id, {}, done)
end

----------------------------------------------------------------------
-- ext.objects.spawn: a ship or a building. Call it on one computer, it appears on all of them with the next tick.
-- true, or nil and the reason. true means: checked and sent. See docs/functions.md
-- done(OID, reason): optional, runs afterwards on the calling computer only. OID is nil if nothing was created.
----------------------------------------------------------------------
local SPAWN_REASONS = { "GUID is not a building or something that moves", "the position is outside the map", "no free place for this unit there",
    "the position is not on an island", "the island does not belong to Owner", "the building does not fit there", "no free building slot of this kind there",
    "the limit for this building is reached", "this building is a module and needs MainBuilding", "MainBuilding does not take this module",
    "MainBuilding is only for modules", "this building has no such Variation", "the game refused it",
    "Rotation, Variation, MainBuilding and Check are only for buildings" }
local SPAWN = { GUID = true, SessionGUID = true, x = true, z = true, Owner = true, Radius = true, Rotation = true, Variation = true,
                MainBuilding = true, Check = true }
local CHECKS, EVERY_CHECK = { Island = 1, IslandOwner = 2, Ground = 4, Unique = 8, Module = 16 }, 63     -- 32: other objects in the way
local function float_bits(v) return (unpack("<I4", pack("<f", v))) end
-- The order of these numbers is the one of SpawnRequest in luaext.c
local function spawn_request(o)
    only(o, "the object", SPAWN)
    local radius, rotation, checks = o.Radius or 0, o.Rotation or 0, EVERY_CHECK
    if not (math.type(radius) and radius >= 0 and radius <= 100) then error("Radius must be a number from 0 to 100", 0) end
    if not (math.type(rotation) and rotation >= 0 and rotation < 360 and rotation % 90 == 0) then error("Rotation must be 0, 90, 180 or 270", 0) end
    if o.Check == false then checks = 0
    elseif o.Check ~= nil and o.Check ~= true then
        only(o.Check, "Check", CHECKS)
        for name, bit in pairs(CHECKS) do
            if flag(o.Check[name], name) == 0 then checks = checks & ~bit end
        end
    end
    return { integer(o.GUID, "GUID", 1, 0x7FFFFFFF), integer(o.SessionGUID, "SessionGUID", 1, 0x7FFFFFFF), float_bits(place(o.x, "x")),
        float_bits(place(o.z, "z")), integer(o.Owner, "Owner", 0, 0xA8), float_bits(radius), math.tointeger(rotation // 90),
        integer(o.Variation or 0, "Variation", 0, 0xFFFF), o.MainBuilding and integer(o.MainBuilding, "MainBuilding", math.mininteger, math.maxinteger) or 0,
        checks }
end
-- OID, or nil and the reason. only_check: changes nothing
local function run_spawn(numbers, only_check)
    local ok, why = load_dll()
    if not ok then return nil, why end
    ok, why = write(pack("<i8i8i8i8i8i8i8i8i8i8i8", only_check and 1 or 0, table.unpack(numbers, 1, 10)))
    if not ok then return nil, why end
    local status, answer = dll.ext_spawn()
    if status == 1 then return answer end
    return nil, status == 0 and SPAWN_REASONS[answer] or status == -6 and "unexpected data in the game" or REASONS[status] or REASONS[-2]
end
local ordered, order = {}, 0
forget[#forget + 1] = function() ordered = {} end
function ext.objects.spawn(o, done)
    if done ~= nil and type(done) ~= "function" then return nil, "done must be a function" end
    local ok, numbers = pcall(spawn_request, o)
    if not ok then return nil, numbers end
    local there, why = run_spawn(numbers, true)
    if not there then return nil, why end
    order = order + 1
    ok, why = mp.send("Serp_LuaExt_spawn", { numbers, order })
    if ok then ordered[order] = done end
    return ok, why
end
mp.receiver("Serp_LuaExt_spawn", function(message, info)
    local numbers = message[1]
    if type(numbers) ~= "table" then return end
    for i = 1, 10 do if math.type(numbers[i]) ~= "integer" then return end end
    local oid, why = run_spawn(numbers)
    local done = info.mine and ordered[message[2]]
    if done then ordered[message[2]] = nil done(oid, why)
    elseif not oid then error("spawn: " .. why, 0) end
end)

----------------------------------------------------------------------
-- ext.save: data of mods inside the savegame. See docs/functions.md
-- Carrier: company name of participant 130. The game saves it and never shows it outside its scenario.
-- Every change travels through ext.mp, so all computers store the same.
----------------------------------------------------------------------
local save = {}
ext.save = save
local CARRIER, MARK = 130, "SerpExt1_"
local CARRIER_NAME = "Participants Participant(" .. CARRIER .. ") Profile CompanyName"
local known, stored   -- raw text and what is in it: name -> encoded value
local function stored_data()
    local raw, why = text.get(CARRIER_NAME)
    if not raw then return nil, why end
    if raw ~= known then             -- also after loading another savegame, no event needed
        local ok, data = false, nil
        if raw:sub(1, #MARK) == MARK then
            ok, data = pcall(function() return (decode(hex_unescape(raw:sub(#MARK + 1)), 1, true)) end)
            if not ok or type(data) ~= "table" then return nil, "the saved data is damaged" end
        end
        known, stored = raw, data or {}
    end
    return stored
end
-- Value of this name, nil if nothing is stored. nil and a reason if it cannot be read now. Always a new copy.
function save.get(name)
    local data, why = stored_data()
    if not data then return nil, why end
    if data[name] == nil then return nil end
    return (decode(data[name], 1, true))
end
-- how: "set" replaces everything, "change" only some fields, "add" counts one field up
local function check_save(name, how, value)
    if type(name) ~= "string" or name == "" then error("name must be a text", 0) end
    if how == "change" then
        for k in pairs(value.set) do if type(k) ~= "string" and type(k) ~= "number" and type(k) ~= "boolean" then error("bad field name", 0) end end
    elseif how == "add" then
        if type(value.field) ~= "string" and type(value.field) ~= "number" then error("field must be a text or a number", 0) end
        if not math.type(value.by) or value.by ~= value.by then error("a number is needed", 0) end
    end
end
-- Runs on all computers in the same tick
local function store(name, how, value)
    local data, why = stored_data()
    if not data then error(why, 0) end
    if how == "change" or how == "add" then
        local old
        if data[name] ~= nil then old = (decode(data[name], 1, true)) end
        if old == nil then old = {} end
        if type(old) ~= "table" then error("the saved value of " .. name .. " is not a table", 0) end
        if how == "add" then
            local v = old[value.field]
            if v ~= nil and not math.type(v) then error("the saved field " .. tostring(value.field) .. " is not a number", 0) end
            old[value.field] = (v or 0) + value.by
        else
            for _, k in ipairs(value.remove) do old[k] = nil end
            for k, v in pairs(value.set) do old[k] = v end
        end
        value = old
    end
    local new, out = {}, {}
    for k, v in pairs(data) do new[k] = v end
    if value ~= nil then
        local one = {}
        encode(value, one, 0)
        new[name] = table.concat(one)
    else new[name] = nil end
    encode(new, out, 0)
    local raw = table.concat(out)
    if next(new) == nil then raw = "m\0\0\0\0" end      -- an empty table counts as list otherwise
    raw = MARK .. hex_escape(raw)
    if #raw > 1000000 then error("too much data in the savegame", 0) end
    ts.Participants.GetParticipant(CARRIER).Profile.SetCompanyName(raw)
    -- The next change builds on what is readable now. If the game delayed the new name, that change would undo this one.
    if text.get(CARRIER_NAME) ~= raw then error("the saved data was not taken over at once", 0) end
end
local function save_functions(run)
    local function call(...)
        local ok, why = pcall(check_save, ...)
        if not ok then return nil, why end
        return run(...)
    end
    return {
        set = function(name, value) return call(name, "set", value) end,
        change = function(name, values, remove)
            if values ~= nil and type(values) ~= "table" or remove ~= nil and type(remove) ~= "table" then return nil, "values and remove must be tables" end
            return call(name, "change", { set = values or {}, remove = remove or {} })
        end,
        add = function(name, field, by) return call(name, "add", { field = field, by = by or 1 }) end,
    }
end
-- Use your ModID as name. value: as in ext.mp.send. true, or nil and the reason.
-- Takes effect with the next tick, also on the other computers. Reaches the savegame when the player saves.
-- save.set(name, value)             replaces everything stored under this name, nil deletes it
-- save.change(name, values, remove) replaces only the fields in values and deletes those in the list remove. The others stay
-- save.add(name, field, by)         adds a number to a field, 1 without by
-- Only change and add are safe if several computers write in the same tick.
for k, f in pairs(save_functions(function(name, how, value)
    local ok, why = stored_data()
    if not ok then return nil, why end
    return mp.send("Serp_LuaExt_save", { name = name, how = how, value = value })
end)) do save[k] = f end
mp.receiver("Serp_LuaExt_save", function(message)
    check_save(message.name, message.how, message.value)
    store(message.name, message.how, message.value)
end)
-- info.save in a receiver of ext.mp: the same functions, but at once and without a message, as the receiver runs on all computers.
function direct_save()
    local open = true
    local r = save_functions(function(...)
        if not open then return nil, "info.save works only while the receiver runs" end
        local ok, why = pcall(store, ...)
        if not ok then return nil, why end
        return true
    end)
    r.get = save.get
    return r, function() open = false end
end

----------------------------------------------------------------------
-- ext.ts: like ts, but everything that comes from it may be kept.
-- The game has only one common path for all objects of ts (Native/Documentation/reverse-engineering/lua-ts-path.md), so a kept
-- object answers for whatever was asked last. Here an object is only the way to it, and every access walks it anew from ts.
----------------------------------------------------------------------
local Way = {}
local ways = setmetatable({}, { __mode = "k" })       -- object -> its steps: a name, or a table with the arguments of a call
local function walk(steps)
    local o = ts
    for i = 1, #steps do
        if o == nil then return nil end
        local s = steps[i]
        if type(s) == "table" then o = o(table.unpack(s, 1, s.n)) else o = o[s] end
    end
    return o
end
local function way(steps, step, value)
    local t = type(value)
    if t ~= "userdata" and t ~= "function" and not (t == "table" and getmetatable(value)) then return value end
    local new = table.move(steps, 1, #steps, 1, {})
    new[#new + 1] = step
    local r = setmetatable({}, Way)
    ways[r] = new
    return r
end
function Way:__index(name)
    local steps = ways[self]
    local o = walk(steps)
    if o == nil then return nil end
    return way(steps, name, o[name])
end
function Way:__newindex(name, value)
    local o = walk(ways[self])
    if o == nil then error("this does not exist", 2) end
    o[name] = value
end
function Way:__call(...)
    local steps, list = ways[self], table.pack(...)
    for i = 1, list.n do
        if ways[list[i] or 0] then error("an object of ts cannot be an argument. Use a dot instead of a colon", 2) end
    end
    local f = walk(steps)
    if f == nil then error("this function does not exist", 2) end
    local r = table.pack(f(...))
    if r.n > 1 then return table.unpack(r, 1, r.n) end
    return way(steps, list, r[1])
end
function Way:__tostring()
    local r = "ts"
    for _, s in ipairs(ways[self]) do
        if type(s) == "table" then
            local a = {}
            for i = 1, s.n do a[i] = tostring(s[i]) end
            r = r .. "(" .. table.concat(a, ", ") .. ")"
        else r = r .. "." .. tostring(s) end
    end
    return r
end
ext.ts = setmetatable({}, Way)
ways[ext.ts] = {}

----------------------------------------------------------------------
-- Events: table.insert(g_LuaExt_Serp.event.OnObjectBuilt, function(e) ... end)
----------------------------------------------------------------------
local EVENTS = {}   -- name -> python = attribute, id = number in the DLL
for name in ([[SessionUnloaded SessionLeave AssetCreated AssetRemoved AssetWatcherDone QuestStarted QuestResolved
    DataUnload DataReload RenderTimer GUITimer GameTimer]]):gmatch("%S+") do
    EVENTS["On" .. name] = { python = "on" .. name }
end
-- Order of the fields as in copy_event (luaext.c). OID as in session.getObjectByID.
local FIELDS = {
    { "OnObjectSelected", "OID", "Flag" },
    { "OnObjectBuilt", "OID", "GUID", "Flag" },
    { "OnObjectDestroyed", "OID", "GUID", "Reason", "Value1C", "Owner", "OtherOwner", "x", "y", "z" },
    { "OnObjectGUIDChanged", "OID", "OldGUID", "NewGUID" },
    { "OnQuestObjectCollected", "OID", "GUID", "ListValue", "Value14" },
    { "OnGUIDUnlocked", "GUID", "Selector" },
    { "OnChangeSelection" },
}
for id, f in ipairs(FIELDS) do EVENTS[f[1]] = { python = "on" .. f[1]:sub(3), id = id } end
-- Events at the game's own functions, without Python. Numbers go on as in luaext.c
for _, f in ipairs{
    { "OnObjectOwnerChanged", "OID", "OldOwner", "NewOwner", "GUID" },
    { "OnAreaOwnerChanged", "AreaID", "OldOwner", "NewOwner" },     -- owner 65535: nobody
    { "OnGameLoaded", "NewGame" },
    { "OnItemActionCompleted", "ItemGUID", "Participant", "TargetOID", "TargetGUID", "OID", "GUID" },
    { "OnTradeFinished", "Participant", "Partner", "AreaID", "OID", "Money1", "Money2" },
    { "OnKeyPressed", "Key" },     -- only on the computer with the keyboard
    { "OnFrame" },                 -- called directly, see ext.frame
    { "OnQuestStateChanged", "GUID", "QuestID", "Participant", "OldState", "State" },
    { "OnDiplomacyChanged", "Participant", "Partner", "Added", "Removed" },
    { "OnReputationChanged", "Participant", "Partner", "Value" },
    { "OnObjectDamaged", "OID", "GUID", "Owner", "Attacker", "Damage", "HitPoints", "MaxHitPoints" },   -- before the hit
    { "OnItemEquipped", "OID", "GUID", "ItemGUID", "Slot" },
    { "OnItemUnequipped", "OID", "GUID", "ItemGUID", "Slot" },
    { "OnObjectSold", "OID", "GUID", "Participant" },
    { "OnObjectTransferChanged", "OID", "GUID", "TransferID", "State" },
    { "OnExpeditionChanged", "GUID", "Participant", "State" },
    { "OnIncidentStarted", "IncidentID", "Type", "AreaID", "OID", "GUID" },
    { "OnIncidentResolved", "IncidentID", "Type", "AreaID" },
    { "OnObjectPauseChanged", "OID", "GUID", "Reason", "Paused" },
    { "OnGUIDLocked", "GUID", "Selector" },
    { "OnShareTraded", "AreaID", "Owner", "Share", "OldHolder", "NewHolder" },
    { "OnIslandWarStarted", "AreaID", "Owner", "Attacker" },
    { "OnIslandWarEnded", "AreaID" },
    { "OnNewspaperPublished", "Participant" },
    { "OnResearchFinished", "GUID", "Participant" },
    { "OnIslandDiscovered", "Participant", "IslandID", "SessionID" },
} do
    FIELDS[#FIELDS + 1] = f
    EVENTS[f[1]] = { id = #FIELDS }
end

-- Names of the game (datasets.xml, KeyboardKeyType), from 0
local KEYS = {}
for name in ([[None Back Tab Return Shift Control Alt Pause CapsLock Escape Space PageUp PageDown End Home Left Up Right Down
    Print Insert Delete Digit0 Digit1 Digit2 Digit3 Digit4 Digit5 Digit6 Digit7 Digit8 Digit9 A B C D E F G H I J K L M N O P
    Q R S T U V W X Y Z LGui RGui Apps Numpad0 Numpad1 Numpad2 Numpad3 Numpad4 Numpad5 Numpad6 Numpad7 Numpad8 Numpad9
    NumpadMultiply NumpadAdd NumpadSubtract NumpadDecimal NumpadDivide F1 F2 F3 F4 F5 F6 F7 F8 F9 F10 F11 F12
    NumLock ScrollLock]]):gmatch("%S+") do KEYS[#KEYS + 1] = name end

local lists = {}
local function subscribe(name)
    local e = EVENTS[name]
    if e.id then
        local ok, why = load_dll()
        if not ok then return nil, why end
        if dll.ext_watch(e.id, 1) ~= 1 then
            return nil, "needs NativeModBase (it is missing, or it rejected these events)"
        end
        if not e.python then return true end
    end
    local ok, why = request("watch", e.python, not e.id)
    if not ok and e.id then dll.ext_watch(e.id, 0) end
    return ok, why
end

ext.event = setmetatable({}, {
    __index = function(_, name)
        if lists[name] then return lists[name] end
        if not EVENTS[name] then   -- no silent detour: the game's own events stay in "event"
            error("g_LuaExt_Serp.event." .. tostring(name) .. (event and event[name]
                and ": use the game's own event." .. name or ": unknown event"), 2)
        end
        local ok, why = subscribe(name)
        if not ok then error("g_LuaExt_Serp.event." .. name .. ": " .. tostring(why), 2) end
        lists[name] = {}
        ext.start()
        return lists[name]
    end,
    __newindex = function() error("use table.insert(g_LuaExt_Serp.event.<name>, callback)", 2) end,
})
-- Test without raising an error: ext.hasEvent("OnObjectBuilt") -> true, or nil and the reason
function ext.hasEvent(name)
    local ok, why = pcall(function() return ext.event[name] end)
    if ok then return true end
    return nil, why
end

local function fire(name, ...)
    local list = lists[name]
    if not list then return end
    -- A copy, so callbacks may add or remove entries. Errors stay here: they could crash the game.
    for _, callback in ipairs({ table.unpack(list) }) do
        local ok, why = pcall(callback, ...)
        if not ok then pcall(ext.on_error, name, why) end
    end
end

local function float(bits) return (unpack("<f", pack("<I4", bits & 0xFFFFFFFF))) end

local collected, trade   -- OnChangeSelection and OnTradeFinished can arrive in several pieces
local function native_event(id, more, ...)
    if not id then return false end
    local f = FIELDS[id]
    if f[1] == "OnChangeSelection" then
        collected = collected or {}
        for _, oid in ipairs{ ... } do collected[#collected + 1] = oid end
        if more == 0 then
            local all = collected
            collected = nil
            fire(f[1], all)
        end
        return true
    end
    if f[1] == "OnTradeFinished" and trade then
        local v = { ... }
        for i = 1, #v, 2 do trade.Goods[#trade.Goods + 1] = { GUID = v[i], Amount = v[i + 1] } end
        if more == 0 then
            local all = trade
            trade = nil
            fire(f[1], all)
        end
        return true
    end
    local e = {}
    for i = 2, #f do e[f[i]] = (select(i - 1, ...)) end
    if e.TargetOID == 0 then e.TargetOID, e.TargetGUID = nil, nil end
    if f[1] == "OnTradeFinished" then
        e.Goods = {}
        if more == 1 then trade = e return true end
    end
    if e.Key then e.Key = KEYS[e.Key + 1] or e.Key end
    if e.NewGame then e.NewGame = e.NewGame == 1 end
    if e.Paused then e.Paused = e.Paused == 1 end
    if e.Damage then e.Damage = float(e.Damage) end
    if f[1] == "OnQuestStateChanged" then e.OldState, e.State = STATES[e.OldState] or e.OldState, STATES[e.State] or e.State end
    if e.Added == 65535 then e.Added = nil end
    if e.Removed == 65535 then e.Removed = nil end
    if e.OID == 0 and e.GUID == 0 then e.OID, e.GUID = nil, nil end
    if e.x then e.x, e.y, e.z = float(e.x), float(e.y), float(e.z) end
    fire(f[1], e)
    return true
end

-- Called by the DLL about 20 times a second in real time, also during pause and in menus. Never raises.
-- This computer only and at any time: read, show things, send. Never change the world directly here.
-- Some errors of the game skip pcall. Repeated often enough they stop all Lua scripts, so a callback
-- that did not come back is removed and not called again.
local running
function ext.frame()
    local list = lists.OnFrame
    if not list then return end
    if running then
        for i = #list, 1, -1 do if list[i] == running then table.remove(list, i) end end
        running = nil
        pcall(ext.on_error, "OnFrame", "a callback was removed: it raised an error that pcall cannot catch")
    end
    for _, callback in ipairs({ table.unpack(list) }) do
        running = callback
        local ok, why = pcall(callback)
        running = nil
        if not ok then pcall(ext.on_error, "OnFrame", why) end
    end
end

-- Which trigger or quest started the running script with ActionExecuteScript: { Participant, GUID, QuestID }, also in multiplayer.
-- GUID: of the trigger. GUID and QuestID are missing if the game gives none. Only before the first coroutine.yield():
-- keep the table. nil and the reason if no action started the script.
function ext.trigger()
    local ok, why = load_dll()
    if not ok then return nil, why end
    local status, participant, guid, quest = dll.ext_trigger()
    if status ~= 1 then
        return nil, status == 0 and "no trigger started this script, or it has already yielded"
            or status == -8 and "needs NativeModBase (it is missing, or it rejected this part)" or REASONS[status] or REASONS[-2]
    end
    return { Participant = participant ~= 0xFFFF and participant or nil, GUID = guid ~= 0 and guid or nil, QuestID = quest ~= 0 and quest or nil }
end

local pump   -- see ext.popup
local look_for_game, hook_leaving   -- see ext.game
local tick, reported = 0, 0
ext.lost = 0   -- events dropped because more than 4096 were waiting
-- Delivers waiting events. Runs by itself every game tick, more often is harmless.
function ext.poll()
    look_for_game()                     -- first, so that a mod is set up before the events arrive
    pump()
    if dll then close_leftovers() end
    if not next(lists) then return end
    tick = tick + 1
    local by_python = false
    for name in pairs(lists) do
        by_python = by_python or not EVENTS[name].id   -- the others wait in the DLL
        if tick % 200 == 0 then subscribe(name) end   -- repairs subscriptions the game has dropped
    end
    -- The limit keeps one tick short if a mass event arrives
    if dll.ext_event then
        for _ = 1, 512 do if not native_event(dll.ext_event()) then break end end
        ext.lost = select(4, dll.ext_info()) or 0
    end
    if by_python then
        local answer, why = request("poll", 512)
        if not answer then
            if tick % 200 == 1 then pcall(ext.on_error, "poll", why) end
        else
            for _, e in ipairs(answer[1]) do
                fire("On" .. e[1]:sub(3), table.unpack(e, 2))
            end
            ext.lost = ext.lost + answer[2]
        end
    end
    if ext.lost > reported then
        reported = ext.lost
        pcall(ext.on_error, "poll", "events lost so far: " .. ext.lost)
    end
end

local generation, hooked = 0, false
-- (Re)starts delivery. A running older loop ends itself.
function ext.start()
    generation = generation + 1
    local mine = generation
    if not (system and system.start) then return end   -- offline: call ext.poll() yourself
    system.start(function()
        while mine == generation do
            local ok, why = pcall(ext.poll)
            if not ok then pcall(ext.on_error, "poll", why) end
            coroutine.yield()
        end
    end, "Serp_LuaExt_NoStopGameLeft_" .. mine)   -- the name keeps Serp's StopAllThreads away
    hook_leaving()
    -- Coroutines can be lost when a game is loaded
    if not hooked and event and event.OnSessionEnter then
        hooked = true
        table.insert(event.OnSessionEnter, function() pcall(ext.start) end)
    end
end

----------------------------------------------------------------------
-- ext.popup: windows with free text and up to 3 buttons, only on this computer. Needs the mod's assets.xml.
----------------------------------------------------------------------
local popup = {}
ext.popup = popup
local HEADER, MAX_BUTTONS = 1500009980, 3   -- then text and buttons, as in assets.xml and luaext.c. The game shows no more.
local waiting, shown = {}, nil
forget[#forget + 1] = function() waiting, shown = {}, nil end
local function popup_done(button)
    local p = shown
    shown = nil
    if not p or not p.OnClose then return end
    local ok, why = pcall(p.OnClose, button)
    if not ok then pcall(ext.on_error, "popup", why) end
end
-- One window at a time, because all share the same texts. Also notices windows that vanished without a button.
function pump()
    look_after_cards()
    if not shown and not waiting[1] then return end
    local status, _, ours = dll.ext_popup()
    if status ~= 1 then return end          -- try again later
    if shown and ours == 0 then popup_done(nil) end
    if shown or ours == 1 or not waiting[1] then return end
    local p = waiting[1]
    for i, s in ipairs(p.texts) do
        local ok, why = text.setLabel(HEADER + i - 1, s)
        if not ok then table.remove(waiting, 1) pcall(ext.on_error, "popup", why) return end
    end
    status = dll.ext_popup(#p.texts - 2)
    if status == 1 then shown = p end
    if status == 0 or status == -3 then return end          -- refused at this moment, again later
    table.remove(waiting, 1)
    if status ~= 1 then pcall(ext.on_error, "popup", REASONS[status] or REASONS[-2]) end
end
function listen()
    if not ext.hasEvent("OnFrame") then return ext.start() end       -- then only while the game is not paused
    local frames = ext.event.OnFrame
    for _, f in ipairs(frames) do if f == pump then return end end
    table.insert(frames, pump)
end
-- { Header, Text, Buttons = { "Yes", "No" }, OnClose = function(button) end } -> true, or nil and the reason
-- button: its number, or nil if the window vanished without one, for example because the session changed.
-- Not called any more once the game has been left.
-- Several windows wait for each other. OnClose runs on this computer only: change the world with ext.mp.send.
function popup.show(p)
    if type(p) ~= "table" then return nil, "needs a table" end
    for k in pairs(p) do
        if k ~= "Header" and k ~= "Text" and k ~= "Buttons" and k ~= "OnClose" then return nil, "unknown field " .. tostring(k) end
    end
    if p.OnClose ~= nil and type(p.OnClose) ~= "function" then return nil, "OnClose must be a function" end
    local buttons = p.Buttons or { "OK" }
    if type(buttons) ~= "table" or #buttons < 1 or #buttons > MAX_BUTTONS then return nil, "needs 1 to " .. MAX_BUTTONS .. " buttons" end
    local texts = { p.Header or "", p.Text or "", table.unpack(buttons) }
    for i, s in ipairs(texts) do
        if type(s) ~= "string" or #s > 4000 or s:find("\0", 1, true) or not balanced(s, "[%[%]]") then
            return nil, "text " .. i .. " is no text, too long or has unmatched square brackets"
        end
    end
    local ok, why = text.label(HEADER)
    if not ok then return nil, why == "no text has this GUID" and "the mod Serp_LuaExtension is not active" or why end
    waiting[#waiting + 1] = { texts = texts, OnClose = p.OnClose }
    listen()
    return true
end
-- Called by the buttons in assets.xml, on the computer where the button was clicked
function popup.pressed(button) if shown then popup_done(button) end end

----------------------------------------------------------------------
-- ext.game: beginning and end of a game. Lua variables and threads survive loading another savegame.
----------------------------------------------------------------------
local game = {}
ext.game = game
local running, games_seen, resumed = false, 0, false
local starts, ends, threads, thread_number = {}, {}, {}, 0
local function put_entry(list, name, f)      -- true if the name is new
    for _, e in ipairs(list) do if e.name == name then e.f = f return false end end
    list[#list + 1] = { name = name, f = f }
    return true
end
local function check_entry(name, f)
    if type(name) ~= "string" or name == "" then error("name must be a text", 3) end
    if type(f) ~= "function" then error("needs a function", 3) end
end
-- Runs f at once up to its first wait, the rest with the ticks of the game. The outer coroutine is what the game keeps:
-- it ends itself when the thread is dropped, so nothing inside "system" has to be changed.
local function run_thread(where, f, ...)
    thread_number = thread_number + 1
    local id, values = thread_number, table.pack(...)
    local inner = coroutine.create(function()
        local ok, why = pcall(f, table.unpack(values, 1, values.n))
        if not ok then pcall(ext.on_error, where, why) end
    end)
    threads[id] = true
    local function step()
        if not threads[id] then return false end
        local ok, why = coroutine.resume(inner)
        if not ok then pcall(ext.on_error, where, why) end      -- some errors of the game skip pcall
        if coroutine.status(inner) ~= "dead" then return true end
        threads[id] = nil
        return false
    end
    if not step() then return end
    if not (system and system.start) then threads[id] = nil return end
    system.start(function() repeat coroutine.yield() until not step() end, "Serp_LuaExt_Game_" .. id)
end
-- discard: the waiting events still belong to the game that ends
local function finish(discard)
    resumed = false
    if running then
        running = false
        for _, e in ipairs({ table.unpack(ends) }) do
            local ok, why = pcall(e.f)
            if not ok then pcall(ext.on_error, "onEnd " .. e.name, why) end
        end
    end
    threads = {}
    for _, f in ipairs(forget) do f() end
    if discard and next(lists) and dll.ext_event then
        for _ = 1, 100000 do if not dll.ext_event() then break end end
    end
end
-- The DLL counts finished loadings, so none is missed, not even the one before the first script.
function look_for_game()
    if not dll.ext_game then return end
    local count, new = dll.ext_game()
    if not count or count == games_seen and not (resumed and not running and count > 0) then return end
    local again = count == games_seen
    if running then finish(false) end   -- the end went unnoticed. Otherwise all there is belongs to the new game already
    games_seen, resumed, running = count, false, { NewGame = new == 1 and not again, Resumed = again }
    for _, e in ipairs({ table.unpack(starts) }) do run_thread("onStart " .. e.name, e.f, { NewGame = running.NewGame, Resumed = running.Resumed }) end
end
-- Leaving a game, also by loading another one, closes its interface: state 63, maybe 171, then 170. Seen nowhere else.
-- The title screen only hides a single player game. "Continue" brings it back without loading, state 60 comes then as well.
local leaving, leave_hooked = false, false
local function on_leave(state)
    if state == 60 then resumed = not running end        -- the next tick starts it, unless a game was loaded anyway
    if state == 170 and leaving then leaving = false finish(true)
    elseif state ~= 171 then leaving = state == 63 end
end
function hook_leaving()
    if leave_hooked or not (event and event.OnLeaveUIState) then return end
    leave_hooked = true
    -- an error in here would crash the game
    table.insert(event.OnLeaveUIState, function(state)
        local ok, why = pcall(on_leave, state)
        if not ok then pcall(ext.on_error, "leaving", why) end
    end)
end
hook_leaving()

local function ready()
    local ok, why = load_dll()
    if not ok then return nil, why end
    if not dll.ext_game() then return nil, "needs NativeModBase (it is missing, or it rejected this part)" end
    if generation == 0 then ext.start() end
    return true
end
-- f({ NewGame, Resumed }) runs once for every game, also for the one that runs already, and again after the title screen. It is a thread and may wait.
-- The same name replaces the function without running it again, so the script may be started any number of times.
function game.onStart(name, f)
    check_entry(name, f)
    local ok, why = ready()
    if not ok then return nil, why end
    look_for_game()
    if put_entry(starts, name, f) and running then run_thread("onStart " .. name, f, { NewGame = running.NewGame, Resumed = running.Resumed }) end
    return true
end
-- f() runs when the game is left. Only tidy up Lua here, the world is about to vanish.
function game.onEnd(name, f)
    check_entry(name, f)
    local ok, why = ready()
    if not ok then return nil, why end
    look_for_game()
    put_entry(ends, name, f)
    return true
end
-- Like system.start, but ends with the game and reports errors. true, or nil and the reason
function game.thread(f, ...)
    if type(f) ~= "function" then error("needs a function", 2) end
    local ok, why = ready()
    if not ok then return nil, why end
    look_for_game()
    if not running then return nil, "no game is running" end
    run_thread("thread", f, ...)
    return true
end
function game.isRunning()
    local ok, why = ready()
    if not ok then return nil, why end
    look_for_game()
    return running ~= false
end

-- true, or nil and the reason. events: whether the object events are available as well
function ext.available()
    local ok, why = request("get", "None")
    if why then return nil, why end
    local _, _, events = dll.ext_info()
    return true, events == 1
end

g_LuaExt_Serp = ext
return ext
