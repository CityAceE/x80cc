#!/usr/bin/env python3
"""art.py -- the game's pictures, drawn as text, into tiles_art.inc and tiles_ids.h.

    python examples/boulder/art.py

Each tile is eight rows of eight pixels ('#' on) and a colour for each row, the way the
Specialist has it: a colour belongs to a byte, eight pixels of one row. Each Cyrillic letter is
five pixels by seven in an eight by eight cell, as lib/bsp/font8x8.c draws its letters, for the
letters whose shapes the Latin ones do not already give (А В Е К М Н О Р С Т Х are drawn with
theirs). The output is included by tiles.c and is checked in, so that building the game needs no
Python; this script is what to change and run again.
"""
import os

HERE = os.path.dirname(os.path.abspath(__file__))

# Colours of the game's palette (boulder.h): the eight of the Specialist's colour module, and on the Vector eight more.
C = {'w': 'COL_WHITE', 'y': 'COL_YELLOW', 'm': 'COL_MAGENTA', 'r': 'COL_RED', 'c': 'COL_CYAN',
     'g': 'COL_GREEN', 'b': 'COL_BLUE', 'k': 'COL_BLACK'}

TILES = []  # (name, rows, colours)


def tile(name, art, colours):
    rows = [r for r in art.strip('\n').split('\n')]
    assert len(rows) == 8 and all(len(r) == 8 for r in rows), name
    assert len(colours) == 8, name
    TILES.append((name, rows, colours))


def shifted(rows, n):
    return rows[n:] + rows[:n]


def mirrored(art):
    return '\n'.join(r[::-1] for r in art.strip('\n').split('\n'))


tile('SPACE', '''
........
........
........
........
........
........
........
........''', 'kkkkkkkk')

tile('DIRT', '''
#.#..#..
....#..#
.#.#..#.
#...#...
..#..#.#
#..#....
.#..#.#.
...#...#''', 'rrryrrry')

tile('BRICK', '''
###.####
###.####
###.####
........
#.####.#
#.####.#
#.####.#
........''', 'wrrkwrrk')

tile('STEEL', '''
########
#......#
#.####.#
#.#..#.#
#.#..#.#
#.####.#
#......#
########''', 'wccccccb')

MAGIC = '''
###.####
###.####
###.####
........
#.####.#
#.####.#
#.####.#
........'''
tile('MAGIC0', MAGIC, 'wcckwcck')
tile('MAGIC1', MAGIC, 'cwwkcwwk')
tile('MAGIC2', MAGIC, 'mcckmcck')
tile('MAGIC3', MAGIC, 'cmmkcmmk')

tile('BOULDER', '''
..####..
.##.###.
##.#####
########
########
########
.######.
..####..''', 'wwyyyrrr')

DIAMOND = '''
...##...
..####..
.##..##.
##.##.##
.##..##.
..####..
...##...
........'''
tile('DIAMOND0', DIAMOND, 'wccbmbck')
tile('DIAMOND1', DIAMOND, 'cwccbmbk')
tile('DIAMOND2', DIAMOND, 'bcwccbmk')
tile('DIAMOND3', DIAMOND, 'mbcwccbk')

STAND = '''
...##...
...##...
.######.
...##...
...##...
..#..#..
..#..#..
.##..##.'''
tile('STAND', STAND, 'yywwwccr')
tile('IDLE', '''
...##...
...##...
..####..
.#.##.#.
...##...
..#..#..
..#..#..
.##..##.''', 'yywwwccr')
RIGHT0 = '''
....##..
....##..
...###..
..#.##.#
....##..
...#..#.
..#....#
.##.....'''
RIGHT1 = '''
....##..
....##..
...###..
...###..
....##..
....##..
....#...
....##..'''
tile('RIGHT0', RIGHT0, 'yywwwccr')
tile('RIGHT1', RIGHT1, 'yywwwccr')
tile('LEFT0', mirrored(RIGHT0), 'yywwwccr')
tile('LEFT1', mirrored(RIGHT1), 'yywwwccr')

