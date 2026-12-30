-- The player takes the main island of AI 26, which keeps the other one
T = { area = 8706, owner = 26 }
T.list = X.objects.list{ SessionGUID = "all", AreaID = T.area, Owner = T.owner, AllStates = true }
DRAIN(26, 8706)
local k = 0 for _, o in ipairs(T.list) do if KNOWN(26, o.OID).listed then k = k + 1 end end
LOG("objects", #T.list, "known to the AI", k, AI(26, 8706))
LOG("takeover", TP.takeover(8706, 0))
W(10) LOG("records read", DRAIN(26, 8578))
k = 0 local e for _, o in ipairs(T.list) do local r = KNOWN(26, o.OID) if r.status == 1 and r.id then e = e or r end if r.listed then k = k + 1 end end
LOG("known afterwards", k, "example", KNOWN(26, T.list[5].OID), e, AI(26, 8706))