local k = OBJ(TGT.kontor)
for i = 0, 11 do
    local w = i * math.pi / 6
    local s = ASK("place " .. i, S, { GUID = 100438, SessionGUID = G, x = k.x + math.cos(w) * 90, z = k.z + math.sin(w) * 90, Owner = ME, Radius = 40 })
    if s then W(5) local o = OBJ(s) C("Object.kill", {}, { OID = s }) W(5)
        LOG("move", C("Object.SetMove", { math.floor(o.x), 0, math.floor(o.z) }, { OID = SHIP.OID })) W(5) local n = OBJ(SHIP.OID) LOG("ship", n and n.x, n and n.z) break end
end
LOG("war", pcall(ts.Participants.SetDeclareWar, ME, TGT.owner)) W(5)
LOG("look", pcall(ts.MetaObjects.CheatLookAtObject, SHIP.OID))
