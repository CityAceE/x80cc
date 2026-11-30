#!/usr/bin/env python3
"""pack_levels.py -- levels.txt packed for x80cc's machines: x80/levels.inc.

    python examples/sokoban/x80/pack_levels.py

The levels are 16 K of text, which with the program does not fit the smaller machines' memory. The
comments ("; Level N") are left out -- the parser skips them anyway -- and every other character is a
code of a few bits, the commonest the shortest (x80-port.c, next_char):

    #  00      space  01      newline 100     $  101
    .  110     *  11100       @  11101        +  1111

about 2.2 bits a character: some 4 K. Run again when levels.txt changes.
"""
import os

HERE = os.path.dirname(os.path.abspath(__file__))
CODE = {'#': '00', ' ': '01', '\n': '100', '$': '101', '.': '110', '*': '11100', '@': '11101', '+': '1111'}

text = open(os.path.join(HERE, '..', 'levels.txt'), encoding='ascii').read().replace('\r', '')
lines = [l for l in text.split('\n') if not l.startswith(';')]
body = '\n'.join(lines)
if not body.endswith('\n'):
    body += '\n'
bits = ''.join(CODE[c] for c in body)
bits += '0' * (-len(bits) % 8)
data = [int(bits[i:i + 8], 2) for i in range(0, len(bits), 8)]

out = ['/* levels.inc -- levels.txt packed by pack_levels.py: do not edit. */',
       'enum { LEVELS_CHARS = %d };' % len(body),
       'static const unsigned char levels_bits[%d] = {' % len(data)]
for i in range(0, len(data), 16):
    out.append('    ' + ', '.join('0x%02X' % b for b in data[i:i + 16]) + ',')
out.append('};')
open(os.path.join(HERE, 'levels.inc'), 'w', encoding='ascii', newline='\n').write('\n'.join(out) + '\n')
print('%d characters in %d bytes' % (len(body), len(data)))