# The way in and the way out, open: the frame of the steel with nothing in it. The exit is steel
# until enough diamonds are collected, then flashes this for a while and stays open (tiles.c,
# A_EXIT); the way in flashes it with the steel while the player is being born (A_FLASH).
tile('EXITBOX', '''
########
#......#
#......#
#......#
#......#
#......#
#......#
########''', 'wwwwwwww')

AMOEBA = '''
.##.###.
####.###
##.###.#
.######.
###.####
#.###.##
.####.#.
##.##.##'''
AR = AMOEBA.strip('\n').split('\n')
for k in range(4):
    tile('AMOEBA%d' % k, '\n'.join(shifted(AR, k * 2)), ['gggygggy', 'ggygggyg', 'gyggggyg', 'ygggyggg'][k])

FIREFLY = ['''
########
#......#
#......#
#......#
#......#
#......#
#......#
########''', '''
........
.######.
.#....#.
.#....#.
.#....#.
.#....#.
.######.
........''', '''
........
........
..####..
..#..#..
..#..#..
..####..
........
........''', '''
........
.######.
.#....#.
.#....#.
.#....#.
.#....#.
.######.
........''']
for k, a in enumerate(FIREFLY):
    tile('FIREFLY%d' % k, a, ['yrrrrrry', 'kyrrrryk', 'kkyrrykk', 'kyrrrryk'][k])

BUTTERFLY = ['''
#......#
##....##
###..###
########
########
###..###
##....##
#......#''', '''
........
.#....#.
.##..##.
.######.
.######.
.##..##.
.#....#.
........''', '''
........
........
..#..#..
..####..
..####..
..#..#..
........
........''', '''
........
.#....#.
.##..##.
.######.
.######.
.##..##.
.#....#.
........''']
for k, a in enumerate(BUTTERFLY):
    tile('BUTTERFLY%d' % k, a, ['mcbmmbcm', 'kmcbbcmk', 'kkmccmkk', 'kmcbbcmk'][k])

EXPLODE = ['''
........
........
...##...
..####..
..####..
...##...
........
........''', '''
........
..#..#..
.#.##.#.
..####..
..####..
.#.##.#.
..#..#..
........''', '''
#......#
.#.##.#.
..####..
.######.
.######.
..####..
.#.##.#.
#......#''', '''
#..#...#
.#....#.
..#..#..
#......#
#......#
..#..#..
.#....#.
#...#..#''', '''
#.......
....#...
.#......
......#.
..#.....
.......#
...#....
.....#..''']
for k, a in enumerate(EXPLODE):
    tile('EXPLODE%d' % k, a, ['kkwwwwkk', 'kywwwwyk', 'ryywwyyr', 'rrryyrrr', 'rrrrrrrr'][k])
for k, a in enumerate(EXPLODE):
    tile('EXPLODED%d' % k, a, ['kkwwwwkk', 'kcwwwwck', 'bccwwccb', 'bbbccbbb', 'bbbbbbbb'][k])
for k, a in enumerate(reversed(EXPLODE[:3])):
    tile('BIRTH%d' % k, a, ['yyyyyyyy', 'wyyyyyyw', 'wwwwwwww'][k])

