#!/usr/bin/env python3
"""From the title to the end of a quest and back to the title.

usage: whole.py exit|won [debug|release]
exit: all heroes walk to the stairs of the first quest that has them. won: the witch lord dies.
"""
import os
import sys
import next as on_next

what = sys.argv[1]
with open(os.path.join(on_next.HERE, 'play.lua')) as f:
    lua = f.read() + '''
local WON = %s
local MON = sym("monsters")
local function stairs()
  for i = 27, 493 do if peek(sym("things") + i) == 0x38 then return i end end
end
start(function()
  until_ready() wait(40)
  to_quest(WON and 9 or 1) fire() wait(60)
  if WON then
    fire() wait(40)
    local b
    for i = 0, 31 do if peek(MON + i*8 + 7) == 14 then b = i end end
    local x, y = peek(MON + b*8 + 1), peek(MON + b*8 + 2)
    log("the witch lord is monster %%d at %%d,%%d", b, x, y)
    for _, d in ipairs({{0,-1},{1,0},{0,1},{-1,0}}) do
      local at = (y + d[2])*26 + x + d[1]
      if peek(sym("things") + at) == 0 and (peek(sym("rooms") + at) & 63) == (peek(sym("rooms") + y*26 + x) & 63) then
        poke(heroes + 1, x + d[1]) poke(heroes + 2, y + d[2]) break
      end
    end
    poke(heroes + 11, 16) poke(heroes + 16, 16) poke(heroes + 19, 30)   -- the spirit blade in use
    icon(20, 21) wait(50) snap("w1-lord") wait(2)
    for try = 1, 6 do
      poke(sym("done"), 0)
      icon(30, 18) wait(50) on_map(x, y) wait(330)
      log("blow: skulls %%d shields %%d won %%d", peek(sym("skulls")), peek(sym("shields")), peek(sym("won")))
      if peek(sym("won")) == 1 then break end
    end
  end
  -- everybody leaves: beside the stairs, then one step
  local s = stairs()
  if WON then
    -- the quest ends when nobody is left in it
    for h = 1, 3 do poke(heroes + h*HERO_SIZE, 0) end
  end
  for h = 0, 3 do
    if not WON then
      fire() wait(30)
      log("hero %%d leaves, moves %%d", peek(sym("hero")), peek(sym("moves")))
      poke(sym("things") + s - 1, 0) poke(sym("edges") + s, 0)
      poke(heroes + h*HERO_SIZE + 1, (s - 1) %% 26) poke(heroes + h*HERO_SIZE + 2, s // 26) poke(sym("moves"), 5)
      icon(20, 21) wait(40)
      icon(24, 21) wait(50) if h == 0 then snap("x1-out") wait(2) end wait(320)
      log("gone %%02X alive %%02X", peek(sym("gone")), peek(sym("alive") + h))
    end
  end
  if WON then
    poke(sym("gone"), 15) icon(10, 21) wait(60)
    snap("w2-epilogue") wait(2) fire() wait(60) snap("w3-epilogue") wait(2) fire() wait(60)
  end
  wait(40) snap("z-title") wait(2)
  log("at the end: gone %%02X won %%d pc %%04X t %%.1f", peek(sym("gone")), peek(sym("won")), pc(), now())
end)
''' % ('true' if what == 'won' else 'false')
print('\n'.join(on_next.run('whole-' + what, 100, lua, build=sys.argv[2] if len(sys.argv) > 2 else 'release')))
