local now = {} for _, o in ipairs(X.objects.list{ SessionGUID = "all", AreaID = T.area, AllStates = true }) do now[o.OID] = o end
local kept, moved, lost, left = 0, 0, {}, {}
for _, o in ipairs(T.list) do local n = now[o.OID]
    if not n then lost[o.GUID] = (lost[o.GUID] or 0) + 1
    elseif n.Owner == 0 and n.GUID == o.GUID and n.x == o.x and n.z == o.z then kept = kept + 1
    else left[o.GUID .. "/" .. tostring(n.Owner)] = (left[o.GUID .. "/" .. tostring(n.Owner)] or 0) + 1 end
end
LOG("of", #T.list, "kept with same OID", kept, "lost", lost, "other owner", left)
LOG("player", BYGUID(T.area, 0)) LOG("old owner", BYGUID(T.area, T.owner)) LOG("ai", AI(T.owner, T.area))
local a = AREA(T.area) LOG("area", a)
