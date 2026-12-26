-- Lua. Кубик растёт и уменьшается.
size = 1.4
local home

function start()
    home = transform.localScale
end

function update()
    local k = 1 + (size - 1) * (0.5 + 0.5 * math.sin(Time.time * 3))
    transform.localScale = home * k
end

function on_trigger_enter(other)
    if other.tag ~= "Player" then return end
    Events.Emit("привет", "Lua, размер " .. string.format("%.1f", transform.localScale.x))
end
