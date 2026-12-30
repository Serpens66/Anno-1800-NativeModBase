-- both: remember both AI islands
PRE = PRE or {}
for _, a in ipairs(X.areas.list()) do if a.Owner == 25 or a.Owner == 26 then DUMP(a.AreaID, "pre" .. a.AreaID)
    local _, _, t = STATE(a.AreaID) PRE[a.AreaID] = { owner = a.Owner, kontor = a.KontorOID, lines = t } end end
