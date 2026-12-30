-- both islands of the AI: world against model, also usable after loading (finds the islands again)
local new = 26
for _, a in ipairs(X.areas.list() or {}) do if (a.Owner == new or a.Owner == 27) and a.SessionGUID == S0 then
    local g, n = BYGUID(a.AreaID, a.Owner) local miss, listed = {}, 0
    for _, o in ipairs(X.objects.list{ SessionGUID = S0, AreaID = a.AreaID, Owner = a.Owner }) do
        if KNOWN(a.Owner, o.OID).listed then listed = listed + 1 else miss[o.GUID] = (miss[o.GUID] or 0) + 1 end
    end
    LOG("island", a.AreaID, "owner", a.Owner, "world", n, "listed", listed, "missing", miss, AI(a.Owner, a.AreaID), g)
end end