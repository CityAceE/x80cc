# Sokoban

The game is [bravegnu/sokoban](https://github.com/bravegnu/sokoban): Sokoban
in C for the PC, with an SDL or ncurses display and 100 levels of the "Magic
Pearls" set. These sources were compiled with x80cc for every machine it
supports, in 16x16 pictures in each machine's colours (as characters on the
Radio-86RK family and in CP/M). A level larger than the screen is shown
through a window that follows the worker.

- `src/` - the game's files. `src/view.h`, `src/main.c` and
  `src/level-parser.c` have a few lines under `#ifdef __X80_CPU__` (a macro
  x80cc always defines); the rest is as in the repository.
- `x80/` - everything for x80cc: the display (`x80-view.c`), the levels inside
  the program instead of a file (`x80-port.c`, `levels.inc`, made by
  `pack_levels.py` from `levels.txt`), `build.bat`, and a README in Russian.
- `tiles/`, `configs/`, `Makefile`, `README.asciidoc`, `levels.txt` - as in
  the repository (the PC build with SDL or ncurses).

## Build

You need x80cc 0.11.0 or newer and sjasmplus 1.24.0 or newer (in `bin` beside
`x80cc`).

```
set X80CC=C:\path\to\x80cc\bin\x80cc.exe
x80\build.bat
```

(no `set` needed if x80cc is on the PATH). The images go to `out\`. One
machine by hand, for example the Vector-06C:

```
x80cc --target=vector -O2 -Isrc -Ix80 -o sokoban.rom src\main.c src\game-engine.c src\level-parser.c src\world.c x80\x80-view.c x80\x80-port.c
```

If `levels.txt` changes, run `python x80\pack_levels.py` first.

## What it looks like

| Machine | Display |
|---|---|
| Vector-06C | 16 colours, 16x16 cell |
| Korvet | 8 colours, 32x16 narrow-pixel cell |
| PK8000 | two colours of 16 per 8 pixels of a row |
| MSX | SCREEN 2: two colours of 15 per 8 pixels of a row |
| Sega Master System | 16 colours, a cell is four tiles of the video chip |
| Specialist | a colour per 8 pixels of a row, on black: 8 colours, or 5 with `-DSOKOBAN_SP_5COLOURS` (`sokoban_specialist-5col.rks`, the magazine's 5-colour machine) |
| ZX Spectrum 48/128 | two colours per 8x8 cell |
| PK-01 Lviv, Ocean-240 | 4 colours on the whole screen |
| Radio-86RK, RK 16 KB, Mikrosha, Krista, Apogey, Partner | text: a cell is two characters |
| CP/M | a VT100 terminal, a cell is two characters in colour |

## Keys

Arrows walk (in CP/M also ^E ^X ^S ^D), R restarts the level, S skips it,
Q quits (on the Specialist, to the monitor). On the Master System: the D-pad,
button 1 restarts the level, button 2 skips it, Pause quits. The MSX and Master
System builds need x80cc 0.11.0 or newer.
