-- both computers: helpers. Reading only, nothing here changes the game
S, C, G = X.objects.spawn, X.mp.call, S0
ME = ts.Participants.GetGetCurrentParticipantID()
function ASK(name, f, ...)
    local r, a = nil, table.pack(...)
    a[a.n + 1] = function(...) r = table.pack(...) end
    local ok, why = f(table.unpack(a, 1, a.n + 1))
    if not ok then LOG(name, "REFUSED", why) return nil, why end
    for _ = 1, 40 do if r then break end coroutine.yield() end
    LOG(name, "sent", "done:", r and r[1], r and r[2])
    return r and r[1], r and r[2]
end
-- every object of an island with owner, ruin state and main building, one line each, sorted
function STATE(area)
    local t, c = {}, { objects = 0, ruins = 0, linked = 0, owners = {} }
    for _, o in ipairs(X.objects.list{ SessionGUID = "all", AreaID = area, AllStates = true } or {}) do
        local _, ruin = TP.ruin(o.OID, 0) local s, p = TP.parent(o.OID)
        if o.Owner < 80 then
            t[#t + 1] = string.format("%d %d %d ruin %s parent %s %.2f/%.2f", o.OID, o.GUID, o.Owner, tostring(ruin), s == 1 and tostring(p) or "-", o.x, o.z)
            c.objects = c.objects + 1 c.owners[o.Owner] = (c.owners[o.Owner] or 0) + 1
            if ruin == 1 then c.ruins = c.ruins + 1 end
            if s == 1 and p ~= 0 then c.linked = c.linked + 1 end
        end
    end
    table.sort(t)
    local own = {} for k, n in pairs(c.owners) do own[#own + 1] = k .. ":" .. n end table.sort(own)
    c = string.format("objects %d ruins %d linked %d owners %s", c.objects, c.ruins, c.linked, table.concat(own, " "))
    local h = 0 for _, l in ipairs(t) do for i = 1, #l do h = (h * 31 + l:byte(i)) & 0xFFFFFFFFFFFF end end
    return h, c, t
end
-- compare in the first tick after the same full 5 seconds of game time
function SYNC()
    local n = ts.GameClock.CorporationTime // 5000
    while ts.GameClock.CorporationTime // 5000 == n do coroutine.yield() end
    return ts.GameClock.CorporationTime
end
function CMP(name)
    local time = SYNC()
    local h, n = 0, 0
    for _, o in ipairs(X.objects.list{ SessionGUID = "all" } or {}) do n = n + 1 h = (h * 31 + (o.OID ~ o.GUID * 7 ~ o.Owner * 131)) & 0xFFFFFFFFFFFF end
    LOG("CMP " .. name, time, "all objects", n, h)
    for _, a in ipairs(X.areas.list() or {}) do if a.SessionGUID == G and a.KontorOID then
        local s, c = STATE(a.AreaID) LOG("CMP " .. name, time, "area", a.AreaID, "owner", a.Owner, "state", s, c)
    end end
end
function DUMP(area, name) local time = SYNC() local h, c, t = STATE(area) LOG("DUMP " .. name, time, h, c) for _, l in ipairs(t) do LOG("D " .. name, l) end end
LOG("I am", ME, "peers", X.mp.peers()) CMP("start2")
for _, o in ipairs(X.objects.list{ Owner = ME, GUID = 101121 }) do SHIP = o LOG("flagship", o) end
for _, a in ipairs(X.areas.list()) do if a.Owner and a.Owner >= 25 and a.Owner < 40 then LOG("ai", a) end end
