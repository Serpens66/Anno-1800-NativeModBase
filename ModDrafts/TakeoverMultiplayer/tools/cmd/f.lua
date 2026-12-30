for id in pairs(PRE) do for _, o in ipairs(X.objects.list{ SessionGUID = "all", AreaID = id, AllStates = true }) do
    local function v(e) local ok, r = pcall(X.text.value, X.text.object(o.OID):gsub("^%[", "") .. " " .. e) return ok and r or "?" end
    local m = v("ModuleOwner BuiltModuleCount")
    if m ~= "?" and tonumber(m) and tonumber(m) > 0 or o.GUID == 1010265 or o.GUID == 1010267 then LOG(o.GUID, o.OID, "ruin", (select(2, TP.ruin(o.OID, 0))), "productivity", v("Factory Productivity"), "modules", m) LOOK = o.OID end
end end
