-- Plays the game: keys for the menus, and the arrow put on a place and then fired.
local heroes, HERO_SIZE = sym("heroes"), 23

function hero_byte(n, o) return peek(heroes + n * HERO_SIZE + o) end
function until_ready()
  -- the start values of the four heroes, and then the clock
  until_true(function() return now() > 7 and hero_byte(0,4) == 8 and hero_byte(1,4) == 7 and hero_byte(2,4) == 6 and hero_byte(3,4) == 4 end, 1700, "party")
  local t = peek(sym("ticks"))
  return until_true(function() return peek(sym("ticks")) ~= t end, 300, "clock")
end
function fire() press("SPACE", 4) end
-- The arrow at a place, as the original counts it, then fire.
function click(x, y)
  poke(sym("pointer_x"), x) poke(sym("pointer_y"), y)
  wait(3)
  press("SPACE", 4)
end
function icon(x, y) click(12 + 8 * x + 4, 2 + 8 * y + 4) end
function on_map(x, y) click(0x24 + 8 * x + 4, 12 + 8 * y + 4) end
-- From the first menu to the dice of a quest.
function to_quest(n)
  wait(30)
  fire() wait(30)               -- play
  fire() wait(40)               -- the wizard: air
  press("x", 4) wait(8) fire()  -- the elf: the next one
  wait(70)
  for _ = 1, n do press("k", 3) wait(5) end
  fire() wait(40)               -- the quest
end
