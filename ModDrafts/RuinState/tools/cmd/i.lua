LOG("sessions", X.objects.sessions())
for _, a in ipairs(X.areas.list() or {}) do if a.Owner then
    local t, n = BYGUID(a.AreaID, a.Owner) LOG("area", a.AreaID, "session", a.SessionGUID, "owner", a.Owner, "objects", n, "kontor", a.KontorOID, t)
end end
