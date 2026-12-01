# Tetris

A colour Tetris in one C file for every machine x80cc builds for: colour
pieces, the next piece, score, lines and levels. After five seconds on the
title the machine plays by itself, until a key is pressed.

The game is the same everywhere. What differs - the screen, the keys, the
clock, the sound - is in one section per machine in `tetris.c`, each the same
dozen small functions (`plat_*`); x80cc defines `X80_TARGET_<MACHINE>` for the
right section to be chosen.

## Build

```
x80cc --target=specialist -O2 tetris.c    tetris.rks (8-colour module; add
                                          -DTETRIS_SP_5COLOURS for the
                                          magazine's 5-colour Specialist)
x80cc --target=vector -O2 tetris.c        tetris.rom
x80cc --target=lviv -O2 tetris.c          tetris.lvt
x80cc --target=zx -O2 tetris.c            tetris.tap
x80cc --target=rk86 -O2 tetris.c          tetris.rkr; the same for rk86-16k,
                                          mikrosha, krista, apogey, partner
x80cc --target=pk8000 -O2 tetris.c        tetris.cas, BLOAD"TETRIS",R
x80cc --target=korvet -O2 tetris.c        tetris.kdi, a boot disk
x80cc --target=okean -O2 tetris.c         tetris.com for the Ocean-240's CP/M
x80cc --target=cpm -O2 tetris.c           tetris.com for a VT100 terminal
x80cc --target=test -O2 tetris.c          tetris.bin: x80run tetris.bin watches
                                          the machine play
```

The MSX has no `--target` of its own: its section is built for `--target=bin`
and wrapped into a cartridge by the script of the [msx](../msx/) example:

```
x80cc --target=bin --org=0x8000 --stack-top=0xF380 -DTETRIS_MSX -O2 tetris.c
python ../msx/mkrom.py tetris.bin tetris.rom
```

`tetris.rom` runs on the MSX1, MSX2 and later: the screen is SCREEN 2, the
keys come from the BIOS, the sound from the PSG.

## Keys

Left and right move, up rotates, down drops softly, Space drops hard, Enter
starts and pauses.

The same file is in the x80cc release archive, in `examples/tetris/` (the MSX
section from version 0.11.0 on).
