-- Leadership (docs/modding.md): the living soldier with the highest rank of the strike team leads. Everyone within
-- RADIUS metres of them shoots better and takes less damage. The bonus is set for one second and renewed while the
-- soldier stays close, so it ends on its own when they walk away or the leader falls.
local RADIUS = 8
local ACCURACY = 1.25
local DAMAGE_TAKEN = 0.8

local function team()
    local out = {}
    for i = 1, unit.count() do
        local id = unit.id(i)
        if unit.strike_team(id) and unit.alive(id) and soldier.rank(id) then
            out[#out + 1] = id
        end
    end
    return out
end

engine.register_handler("on_tick", function(tick)
    if tick % 10 ~= 0 then
        return
    end
    local soldiers = team()
    local leader
    for _, id in ipairs(soldiers) do
        if not leader or soldier.rank(id) > soldier.rank(leader) then
            leader = id
        end
    end
    for _, id in ipairs(soldiers) do
        local dx, dy = unit.x(id) - unit.x(leader), unit.y(id) - unit.y(leader)
        if id ~= leader and dx * dx + dy * dy <= RADIUS * RADIUS then
            unit.modify(id, "accuracy", ACCURACY, 1)
            unit.modify(id, "damage_taken", DAMAGE_TAKEN, 1)
        end
    end
end)
