-- Compare the island with the state remembered by m.lua. NEW is the new owner
local links, n, bare, at = LINKS(T.area, NEW or 0)
local ok, wrong, missing, ruins, intact = 0, 0, {}, {}, {}
for k, p in pairs(T.links) do if links[k] == p then ok = ok + 1 elseif links[k] then wrong = wrong + 1 else local g = k:match("^%d+") missing[g] = (missing[g] or 0) + 1 end end
for oid, o in pairs(at) do local s, r = TP.ruin(oid, 0) local t = r == 1 and ruins or intact t[o.GUID] = (t[o.GUID] or 0) + 1 end
LOG("modules before", T.n, "same main building", ok, "wrong", wrong, "missing", missing, "all links now", n)
local same = 0 for oid in pairs(T.oids) do if at[oid] then same = same + 1 end end
LOG("objects before", T.count, "same OID now", same)
LOG("ruins", ruins, "intact", intact)
local a = AREA(T.area) LOG("owner", a and a.Owner, "kontor", a and a.KontorOID)