# The Cyrillic letters the Latin ones do not already give, five by seven.
LETTERS = {
    'Б': '#####|#....|#....|####.|#...#|#...#|####.',
    'Г': '#####|#....|#....|#....|#....|#....|#....',
    'Д': '..##.|.#.#.|.#.#.|.#.#.|.#.#.|#####|#...#',
    'Ж': '#.#.#|#.#.#|.###.|..#..|.###.|#.#.#|#.#.#',
    'З': '.###.|#...#|....#|..##.|....#|#...#|.###.',
    'И': '#...#|#...#|#..##|#.#.#|##..#|#...#|#...#',
    'Й': '.#.#.|#...#|#..##|#.#.#|##..#|#...#|#...#',
    'Л': '..###|.#..#|.#..#|.#..#|.#..#|.#..#|#...#',
    'П': '#####|#...#|#...#|#...#|#...#|#...#|#...#',
    'У': '#...#|#...#|#...#|.####|....#|#...#|.###.',
    'Ф': '..#..|.###.|#.#.#|#.#.#|#.#.#|.###.|..#..',
    'Ц': '#..#.|#..#.|#..#.|#..#.|#..#.|#####|....#',
    'Ч': '#...#|#...#|#...#|.####|....#|....#|....#',
    'Ш': '#.#.#|#.#.#|#.#.#|#.#.#|#.#.#|#.#.#|#####',
    'Щ': '#.#.#|#.#.#|#.#.#|#.#.#|#.#.#|#####|....#',
    'Ъ': '##...|.#...|.#...|.###.|.#..#|.#..#|.###.',
    'Ы': '#...#|#...#|#...#|##..#|#.#.#|#.#.#|##..#',
    'Ь': '#....|#....|#....|####.|#...#|#...#|####.',
    'Э': '.###.|#...#|....#|..###|....#|#...#|.###.',
    'Ю': '#..#.|#.#.#|#.#.#|###.#|#.#.#|#.#.#|#..#.',
    'Я': '.####|#...#|#...#|.####|..#.#|.#..#|#...#',
    'Ё': '.#.#.|#####|#....|####.|#....|#....|#####',
}
LATIN = {'А': 'A', 'В': 'B', 'Е': 'E', 'К': 'K', 'М': 'M', 'Н': 'H', 'О': 'O', 'Р': 'P',
         'С': 'C', 'Т': 'T', 'Х': 'X'}


def bits(row):
    v = 0
    for i, ch in enumerate(row):
        if ch == '#':
            v |= 0x80 >> i
    return v


ids = ['/* tiles_ids.h -- generated by art.py: the numbers of the pictures; do not edit. */',
       '#ifndef TILES_IDS_H', '#define TILES_IDS_H', '', 'enum {']
for i, (name, _, _) in enumerate(TILES):
    ids.append('    TL_%s = %d,' % (name, i))
ids.append('    TL_NUM = %d' % len(TILES))
ids.append('};')
ids.append('')
ids.append('#endif')
with open(os.path.join(HERE, 'tiles_ids.h'), 'w', encoding='utf-8', newline='\n') as f:
    f.write('\n'.join(ids) + '\n')


# The same tiles in the sixteen colours of the MX2's own mode (tiles.c, SCHEME_16): a colour for
# each row, as above, and the letters RGBI codes -- bit 3 bright, then red, green and blue.
RGBI = {'k': 0, 'v': 1, 'l': 2, 'a': 4, 'n': 4, 's': 7, 'e': 8, 'b': 9, 'g': 10, 'c': 11,
        'r': 12, 'p': 13, 'm': 13, 'o': 14, 'y': 14, 'w': 15}
