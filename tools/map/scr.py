#!/usr/bin/env python3
"""scr.py OUT.png SCREEN...: Spectrum screens of 6912 bytes on one sheet."""
import sys
from PIL import Image


def image(s):
    im = Image.new('RGB', (256, 192))
    px = im.load()
    for y in range(192):
        for x in range(32):
            b, a = s[(y & 0xC0) << 5 | (y & 7) << 8 | (y & 0x38) << 2 | x], s[6144 + (y >> 3) * 32 + x]
            v = 255 if a & 64 else 205
            for i in range(8):
                c = a & 7 if b >> 7 - i & 1 else a >> 3 & 7
                px[x * 8 + i, y] = (v * (c >> 1 & 1), v * (c >> 2), v * (c & 1))
    return im


if __name__ == '__main__':
    names = sys.argv[2:]
    cols = min(3, len(names))
    sheet = Image.new('RGB', (cols * 262, (len(names) + cols - 1) // cols * 198), (60, 60, 60))
    for i, n in enumerate(names):
        sheet.paste(image(open(n, 'rb').read()), (i % cols * 262 + 3, i // cols * 198 + 3))
    sheet.save(sys.argv[1])
