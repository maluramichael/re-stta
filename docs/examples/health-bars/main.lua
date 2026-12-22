-- Health bars over the enemies. F6 switches them off and on.
local shown = true

engine.register_handler("on_key", function(name)
  if name == "F6" then shown = not shown end
end)

engine.register_handler("on_tick", function()
  if not shown then return end
  for i = 1, unit.count() do
    local id = unit.id(i)
    if unit.alive(id) and unit.side(id) == "computer" and unit.kind(id) == "bug" then
      local x, y = unit.screen_x(id), unit.screen_y(id)
      if x and y then ui.bar(x - 16, y - 6, 32, 4, unit.health(id) / unit.max_health(id)) end
    end
  end
end)
