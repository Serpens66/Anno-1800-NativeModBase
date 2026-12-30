-- C: island of another AI, taken by A.owner
A = { owner = 26 }
for _, a in ipairs(X.areas.list() or {}) do if a.Owner == 29 and a.SessionGUID == S0 then B = { area = a.AreaID, new = A.owner } end end
C = B LOG("C", B, "old AI", AI(29, B.area)) LOG("before", BYGUID(B.area, 29))
LOG("takeover", TP.takeover(B.area, B.new))
for i = 1, 3 do W(4) local a = AREA(B.area) local s = AI(B.new, B.area)
    if i < 6 or i % 5 == 0 then LOG(i, "area owner", a and a.Owner, "kontor", a and a.KontorOID, "ai", s, "objects of AI", (select(2, BYGUID(B.area, B.new)))) end end
LOG("by GUID", BYGUID(B.area, B.new))