; sp.py asset: data/wall.bin
; symbol: wall_picture
; Written by sp.py asset add --no-size. Remove it with: sp.py asset remove wall_picture wall
; wall_picture is the first byte of data/wall.bin. No length is stored after the data.

SECTION BANK_45_H

PUBLIC _wall_picture

_wall_picture:
    BINARY "../../data/wall.bin"
