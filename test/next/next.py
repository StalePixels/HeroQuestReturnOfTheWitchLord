#!/usr/bin/env python3
"""Runs the NEX on an emulated Next, from NextZXOS on a copy of an SD card image.

NEXT_HARNESS names the folder of pinesy-harness. NEXT_IMAGES names a folder for the
copies of the card, outside the project. `run(name, seconds, lua)` makes a card with
the NEX and the original, starts the NEX, and gives the lines that the Lua script
printed with `log(...)`.
"""
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
OUT = os.path.join(ROOT, 'build', 'test')
NAME = 'HeroQuestReturnOfTheWitchLord'
DISK = 'Hero Quest - Return Of The Witchlord.dsk'


def need(name):
    if name not in os.environ:
        sys.exit('set ' + name + ': see test/README.md')
    return os.environ[name]


sys.path.insert(0, need('NEXT_HARNESS'))
import mkimage  # noqa: E402
from pinesy_bin import default_mame, mame_command  # noqa: E402


def symbols(build='release'):
    with open(os.path.join(ROOT, 'build', build, 'tmp', NAME + '.map')) as f:
        return dict((a, int(b, 16)) for a, b in re.findall(r'^_(\w+)\s+= \$([0-9A-F]+)', f.read(), re.M))


def run(name, seconds, lua, build='release', original=True, fast=True, limit=110, more=()):
    card = os.path.join(need('NEXT_IMAGES'), name + '.img')
    work = os.path.join(OUT, name)
    os.makedirs(work, exist_ok=True)
    os.makedirs(os.path.dirname(card), exist_ok=True)
    puts = [(os.path.join(ROOT, 'build', build, NAME + '.nex'), '/hq/hq.nex')]
    if original:
        puts.append((os.path.join(ROOT, 'original', DISK), '/hq/' + DISK))
    mkimage.make_image(card, ['CD "/hq"', '.nexload hq.nex'], puts)
    script = os.path.join(work, 'script.lua')
    with open(script, 'w') as f:
        f.write('SYM = {}\n' + ''.join('SYM["%s"] = %d\n' % s for s in symbols(build).items()))
        f.write('OUT = "%s/"\n' % work)
        with open(os.path.join(HERE, 'lib.lua')) as lib:
            f.write(lib.read())
        f.write(lua)
    env = dict(os.environ, SDL_VIDEODRIVER='dummy')
    cmd = ['timeout', '-k', '5', str(limit)] + mame_command(os.environ.get('MAME') or default_mame()) + [
        'tbblue', '-hard1', card, '-video', 'none', '-sound', 'none', '-noplugins', '-seconds_to_run', str(seconds),
        '-rompath', os.path.expanduser('~/.mame/roms'), '-cfg_directory', work + '/cfg', '-nvram_directory', work + '/nvram',
        '-snapshot_directory', work + '/snap', '-autoboot_script', script, '-autoboot_delay', '0'] + list(more) + (['-nothrottle'] if fast else [])
    r = subprocess.run(cmd, env=env, capture_output=True, text=True, cwd=work)
    os.remove(card)
    text = r.stdout + r.stderr
    with open(os.path.join(work, 'log.txt'), 'w') as f:
        f.write(text)
    if r.returncode:
        print('the emulator stopped with', r.returncode, text[-600:])
    return [l[4:] for l in text.splitlines() if l.startswith('LOG ')]
