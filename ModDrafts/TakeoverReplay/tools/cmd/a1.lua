-- A: AI island with a living model. AREA_A is set by hand or found: most objects of an AI
local best
for _, a in ipairs(X.areas.list() or {}) do if a.Owner and a.Owner > 3 and a.SessionGUID == S0 then
    local s = AI(a.Owner, a.AreaID)
    if s.model and s.objects > 3 and (not best or s.objects > best.n) then best = { n = s.objects, area = a.AreaID, owner = a.Owner, kontor = a.KontorOID } end
end end
A = best LOG("A", A) if not A then return end
local list = X.objects.list{ SessionGUID = S0, AreaID = A.area, Owner = A.owner }
local pick
for _, o in ipairs(list) do local k = KNOWN(A.owner, o.OID) if k.listed and o.GUID == 1010343 then pick = o break end end
if not pick then for _, o in ipairs(list) do if o.OID ~= A.kontor and KNOWN(A.owner, o.OID).listed and (o.GUID == 1010266 or o.GUID == 1010267) then pick = o break end end end
LOG("pick", pick) if not pick then return end
local function now(t) LOG(t, "known", KNOWN(A.owner, pick.OID), "count", COUNT(A.owner, A.area, pick.GUID), "ai", AI(A.owner, A.area), "world", (BYGUID(A.area, A.owner))[pick.GUID]) end
now("before")
LOG("remove", TP.report(pick.OID, 1), "drained", DRAIN(A.owner, A.area)) W(3) now("after remove")
LOG("add", TP.report(pick.OID, 0), "drained", DRAIN(A.owner, A.area)) W(3) now("after add")
