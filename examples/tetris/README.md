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
x80cc --target=msx -O2 tetris.c           tetris.rom, a cartridge for the MSX
x80cc --target=sms -O2 tetris.c           tetris.sms, a cartridge for the
                                          Sega Master System
x80cc --target=cpm -O2 tetris.c           tetris.com for a VT100 terminal
x80cc --target=test -O2 tetris.c          tetris.bin: x80run tetris.bin watches
                                          the machine play
```

The MSX and the Master System builds (x80cc 0.11.0 and later) are cartridges:
the code stays in the cartridge's ROM, the variables go to the machine's RAM.
On the MSX1, MSX2 and later the screen is SCREEN 2, the keys come from the
BIOS, the sound from the PSG. On the Master System the D-pad moves and turns,
button 1 drops, button 2 or Pause pauses.

## Keys

Left and right move, up rotates, down drops softly, Space drops hard, Enter
starts and pauses.

The same file is in the x80cc release archive, in `examples/tetris/` (the MSX
and Master System sections from version 0.11.0 on).
