-- shared helpers
X = g_LuaExt_Serp
S0 = 180023   -- Old World
function W(n) for _ = 1, n or 5 do coroutine.yield() end end
function OBJ(oid) for _, o in ipairs(X.objects.list{ SessionGUID = "all", AllStates = true } or {}) do if o.OID == oid then return o end end end
-- f with a status first, repeated while the AI's job is running on its thread (-20)
function TRY(f, ...)
    local r
    for _ = 1, 600 do r = table.pack(f(...)) if r[1] ~= -20 then break end coroutine.yield() end
    return table.unpack(r, 1, r.n)
end
function AI(p, area)
    local s, records, map, models, here, objects, settle, drop = TRY(TP.ai, p, area)
    return { status = s, records = records, map = map, models = models, model = here == 1, objects = objects, settle = settle, drop = drop }
end
function KNOWN(p, oid) local s, id, listed = TRY(TP.known, p, oid) return { status = s, id = id, listed = listed == 1 } end
function COUNT(p, area, guid) local s, n = TRY(TP.guid, p, area, guid) return s == 1 and n or "status " .. tostring(s) end
-- waits until the AI has read all its records
function DRAIN(p, area)
    for i = 1, 1500 do local a = AI(p, area) if a.status == 1 and a.records == 0 then return i end W(1) end
    return "records not read"
end
function BYGUID(area, owner)
    local t, n = {}, 0
    for _, o in ipairs(X.objects.list{ SessionGUID = "all", AreaID = area, Owner = owner } or {}) do t[o.GUID] = (t[o.GUID] or 0) + 1 n = n + 1 end
    return t, n
end
function AREA(id) for _, a in ipairs(X.areas.list() or {}) do if a.AreaID == id then return a end end end
function SPAWN(t)
    local r
    t.SessionGUID = t.SessionGUID or S0
    local ok, why = X.objects.spawn(t, function(...) r = table.pack(...) end)
    if not ok then return nil, why end
    for _ = 1, 60 do if r then break end coroutine.yield() end
    if not r then return nil, "no answer" end
    return r[1], r[2]
end
FIELD = 1010273   -- potato field
