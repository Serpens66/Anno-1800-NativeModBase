-- A3: does an add record for a building of another owner make the AI adopt it?
local k = OBJ(A.kontor)
local oid, why = SPAWN{ GUID = 1010266, x = k.x, z = k.z, Radius = 100, Owner = 0, Check = { IslandOwner = false } }
LOG("spawned for player", oid, why) if not oid then return end
W(5)
LOG("add record", TP.report(oid, 0), "drained", DRAIN(A.owner, A.area)) W(10)
local o = OBJ(oid) LOG("owner now", o and o.Owner, "known", KNOWN(A.owner, oid))
A.foreign = oid