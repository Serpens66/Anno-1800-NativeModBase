-- Repair every ruin with Vanilla's own function, then look at the farms
local n, left = 0, 0
for _, o in ipairs(X.objects.list{ SessionGUID = "all", AreaID = T.area, Owner = 0, AllStates = true }) do
    local s, r = TP.ruin(o.OID, 0) if r == 1 then n = n + 1 s, r = TP.ruin(o.OID, 1) if r == 1 then left = left + 1 end end
end
LOG("repaired", n, "still ruins", left)
