LOG("sessions", X.objects.sessions())
for _, a in ipairs(X.areas.list() or {}) do if a.Owner then
    local _, n = BYGUID(a.AreaID, a.Owner)
    LOG("area", a.AreaID, "owner", a.Owner, "objects", n, "kontor", a.KontorOID, AI(a.Owner, a.AreaID))
end end
