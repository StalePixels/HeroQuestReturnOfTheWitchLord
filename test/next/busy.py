#!/usr/bin/env python3
"""The busiest room of a quest: does a step of a hero still have a new place in every second frame?

usage: busy.py QUEST [debug|release]
"""
import os
import sys
import next as on_next

quest = int(sys.argv[1])
with open(os.path.join(on_next.HERE, 'play.lua')) as f:
    lua = f.read() + '''
local S = sym("scene") - 0xC000
local function x_of(n) local v = page(31, S + n*10 + 1) + page(31, S + n*10 + 2)*256 return v > 32767 and v - 65536 or v end
start(function()
  until_ready() wait(40)
  to_quest(%d) fire() wait(60) fire() wait(40)
  -- the room with the most things, and two free squares in it, one under the other
  local things, rooms, count, place, best, most = sym("things"), sym("rooms"), {}, {}, nil, 0
  for i = 0, 493 do
    local r, t = peek(rooms + i) & 63, peek(things + i)
    if r > 0 and (t > 0 and t <= 32 or t == 0x40 or t >= 0x4B) then count[r] = (count[r] or 0) + 1 end
    if i > 26 and t == 0 and peek(things + i - 26) == 0 and (peek(rooms + i - 26) & 63) == r and peek(sym("edges") + i) & 0xA0 == 0 then place[r] = i end
  end
  for r, n in pairs(count) do if n > most and place[r] then best, most = r, n end end
  -- all four heroes are there
  for h = 0, 3 do poke(heroes + h*HERO_SIZE + 1, place[best] %% 26) poke(heroes + h*HERO_SIZE + 2, place[best] // 26) end
  poke(sym("moves"), 9)
  icon(20, 21) wait(40)
  local sprites = 0
  for n = 0, 17 do if page(31, S + n*10) ~= 0xFF then sprites = sprites + page(31, S + n*10 + 7) * page(31, S + n*10 + 8) end end
  poke(sym("pointer_x"), 12+8*24+4) poke(sym("pointer_y"), 2+8*20+4) key("SPACE", true) wait(3) key("SPACE", false)
  local n, prev, first, stop, gap, worst = 0, x_of(0), nil, nil, 0, 0
  for i = 1, 110 do
    wait(1)
    gap = gap + 1
    if x_of(0) ~= prev then if first then worst = math.max(worst, gap) else first = i end stop = i n = n + 1 prev = x_of(0) gap = 0 end
  end
  log("quest %%d room %%d: %%d things, %%d sprites; a step has %%d places in %%d frames, %%d frames at most between two", peek(sym("quest")), best, most, sprites, n, first and stop - first + 1 or 0, worst)
  snap("busy") wait(2)
end)
''' % quest
print('\n'.join(on_next.run('busy%d' % quest, 60, lua, build=sys.argv[2] if len(sys.argv) > 2 else 'release')))
