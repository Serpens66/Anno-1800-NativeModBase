-- A2: foreign building on the AI island, once reported by the game itself, once after ChangeOwner without any record
local k = OBJ(A.kontor)
local oid, why = SPAWN{ GUID = 1010266, x = k.x, z = k.z, Radius = 100, Owner = 0, Check = { IslandOwner = false } }
LOG("spawned for player", oid, why) if not oid then return end
local function now(t) local o = OBJ(oid) LOG(t, "owner", o and o.Owner, "known", KNOWN(A.owner, oid), "count", COUNT(A.owner, A.area, 1010266), "ai", AI(A.owner, A.area)) end
now("at once") DRAIN(A.owner, A.area) W(5) now("after the AI read the record")
LOG("remove record", TP.report(oid, 1)) DRAIN(A.owner, A.area) W(3) now("removed")
LOG("owner 0", TP.owner(oid, 0)) W(3) LOG("owner AI", TP.owner(oid, A.owner)) W(3) DRAIN(A.owner, A.area) W(5) now("after ChangeOwner only")
LOG("add", TP.report(oid, 0)) DRAIN(A.owner, A.area) W(3) now("after add")
A.spawned = oid
