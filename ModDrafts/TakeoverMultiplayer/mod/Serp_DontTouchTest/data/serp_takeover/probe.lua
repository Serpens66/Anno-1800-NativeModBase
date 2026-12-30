-- Local test, started by a trigger. Runs every script named in cmd.txt and writes result.txt.
if PROBE_RUNNING then return end   -- one trigger starts it early, another one after loading
PROBE_RUNNING = true
local dir = os.getenv("USERPROFILE") .. "\\Documents\\Anno 1800\\mods\\Serp_DontTouchTest\\"
local function show(v, d)
    if type(v) ~= "table" or getmetatable(v) then return tostring(v) end
    if (d or 0) > 3 then return "{...}" end
    local t = {}
    for k, x in pairs(v) do t[#t + 1] = tostring(k) .. "=" .. show(x, (d or 0) + 1) end
    return "{" .. table.concat(t, ", ") .. "}"
end
function LOG(...)
    local t = table.pack(...)
    for i = 1, t.n do t[i] = show(t[i]) end
    local f = io.open(dir .. "result.txt", "a")
    if f then f:write(os.date("%H:%M:%S "), table.concat(t, "\t"), "\n") f:close() end
end
local function run(path)
    local f = io.open(path, "rb")
    if not f then return nil, "missing" end
    local s = f:read("a")
    f:close()
    local chunk, why = load(s, "@" .. path:match("[^\\]+$"))
    if not chunk then return nil, why end
    return pcall(chunk)
end
LOG("BEGIN", _VERSION)
g_LuaExt_Serp_Dir = dir .. "bin\\"
LOG("load", run(dir .. "serp_luaext.lua"))
if g_LuaExt_Serp then g_LuaExt_Serp.on_error = function(...) LOG("on_error", ...) end LOG("available", g_LuaExt_Serp.available()) end
TP = {}
for _, n in ipairs{ "ai", "guid", "known", "report", "owner", "takeover", "parent", "ruin" } do
    local f, why = package.loadlib(dir .. "bin\\takeover_probe.dll", "tp_" .. n)
    TP[n] = f
    if not f then LOG("NO DLL", n, why) end
end
LOG("lib", run(dir .. "lib.lua"))
system.start(function()
    local last, tick = "", 0
    while true do
        tick = tick + 1
        if tick % 5 == 0 then
            local f = io.open(dir .. "cmd.txt", "rb")
            local name = f and f:read("a") or ""
            if f then f:close() end
            if name ~= "" and name ~= last then   -- cmd.txt names the script, so none runs twice
                last = name
                LOG(">> " .. name, "tick " .. tick)
                LOG("<< " .. name, run(dir .. name))
            end
        end
        coroutine.yield()
    end
end, "Serp_DontTouch_NoStopGameLeft")
