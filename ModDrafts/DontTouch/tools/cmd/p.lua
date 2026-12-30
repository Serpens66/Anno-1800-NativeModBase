-- The largest AI island of the Old World. Remember everything on it
local best
for _, a in ipairs(X.areas.list() or {}) do if a.Owner and a.Owner > 7 and a.Owner < 40 and a.SessionGUID == S0 and a.KontorOID then
    local _, n = BYGUID(a.AreaID, a.Owner)
    if n > (best and best.n or 0) then best = { n = n, area = a.AreaID, owner = a.Owner, kontor = a.KontorOID } end
end end
T = best LOG("T", T)
T.list = X.objects.list{ SessionGUID = "all", AreaID = T.area, Owner = T.owner, AllStates = true }
LOG("before", BYGUID(T.area, T.owner)) LOG("ai", AI(T.owner, T.area))
LOG("first object", T.list[1])
