LOG("takeover", TP.takeover(T.area, 0))
for i = 1, 6 do W(4) local a = AREA(T.area) LOG(i, "owner", a and a.Owner, "kontor", a and a.KontorOID, "player", (select(2, BYGUID(T.area, 0))), "old", (select(2, BYGUID(T.area, T.owner)))) end
