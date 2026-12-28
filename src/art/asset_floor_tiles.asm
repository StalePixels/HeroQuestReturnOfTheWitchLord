; sp.py asset: data/floor.bin
; symbol: floor_tiles
; Written by sp.py asset add --no-size. Remove it with: sp.py asset remove floor_tiles art
; floor_tiles is the first byte of data/floor.bin. No length is stored after the data.

SECTION BANK_23_L

PUBLIC _floor_tiles

_floor_tiles:
    BINARY "../../data/floor.bin"
