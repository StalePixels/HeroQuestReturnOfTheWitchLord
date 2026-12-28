-- Helpers for the tests on the Next. MAME runs the script again after each reset of
-- the machine, so only the first run goes on.
if RUNNING then return end
RUNNING = true

local machine = manager.machine
local cpu = machine.devices[":maincpu"]
local space = cpu.spaces["program"]
local rows = {
  [0] = {"CAPS", "z", "x", "c", "v"}, {"a", "s", "d", "f", "g"},
  {"q", "w", "e", "r", "t"}, {"1", "2", "3", "4", "5"},
  {"0", "9", "8", "7", "6"}, {"p", "o", "i", "u", "y"},
  {"ENTER", "l", "k", "j", "h"}, {"SPACE", "SYM", "m", "n", "b"},
}
local matrix = {}
for line = 0, 7 do
  for bit, name in ipairs(rows[line]) do
    for _, field in pairs(machine.ioport.ports[":LINE" .. line].fields) do
      if field.mask == 1 << (bit - 1) then matrix[name] = field end
    end
  end
end

function log(...) print("LOG " .. string.format(...)) end
function now() return machine.time:as_double() end
function key(name, down) matrix[name]:set_value(down and 1 or 0) end
function peek(a) return space:read_u8(a) end
function poke(a, v) space:write_u8(a, v) end
function peekw(a) return space:read_u16(a) end
function sym(name) return assert(SYM[name], "no symbol " .. name) end
function pc() return cpu.state["PC"].value end

local shares = machine.memory.shares
local ram = emu.item(machine.devices[":ram"].items["0/m_pointer"])
-- The byte at an offset in an 8K page of RAM, whatever is mapped.
function page(p, offset)
  if p == 10 or p == 11 then return shares[":bram_bank5"]:read_u8((p - 10) * 0x2000 + offset) end
  if p == 14 then return shares[":bram_bank7"]:read_u8(offset) end
  return ram:read(0x40000 + p * 0x2000 + offset)
end
function snap(name)
  machine.screens[":screen"]:snapshot(name .. ".png")
end
function save(name, bytes)
  local f = io.open(OUT .. name, "wb")
  f:write(bytes)
  f:close()
end
function pages_save(name, first, count, length)
  local t = {}
  for i = 0, (length or count * 0x2000) - 1 do t[#t + 1] = string.char(page(first + (i >> 13), i & 0x1FFF)) end
  save(name, table.concat(t))
end

-- A test is a function that runs beside the machine. wait(n) lets n frames go by.
local test
function wait(n) for _ = 1, n or 1 do coroutine.yield() end end
function press(name, n) key(name, true) wait(n or 4) key(name, false) wait(4) end
function start(f)
  test = coroutine.create(f)
  FRAME_SUB = emu.add_machine_frame_notifier(function()
    if test then
      local ok, why = coroutine.resume(test)
      if not ok then log("ERROR %s", why) end
      if not ok or coroutine.status(test) == "dead" then test = nil machine:exit() end
    end
  end)
end
-- The program has passed its start-up: it is in main memory and the disk is checked.
function until_true(f, frames, what)
  for _ = 1, frames do if f() then return true end wait() end
  log("ERROR no %s after %d frames, pc %04X", what, frames, pc())
end
