#!/usr/bin/env python3
"""Nothing of the original is in the NEX or in a file that git would take.

It looks for every run of 16 bytes of the original's pictures, texts, quests and sound,
and for its texts as words. usage: leaks.py [NEX]
"""
import json
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'map'))
import original as o  # noqa: E402

RUN = 16
with open(os.path.join(ROOT, 'tools', 'map', 'map.json')) as f:
    items = json.load(f)
runs, words = {}, set()
for i in items:
    if i['kind'] in ('variables',) or i['id'].endswith('spare') or 'filler' in i['id']:
        continue
    d = o.at(i['mem'], int(i['address'], 16), i['length'])
    for a in range(len(d) - RUN + 1):
        r = d[a:a + RUN]
        # a run with few values is in many files
        if len(set(r)) > 5:
            runs.setdefault(r, i['id'])
    for w in re.findall(rb'[A-Z_\'=]{12,}', d):
        if w.count(b'_') > 1 and len(set(w)) > 6:
            words.add(w)
names = [sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, 'build', 'release', 'HeroQuestReturnOfTheWitchLord.nex')]
r = subprocess.run(['git', '-C', ROOT, 'ls-files', '-co', '--exclude-standard'], capture_output=True, text=True, check=True)
names += [os.path.join(ROOT, n) for n in r.stdout.splitlines() if os.path.isfile(os.path.join(ROOT, n))]
bad = 0
for n in names:
    with open(n, 'rb') as f:
        d = f.read()
    found = {runs[d[a:a + RUN]] for a in range(len(d) - RUN + 1) if d[a:a + RUN] in runs}
    found |= {w.decode() for w in words if w in d}
    if found:
        bad += 1
        print('%s has bytes of: %s' % (os.path.relpath(n, ROOT), ', '.join(sorted(found)[:6])))
print('%d files, %d runs and %d texts looked for: %s' % (len(names), len(runs), len(words), 'FOUND in %d' % bad if bad else 'nothing of the original'))
sys.exit(bad > 0)
