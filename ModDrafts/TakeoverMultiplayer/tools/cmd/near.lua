-- host takes 25, client takes 26. A ship made on the water shows a free place, then the flagship jumps there
local want = ME == 0 and 25 or 26
for id, p in pairs(PRE) do if p.owner == want then TGT = p TGT.area = id end end
local k = OBJ(TGT.kontor) LOG("kontor", k.x, k.z)
local dx, dz = SHIP.x - k.x, SHIP.z - k.z local l = math.sqrt(dx * dx + dz * dz)
local s = ASK("place", S, { GUID = 100438, SessionGUID = G, x = k.x + dx / l * 110, z = k.z + dz / l * 110, Owner = ME, Radius = 70 }) W(5)
local o = s and OBJ(s)
if o then LOG("free", o.x, o.z) LOG("kill", C("Object.kill", {}, { OID = s })) W(5)
    LOG("move", C("Object.SetMove", { math.floor(o.x), 0, math.floor(o.z) }, { OID = SHIP.OID })) W(5) local n = OBJ(SHIP.OID) LOG("ship", n and n.x, n and n.z) end
LOG("war", pcall(ts.Participants.SetDeclareWar, ME, want)) W(5)
LOG("look", pcall(ts.MetaObjects.CheatLookAtObject, TGT.kontor))
