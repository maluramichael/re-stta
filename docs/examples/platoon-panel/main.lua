-- Platoon panel (docs/modding.md, "Menus and campaign"): a panel with a picture, a button and a tooltip on platoon
-- setup, with the 3D model of the selected soldier, and a small one in the mission HUD. One script, two machines:
-- the menu one sends on_menu_tick, the mission one on_tick.

-- A picture of the game. A mod can ship its own as <mod folder>/textures/name.ppm and name it "textures/name.ppm".
local PICTURE = "interface/textures/bugpic1.ppm"

local show_model = true

engine.register_handler("on_menu_tick", function(screen)
    if screen ~= "platoon" then
        return
    end
    local x, y = 250, 8
    ui.panel(x, y, 130, 250)
    ui.image(x + 8, y + 8, 48, 48, PICTURE)
    ui.tooltip(x + 8, y + 8, 48, 48, "Known enemy")

    local slot = campaign.selected()
    if not slot then
        return
    end
    ui.text(x + 8, y + 62, campaign.soldier(slot, "name"))
    ui.text(x + 8, y + 76, "Kills: " .. campaign.soldier(slot, "kills"))
    if ui.button("model", x + 8, y + 94, 114, 18, show_model and "Hide soldier" or "Show soldier") then
        show_model = not show_model
    end
    if show_model then
        ui.preview(x + 8, y + 116, 114, 126, slot)
    end
end)

local show_count = true

engine.register_handler("on_tick", function()
    local s = ui.scale()
    local x, y = math.floor(8 * s), math.floor(ui.height() / 2)
    ui.panel(x, y, 120, 62)
    ui.image(x + 4, y + 4, 24, 24, PICTURE)
    ui.tooltip(x + 4, y + 4, 24, 24, "Bugs still alive on this map")
    if ui.button("count", x + 4, y + 40, 112, 18, show_count and "Hide count" or "Show count") then
        show_count = not show_count
    end
    if not show_count then
        return
    end
    local bugs = 0
    for i = 1, unit.count() do
        local id = unit.id(i)
        if unit.kind(id) == "bug" and unit.alive(id) then
            bugs = bugs + 1
        end
    end
    ui.text(x + 34, y + 10, "Bugs: " .. bugs)
end)
