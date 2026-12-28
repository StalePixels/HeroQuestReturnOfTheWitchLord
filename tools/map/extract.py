#!/usr/bin/env python3
"""Writes the original's files to build/map/files/, for the disassembler and the tests."""
import os
import original

out = os.path.join(original.ROOT, 'build', 'map', 'files')
os.makedirs(out, exist_ok=True)
for name in original.FILES:
    with open(os.path.join(out, name + '.bin'), 'wb') as f:
        f.write(original.mem(name))
