"""The original's memory, with the place in the disk image of every byte.

The disk has seven files. FILES says at which address the game has each one, and
in which 16K bank of the 128K machine. `mem(name)` gives the bytes of a file and
`pieces(name, address, length)` gives where they are in the disk image.
"""
import os

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
DISK = os.path.join(ROOT, 'original', 'Hero Quest - Return Of The Witchlord.dsk')

# name: first address, bank of the 128K machine (None: main memory)
FILES = {
    'newone': ('NEWONE  BIN', 0x4000, None),
    'game': ('GAME    BIN', 0x6400, None),
    'lev1': ('LEV1    BIN', 0xD000, 1),
    'lev8': ('LEV8    BIN', 0xC000, 3),
    'music': ('MUSIC   BIN', 0xC000, 4),
    'shop': ('SHOP    BIN', 0xC000, 6),
    'pics': ('PICS    BIN', 0xC000, 7),
}
_cache = {}


def disk():
    if 'disk' not in _cache:
        with open(DISK, 'rb') as f:
            _cache['disk'] = f.read()
    return _cache['disk']


def sectors():
    """(track, sector id) -> (offset, size) in the disk image."""
    if 'sectors' not in _cache:
        d, out, at = disk(), {}, 256
        for track in range(d[48] * d[49]):
            size = d[52 + track] * 256
            if not size:
                continue
            data = at + 256
            for k in range(d[at + 21]):
                info = d[at + 24 + 8 * k:at + 32 + 8 * k]
                n = info[6] | info[7] << 8
                out[track, info[2]] = (data, n)
                data += n
            at += size
        _cache['sectors'] = out
    return _cache['sectors']


def _load(name):
    """The bytes of a file after its +3DOS header, and the offset of each in the disk image."""
    if name in _cache:
        return _cache[name]
    d, sec = disk(), sectors()

    def block(b):       # 1K blocks of two sectors, from track 1 on
        out = []
        for n in (2 * b, 2 * b + 1):
            at, size = sec[1 + n // 9, 1 + n % 9]
            out += range(at, at + size)
        return out
    where, extents = [], []
    for b in (0, 1):
        dir_ = block(b)
        for i in range(0, len(dir_), 32):
            e = [d[x] for x in dir_[i:i + 32]]
            if e[0] == 0 and bytes(c & 127 for c in e[1:12]).decode() == FILES[name][0]:
                extents.append((e[12], [x for x in e[16:] if x]))
    for _, blocks in sorted(extents):
        for b in blocks:
            where += block(b)
    head = bytes(d[x] for x in where[:128])
    assert head[:8] == b'PLUS3DOS', name
    n = head[16] | head[17] << 8
    where = where[128:128 + n]
    _cache[name] = (bytes(d[x] for x in where), where)
    return _cache[name]


def mem(name):
    return _load(name)[0]


def first(name):
    return FILES[name][1]


def at(name, address, length):
    data, o = mem(name), address - first(name)
    assert 0 <= o and o + length <= len(data), (name, hex(address), length)
    return data[o:o + length]


def word(name, address):
    b = at(name, address, 2)
    return b[0] | b[1] << 8


def pieces(name, address, length):
    """[(offset, length)] in the disk image."""
    o, out = address - first(name), []
    for x in _load(name)[1][o:o + length]:
        if out and sum(out[-1]) == x:
            out[-1] = (out[-1][0], out[-1][1] + 1)
        else:
            out.append((x, 1))
    return out
