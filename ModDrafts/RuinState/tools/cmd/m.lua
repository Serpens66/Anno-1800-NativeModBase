-- Remember every module and its main building by place (T from p.lua or set by hand)
KEY = function(o) return o.GUID .. "@" .. string.format("%.3f/%.3f", o.x, o.z) end
function LINKS(area, owner)
    local at, links, bare, n = {}, {}, {}, 0
    local list = X.objects.list{ SessionGUID = "all", AreaID = area, Owner = owner, AllStates = true } or {}
    for _, o in ipairs(list) do at[o.OID] = o end
    for _, o in ipairs(list) do
        local s, p = TP.parent(o.OID)
        if s == 1 and at[p] then links[KEY(o)] = KEY(at[p]) n = n + 1 elseif s == 1 and p ~= 0 then bare[o.GUID] = "parent " .. p end
    end
    return links, n, bare, at
end
T.links, T.n, T.bare, T.oids = LINKS(T.area, T.owner)
T.count = 0 for _ in pairs(T.oids) do T.count = T.count + 1 end
local c = {} for k, p in pairs(T.links) do local x = k:match("^%d+") .. " of " .. p c[x] = (c[x] or 0) + 1 end
LOG("modules with main building", T.n, c, T.bare)
