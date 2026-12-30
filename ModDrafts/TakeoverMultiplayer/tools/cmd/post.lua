-- both: compare each taken island with the remembered state
for id, p in pairs(PRE) do
    local a for _, x in ipairs(X.areas.list()) do if x.AreaID == id then a = x end end
    LOG("CMP area", id, "owner before", p.owner, "now", a.Owner, "kontor", p.kontor, a.KontorOID)
    DUMP(id, NAME or "post")
    local _, _, now = STATE(id) local at = {} for _, l in ipairs(now) do local o, g, w, r, q = l:match("^(%-?%d+) (%d+) (%d+) ruin (%S+) parent (%S+)") at[o] = { g, w, r, q } end
    local n, kept, link, linkok, ruin, gone, ruing, intact = 0, 0, 0, 0, 0, {}, {}, {}
    for _, l in ipairs(p.lines) do local o, g, w, r, q = l:match("^(%-?%d+) (%d+) (%d+) ruin (%S+) parent (%S+)")
        if tonumber(w) == p.owner then n = n + 1 local z = at[o]
            if z and tonumber(z[2]) == a.Owner then kept = kept + 1 local t = z[3] == "1" and ruing or intact t[#t + 1] = g if z[3] == "1" then ruin = ruin + 1 end else gone[#gone + 1] = g end
            if q ~= "0" and q ~= "-" then link = link + 1 if z and z[4] == q then linkok = linkok + 1 end end end end
    local function cnt(t) local c, s = {}, {} for _, g in ipairs(t) do c[g] = (c[g] or 0) + 1 end for g, k in pairs(c) do s[#s + 1] = g .. "x" .. k end table.sort(s) return table.concat(s, " ") end
    LOG("CMP result", id, "objects", n, "same OID", kept, "links before", link, "same link", linkok, "ruins", ruin)
    LOG("CMP gone", cnt(gone)) LOG("CMP ruined", cnt(ruing)) LOG("CMP intact", cnt(intact))
end