COLOURS16 = {
    'SPACE': 'kkkkkkkk', 'DIRT': 'nnnonnno', 'BRICK': 'sanksank', 'STEEL': 'seeeeeev',
    'MAGIC0': 'seekseek', 'MAGIC1': 'esskessk', 'MAGIC2': 'peekpeek', 'MAGIC3': 'eppkeppk',
    'BOULDER': 'ssooonnn',
    'DIAMOND0': 'sccvpvck', 'DIAMOND1': 'esccvpvk', 'DIAMOND2': 'vesccvpk', 'DIAMOND3': 'pvesccvk',
    'STAND': 'oossseen', 'IDLE': 'oossseen', 'RIGHT0': 'oossseen', 'RIGHT1': 'oossseen',
    'LEFT0': 'oossseen', 'LEFT1': 'oossseen', 'EXITBOX': 'wwwwwwww',
    'AMOEBA0': 'lggolggo', 'AMOEBA1': 'lgolggog', 'AMOEBA2': 'golglgog', 'AMOEBA3': 'olggoglg',
    'FIREFLY0': 'onnnnnno', 'FIREFLY1': 'konnnnok', 'FIREFLY2': 'kkonnokk', 'FIREFLY3': 'konnnnok',
    'BUTTERFLY0': 'pevppvep', 'BUTTERFLY1': 'kpevvepk', 'BUTTERFLY2': 'kkpeepkk',
    'BUTTERFLY3': 'kpevvepk',
    'EXPLODE0': 'kksssskk', 'EXPLODE1': 'kossssok', 'EXPLODE2': 'noossoon', 'EXPLODE3': 'annoonna',
    'EXPLODE4': 'anananan',
    'EXPLODED0': 'kksssskk', 'EXPLODED1': 'kessssek', 'EXPLODED2': 'veesseev', 'EXPLODED3': 'vvveevvv',
    'EXPLODED4': 'vvvvvvvv',
    'BIRTH0': 'oooooooo', 'BIRTH1': 'soooooos', 'BIRTH2': 'ssssssss',
}

out = ['/* tiles_art.inc -- generated by art.py from the pictures drawn there; do not edit. */', '']
out.append('/* Each tile a row at a time, the colour and then the pixels: drawing it walks one pointer. */')
out.append('/* Not const on the Specialist: tiles.c rewrites the colours for the scheme chosen. */')
out.append('static TILE_ART_CONST uint8_t tile_art[TL_NUM][16] = {')
for name, rows, colours in TILES:
    out.append('    /* %s */' % name)
    pairs = ['%s, 0x%02X' % (C[c], bits(r)) for r, c in zip(rows, colours)]
    out.append('    {%s,' % ', '.join(pairs[:4]))
    out.append('     %s},' % ', '.join(pairs[4:]))
out.append('};')
out.append('')

assert set(COLOURS16) == {name for name, _, _ in TILES}
out.append('/* The colour of each row in the sixteen-colour mode, RGBI in the high nibble: on the MX2 the')
out.append(' * byte its colour latch takes, black behind the dots in the low nibble; on the Vector the')
out.append(' * number in a palette of the same sixteen. */')
out.append('static const uint8_t tile_col16[TL_NUM][8] = {')
for name, _, _ in TILES:
    out.append('    {%s}, /* %s */' % (', '.join('0x%02X' % (RGBI[c] << 4) for c in COLOURS16[name]), name))
out.append('};')
out.append('')

# Cyrillic: U+0410..U+042F and Ё, each either a Latin character or one of these glyphs.
glyph_names = list(LETTERS)
out.append('/* The Cyrillic capitals from А (U+0410) to Я (U+042F): a Latin character with the same')
out.append(' * shape, or 0x80 + the index of a glyph below. Ё is handled apart. */')
out.append('static const uint8_t cyr_map[32] = {')
cells = []
for code in range(0x410, 0x430):
    ch = chr(code)
    if ch in LATIN:
        cells.append("'%s'" % LATIN[ch])
    else:
        cells.append('0x%02X' % (0x80 + glyph_names.index(ch)))
for i in range(0, 32, 8):
    out.append('    ' + ', '.join(cells[i:i + 8]) + ',')
out.append('};')
out.append('#define CYR_YO (0x80 + %d)' % glyph_names.index('Ё'))
out.append('')
out.append('static const uint8_t cyr_glyphs[%d][8] = {' % len(glyph_names))
for ch in glyph_names:
    rows = LETTERS[ch].split('|')
    assert len(rows) == 7 and all(len(r) == 5 for r in rows), ch
    out.append('    {%s, 0x00}, /* %s */' % (', '.join('0x%02X' % bits(r) for r in rows), ch))
out.append('};')

with open(os.path.join(HERE, 'tiles_art.inc'), 'w', encoding='utf-8', newline='\n') as f:
    f.write('\n'.join(out) + '\n')
print('%d tiles, %d glyphs' % (len(TILES), len(glyph_names)))
