-- AI 26 takes the island of AI 27. The profile of 27 says DontTouch, the result must be Vanilla
C = X.objects.list{ SessionGUID = "all", AreaID = 8578, Owner = 27, AllStates = true }
LOG("before", BYGUID(8578, 27))
LOG("takeover", TP.takeover(8578, 26))
for i = 1, 60 do W(10) local a = AREA(8578) if i % 10 == 0 then LOG(i, "owner", a and a.Owner, "ai", AI(26, 8578), (select(2, BYGUID(8578, 26)))) end end
local now = {} for _, o in ipairs(X.objects.list{ SessionGUID = "all", AreaID = 8578, AllStates = true }) do now[o.OID] = o end
local n = 0 for _, o in ipairs(C) do if now[o.OID] then n = n + 1 end end
LOG("of", #C, "still there", n, "new owner", BYGUID(8578, 26))