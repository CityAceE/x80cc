#!/usr/bin/env python3
"""build.py -- Sokoban for the machines x80cc builds for.

    python examples/sokoban/x80/build.py [--build build] [--level -O2] [--out DIR] [--target T]...

The game's own files (src/: main.c, game-engine.c, level-parser.c, world.c) as they are, with the
view for x80cc's machines and what stands in for the files (x80/), into <out>/sokoban_T.<ext>
(default <build>/sokoban), for each target given -- every one if none is. Emulators load and run
each image by themselves; the Корвет's .kdi is a boot disk (drive A, then reset), the Океан's .com
CP/M's ("load and run" in Emu80). On `test` x80run plays a solution of the first level and prints
the levels as it goes (x80-view.c).
"""
import argparse
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
GAME = os.path.dirname(HERE)
ROOT = os.path.dirname(os.path.dirname(GAME))
SOURCES = ['src/main.c', 'src/game-engine.c', 'src/level-parser.c', 'src/world.c',
           'x80/x80-view.c', 'x80/x80-port.c']
# Each build: its name, the machine and the image's extension, and what else x80cc is given.
# specialist-5col: the Specialist of the magazine, whose five-colour module and memory switch
# (bit 4 of port C) the eight-colour codes do not suit (x80-view.c, SOKOBAN_SP_5COLOURS).
EXTRA = {'specialist-5col': ('specialist', '.rks', ['-DSOKOBAN_SP_5COLOURS'])}
TARGETS = {'specialist': '.rks', 'vector': '.rom', 'lviv': '.lvt', 'zx': '.tap', 'zx128': '.tap',
           'pk8000': '.cas', 'korvet': '.kdi', 'okean': '.com', 'msx': '.rom', 'sms': '.sms', 'rk86': '.rkr', 'rk86-16k': '.rkr', 'mikrosha': '.rkm',
           'krista': '.rkm', 'apogey': '.rka', 'partner': '.rkp', 'cpm': '.com', 'test': '.bin'}


def tool(path):
    return path + '.exe' if os.path.exists(path + '.exe') else path


ap = argparse.ArgumentParser()
ap.add_argument('--build', default=os.path.join(ROOT, 'build'), help="x80cc's build directory")
ap.add_argument('--level', default='-O2')
ap.add_argument('--out', default=None)
ap.add_argument('--target', action='append', choices=list(TARGETS) + list(EXTRA))
a = ap.parse_args()
out = a.out or os.path.join(a.build, 'sokoban')
os.makedirs(out, exist_ok=True)

status = 0
for name in a.target or list(TARGETS) + list(EXTRA):
    target, ext, defines = EXTRA[name] if name in EXTRA else (name, TARGETS[name], [])
    image = os.path.join(out, 'sokoban_' + name + ext)
    r = subprocess.run([tool(os.path.join(a.build, 'x80cc')), '--target=' + target, a.level, '-w'] + defines +
                       ['-I' + os.path.join(GAME, 'src'), '-I' + HERE, '-o', image] +
                       [os.path.join(GAME, f) for f in SOURCES], capture_output=True, text=True)
    sys.stdout.write(r.stdout + r.stderr)
    status = status or r.returncode
sys.exit(status)
