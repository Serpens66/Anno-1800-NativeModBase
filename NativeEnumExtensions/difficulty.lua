-- Run once per Lua state before subscribing. Re-running the file is harmless.
if g_NeeDifficulty then return g_NeeDifficulty end

-- Direct WORD selections only. Use exact dataset spelling.
local stock = {
    ConstructionCostRefund = 0,
    DistributionWorkforce = 1,
    Fertility = 2,
    HostileTakeover = 3,
    InactiveCosts = 4,
    Incidents = 5,
    LossCondition = 6,
    OptionalQuestFrequency = 7,
    OptionalQuestRewards = 8,
    OptionalQuestTimeout = 9,
    RawMaterial = 11,
    RelocateBuildings = 12,
    RevealedMap = 13,
    Revenue = 14,
    StartCredits = 15,
    StartSession = 16,
    StartSessionIslandDifficulty = 17,
    StartSessionIslandSize = 18,
    StartShips = 19,
    StartWithKontor = 20,
    TraderRefillRate = 21,
    VictoryConditionMonuments = 22,
    VictoryConditionInvestors = 23,
    VictoryConditionPopulation = 24,
    VictoryConditionWealth = 25,
    VictoryConditionIncome = 26,
    VictoryConditionAllOrOne = 27,
    VictoryConditionDiplomacy = 28,
    MapType = 29,
    Influence = 31,
    SkyscraperMaintentance = 32,
}

-- The provider returns a confirmed generation and start flag,
-- plus the active zero-based selection if a category ordinal was supplied.
local function makeApi(read, category, onError)
    local api, listeners, busy = {}, {}, false
    local ordinals = {}
    for name, ordinal in pairs(category) do
        if type(name) == "string" and math.type(ordinal) == "integer"
            and ordinal >= 0 and ordinal < 33 then
            ordinals[name] = ordinal
        end
    end
    for n = 1, 66 do ordinals["Mod" .. n] = 32 + n end
    local function snapshot(ordinal)
        local ok, generation, flag, choice
        if ordinal == nil then
            ok, generation, flag = pcall(read)
        else
            ok, generation, flag, choice = pcall(read, ordinal)
        end
        if not ok or math.type(generation) ~= "integer" or generation < 1
            or math.type(flag) ~= "integer" or (flag ~= 0 and flag ~= 1) then
            return nil, "no confirmed game"
        end
        if ordinal ~= nil and (math.type(choice) ~= "integer" or choice < 0
            or (ordinal >= 33 and choice > 32767)) then
            return nil, "selection unavailable"
        end
        return generation, flag == 1, choice
    end

    function api.get(name)
        local ordinal = type(name) == "string" and ordinals[name]
        if math.type(ordinal) ~= "integer" or ordinal < 0 then return nil, "unknown category" end
        local generation, fresh, choice = snapshot(ordinal)
        if not generation then return nil, fresh end
        return choice, generation
    end

    function api.current()
        local generation, fresh = snapshot()
        if not generation then return nil, fresh end
        return {
            Generation = generation,
            NewGame = fresh,
            get = function(name)
                local value, id = api.get(name)
                if value == nil then return nil, id end
                if id ~= generation then return nil, "game changed" end
                return value
            end
        }
    end

    -- Late subscriptions also receive the current game on the next poll.
    function api.onGameLoaded(callback)
        assert(type(callback) == "function", "callback required")
        local entry = { callback = callback, delivered = 0 }
        listeners[#listeners + 1] = entry
        return function() entry.callback = nil end
    end

    function api.poll()
        if busy or #listeners == 0 then return end
        busy = true
        -- Avoid creating an event table and closure on every idle tick.
        local generation = snapshot()
        if generation then
            for i = 1, #listeners do
                local entry = listeners[i]
                if entry.callback and generation > entry.delivered then
                    -- A previous callback may have started another load.
                    local current = api.current()
                    if not current or current.Generation ~= generation then break end
                    entry.delivered = generation
                    -- A yielding listener must never suspend the shared dispatcher.
                    -- Schedule lengthy work separately with system.start.
                    local task = coroutine.create(entry.callback)
                    local ok, why = coroutine.resume(task, current)
                    if not ok then
                        pcall(onError, why)
                    elseif coroutine.status(task) ~= "dead" then
                        pcall(onError, "onGameLoaded listener must not yield")
                    end
                end
            end
        end
        for i = #listeners, 1, -1 do
            if not listeners[i].callback then table.remove(listeners, i) end
        end
        busy = false
    end
    return api
end

-- Use the two default EXE-relative Lua paths.
-- The loader function must still prove activation before reading the stack.
local function start(pkg, runtime, events, make, category, onError)
    if type(pkg) ~= "table" or type(pkg.loadlib) ~= "function" then
        return nil, "no Lua library loader"
    end
    local function base(path, suffix)
        if type(path) ~= "string" then return end
        local first = path:match("^([^;]+)")
        if not first or first:sub(-#suffix) ~= suffix then return end
        local dir = first:sub(1, -#suffix - 1)
        if not dir:match("^%a:\\") or not dir:lower():match("\\bin\\win64$") or
            dir:find("[/%?%*%z]") or dir:find(":", 3, true) or dir:find("\\.\\", 1, true) or
            dir:find("\\..\\", 1, true) then return end
        return dir
    end
    local dir = base(pkg.cpath, "\\?.dll")
    if not dir or dir ~= base(pkg.path, "\\lua\\?.lua") then
        return nil, "unexpected game paths"
    end
    local ok, read = pcall(pkg.loadlib, dir .. "\\NativeModBase\\modules\\NativeEnumExtensions.dll",
        "NeeDifficultyV1")
    if not ok or type(read) ~= "function" then return nil, "provider unavailable" end
    local api = make(read, category, onError)
    if not runtime or not runtime.start or not events or not events.OnSessionEnter then
        return nil, "no event delivery"
    end
    local revision = 0
    local function restart()
        revision = revision + 1
        local mine = revision
        runtime.start(function()
            while mine == revision do
                local success, why = pcall(api.poll)
                if not success then pcall(onError, why) end
                coroutine.yield()
            end
        end, "Serp_EnumDifficulty_NoStopGameLeft_" .. mine)
    end
    restart()
    table.insert(events.OnSessionEnter, restart)
    return api
end

local function report(message)
    if type(print) == "function" then print("NativeEnumExtensions difficulty: " .. tostring(message)) end
end
local api, why = start(package, system, event, makeApi, stock, report)
if not api then report(why) return nil, why end
g_NeeDifficulty = api
return api
