-- B: buildings on the player's island. Then b2 hands the island to an AI
local own for _, a in ipairs(X.areas.list() or {}) do if a.Owner == 0 and a.SessionGUID == S0 and a.KontorOID then own = a break end end
B = { area = own.AreaID, new = A and A.owner } LOG("B", B, own)
local k = OBJ(own.KontorOID)
local function make(guid, n, extra) for i = 1, n do
    local t = { GUID = guid, x = k.x, z = k.z, Radius = 100, Owner = 0 } for q, v in pairs(extra or {}) do t[q] = v end
    local id, why = SPAWN(t) LOG("spawn", guid, id, why) B.last = id
end end
make(1010343, 6) make(1010266, 3)
make(1010265, 1) B.farm = B.last
if B.farm and FIELD then local f = OBJ(B.farm) make(FIELD, 6, { MainBuilding = B.farm, x = f.x, z = f.z }) end
LOG("by GUID", BYGUID(B.area, 0))
