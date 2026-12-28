#!/usr/bin/env python3
"""The first start, with no original on the card: the program downloads it through the emulated WiFi module.

It needs the network, and runs at real speed. usage: download.py [debug|release]
"""
import os
import sys
import next as on_next

with open(os.path.join(on_next.HERE, 'play.lua')) as f:
    lua = f.read() + '''
start(function()
  wait(20 * 50) snap("a") log("at 20 s: pc %04X", pc())
  local ok = until_true(function() return now() > 7 and hero_byte(0,4) == 8 and hero_byte(1,4) == 7 and hero_byte(2,4) == 6 end, 150 * 50, "party")
  wait(60) snap("b") wait(2)
  log("%s after %.1f s", ok and "the game started" or "NO START", now())
end)
'''
print('\n'.join(on_next.run('download', 190, lua, build=sys.argv[1] if len(sys.argv) > 1 else 'release', original=False, fast=False, limit=420,
                            more=['-rs232_esp', 'esp8266_at,bios=at11'])))
