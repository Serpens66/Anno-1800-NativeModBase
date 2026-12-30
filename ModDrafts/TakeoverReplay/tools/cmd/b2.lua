LOG("before", BYGUID(B.area, 0)) LOG("ai before", AI(B.new, B.area))
LOG("takeover", TP.takeover(B.area, B.new))
for i = 1, 10 do W(3) local a = AREA(B.area) LOG(i, "area owner", a and a.Owner, "kontor", a and a.KontorOID, "ai", AI(B.new, B.area), "objects of AI", (select(2, BYGUID(B.area, B.new)))) end
LOG("by GUID", BYGUID(B.area, B.new))
