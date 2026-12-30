-- Pirate island: the profile keeps Vanilla's Destroy
C = X.objects.list{ SessionGUID = "all", AreaID = 9410, Owner = 17, AllStates = true }
LOG("before", #C) LOG("takeover", TP.takeover(9410, 0)) W(20)
local now = {} for _, o in ipairs(X.objects.list{ SessionGUID = "all", AreaID = 9410, AllStates = true }) do now[o.OID] = o end
local t = {} for _, o in ipairs(C) do local x = now[o.OID] if x then t[o.GUID .. "/" .. tostring(x.Owner)] = (t[o.GUID .. "/" .. tostring(x.Owner)] or 0) + 1 end end
LOG("still there", t) LOG("player", BYGUID(9410, 0))