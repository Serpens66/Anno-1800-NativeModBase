-- Fields and what they belong to, production buildings and their output
local n, bad = 0, 0
for _, o in ipairs(T.list) do if o.GUID == FIELD then
    local s, p = TP.parent(o.OID) T.parents = T.parents or {}
    if s ~= 1 or p == 0 or (T.parents[o.OID] and T.parents[o.OID] ~= p) then bad = bad + 1 LOG("field", o.OID, s, p, T.parents[o.OID]) else n = n + 1 T.parents[o.OID] = p end
end end
LOG("fields with a farm", n, "wrong", bad)
for _, g in ipairs{ 1010265, 1010266, 1010267, 100451, 1010294 } do for _, o in ipairs(X.objects.list{ SessionGUID = "all", AreaID = T.area, GUID = g } or {}) do
    local function v(e) local ok, r = pcall(X.text.value, X.text.object(o.OID):gsub("^%[", "") .. " " .. e) return ok and r or "?" end
    LOG(g, o.OID, "owner", o.Owner, "productivity", v("Factory Productivity"), "modules", v("ModuleOwner BuiltModuleCount"))
end end
