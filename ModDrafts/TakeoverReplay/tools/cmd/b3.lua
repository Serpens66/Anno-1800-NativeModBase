-- state of island B
local a = AREA(B.area) LOG("area owner", a and a.Owner, "kontor", a and a.KontorOID, "ai", AI(B.new, B.area))
local t, n = BYGUID(B.area, B.new) LOG("world", n, t)
local m, listed = {}, 0
for g in pairs(t) do m[g] = COUNT(B.new, B.area, g) end LOG("model", m)
for _, o in ipairs(X.objects.list{ SessionGUID = S0, AreaID = B.area, Owner = B.new }) do if KNOWN(B.new, o.OID).listed then listed = listed + 1 end end
LOG("listed in model", listed, "of", n)
