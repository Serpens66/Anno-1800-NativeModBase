-- Prueft nur das Laden der Test-DLL. Aendert nichts am Spiel.
local dir = SERP_LUABRIDGE_DIR or (os.getenv("USERPROFILE") .. "\\Documents\\Anno 1800\\mods\\Serp_LuaBridgeTest\\")
local dll = dir .. "bin\\luabridge.dll"

local function log(name, ...)
    local t = table.pack(...)
    for i = 1, t.n do t[i] = tostring(t[i]) end
    local f = io.open(dir .. "result.txt", "a")
    if f then f:write(name, "\t", table.concat(t, "\t"), "\n") f:close() end
end

local ok, err = pcall(function()
    log("BEGIN", os.date("%Y-%m-%d %H:%M:%S"), _VERSION)
    -- Fehlerfaelle zuerst: sie muessen nil und einen Grund liefern
    log("missing_dll", package.loadlib(dir .. "bin\\none.dll", "bridge_info"))
    log("missing_function", package.loadlib(dll, "none"))

    local info, why, kind = package.loadlib(dll, "bridge_info")
    log("load_info", type(info), why, kind)
    local add = package.loadlib(dll, "bridge_add")
    log("same_function", info == package.loadlib(dll, "bridge_info"))
    if not info or not add then return end

    local version, thread, count = info()
    log("info", version, thread, count)
    log("add", add(20, 22), add(-5, 3), add(math.maxinteger, 1) == math.mininteger)
    log("add_wrong", select("#", add(1)), select("#", add(1, 2, 3)), select("#", add(1, "2")), select("#", add(1.5, 2)))
    -- Viele Aufrufe decken einen verschobenen Stack auf
    local sum = 0
    for i = 1, 100000 do sum = add(sum, i) end
    log("loop", sum == 5000050000)
    log("coroutine", coroutine.wrap(function() local a = add(1, 2) coroutine.yield() return a end)() == nil)

    local function later()
        if coroutine.isyieldable() then coroutine.yield() coroutine.yield() end
        local v, t, n = info()
        log("later", v, t == thread, t, n)
        log("END")
    end
    if system and system.start then system.start(later, "Serp_LuaBridgeTest") else later() end
end)
if not ok then log("ERROR", err) end
