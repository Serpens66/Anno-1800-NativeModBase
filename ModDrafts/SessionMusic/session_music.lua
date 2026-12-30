-- Einmal pro geladenem Spielstand ausfuehren, sobald die Session bereit ist.
local TARGET = 180025  -- Neue Welt (Alte Welt: 180023)
local START  = 200983  -- wwe_mus_dlc_11_mission_music_lp
local STOP   = 200984  -- wwe_mus_dlc_11_mission_music_lp_STOP

Serp_SessionMusic = Serp_SessionMusic or {}
local state = Serp_SessionMusic

local function update(onLoad)
    if onLoad and state.stop then
        game.playSound(state.stop)
        state.stop = nil
    end
    local current = tonumber(session.getSessionGUID())
    if not current or current <= 0 then return end

    if current == TARGET then
        if not state.stop then
            game.playSound(START)
            state.stop = STOP
        end
    elseif state.stop then
        game.playSound(state.stop)
        state.stop = nil
    end
end

-- Fehler im Event abfangen. Keine Notification erzeugen.
state.update = update
local function run(onLoad)
    local ok, err = pcall(state.update, onLoad)
    if not ok then print("Serp_SessionMusic", tostring(err)) end
end

state.callback = state.callback or function() run(false) end

-- Beim Neuladen kann die Lua-Umgebung erhalten bleiben.
local handlers = event.OnSessionEnter
local registered = false
for _, handler in ipairs(handlers) do
    if handler == state.callback then registered = true end
end
if not registered then table.insert(handlers, state.callback) end

-- Beim Laden fehlt eventuell das erste OnSessionEnter.
run(true)
