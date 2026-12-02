# Almazy

"Almazy" ("Diamonds") is a game in the spirit of Boulder Dash (1984), written
in C for the 8080 machines of x80cc. A 40x22 field (or 32x22) of 8x8 cells,
six caves: boulders and diamonds fall and roll, fireflies and butterflies
follow the walls and explode, the amoeba grows, the magic wall turns boulders
into diamonds. Sound, a title tune, a status line and a demo in which the
program plays itself.

Everything is C except `beeper.asm` and `beeper_lviv.asm`: four loops whose
length in cycles is their whole point. The Russian README of the original
archive is `README.ru.txt`.

## Machines

| Machine | Image | Loading |
|---|---|---|
| Specialist (mono, 5, 8 or 16 colours of the MX2) | `almazy_specialist.rks` | run from 0000h |
| Vector-06C | `almazy_vector.rom` | |
| PK-01 Lviv | `almazy_lviv.lvt` | `BLOAD"ALMAZY",R` |
| ZX Spectrum 48 and 128, Pentagon | `almazy_zx.tap`, `almazy_zx128.tap` | `LOAD ""` |
| PK8000 (Vesta, Hobby, Sura) | `almazy_pk8000.cas` | `BLOAD"ALMAZY",R` |
| PK8020 Korvet | `almazy_korvet.kdi` | boot disk |
| Ocean-240 | `almazy_okean.com` | a CP/M program |
| MSX, MSX2 | `almazy_msx.rom` | a cartridge (x80cc 0.11.0+) |
| Sega Master System | `almazy_sms.sms` | a cartridge (x80cc 0.11.0+) |
| Radio-86RK, Mikrosha, Krista | `almazy_rk86.rkr`, `almazy_mikrosha.rkm`, `almazy_krista.rkm` | monitor `I`, then `G` |
| Apogey BK-01C | `almazy_apogey.rka` | monitor `I`, then `G` |
| Partner-01.01 with the MCPG module | `almazy_partner.rkp` | `I`, then `G100` |
| CP/M with a VT100 terminal of 64x24 or more | `almazy_cpm.com` | |

The Emu80 emulator loads and runs all the images by itself (the Korvet from
drive A after a reset).

## Build

You need x80cc 0.11.0 or newer and sjasmplus 1.24.0 or newer (in `bin` beside
`x80cc`). With `x80cc.exe` on the PATH:

```
build.bat
```

otherwise name it first: `set X80CC=C:\x80cc\bin\x80cc.exe`. The images go to
`out\`. One machine with one command, for example:

```
x80cc --target=zx -O2 -fexec-charset=UTF-8 -o almazy.tap main.c game.c caves.c tiles.c bot.c frames.c
```

The Specialist, Vector and Lviv take their own files instead of `frames.c` -
see `build.bat`. `-fexec-charset=UTF-8` is always needed: the game's strings
are UTF-8, and the game itself turns them into each machine's font
(`tiles.c`).

## Keys

- Arrows walk; Space with an arrow takes the next cell or pushes a boulder
  without moving.
- Esc gives up (the cave starts again, a life is lost): AR2 on the Vector,
  STR on the Lviv, BREAK (CAPS SHIFT + Space) on the ZX, PRF on the Korvet,
  AR2 on the RK, Apogey and Partner, ESC or Q on the Ocean, Q in CP/M (on the
  title Q returns to CP/M).
- On the title, digits 1-6 choose the cave, Enter or Space starts. Left alone,
  the title turns into the demo; any key stops it.

On the ZX you can also walk with Q, A, O, P; in CP/M and on the Ocean with
A, D, W, S. On the Master System the D-pad walks, button 1 with a direction
takes, button 2 starts, Pause gives up, and on the title left and right choose
the cave.

Collect the diamonds (how many - at the left of the status line) before the
time runs out, and leave through the exit that opens: until then it looks
like the steel wall, and when it opens it flashes for three seconds. The time
left becomes points.

On the Specialist the colour type has to be chosen at the start, because the
program cannot detect it: 1 - mono (any machine), 2 - 5 colours, 3 - 8 colours
(the 8-colour module and the MX2 only), 4 - 16 colours in the MX2's own mode.
On the Vector - 8 or 16 colours.

## Files

| File | What |
|---|---|
| `boulder.h` | common: machines, field, keys, time |
| `main.c` | title, status line, the game loop and timing |
| `game.c` | the rules: what happens in the cave in one tick |
| `caves.c` | the caves and building them from their description |
| `tiles.c` | pictures and text for each machine |
| `bot.c` | the demo's player |
| `sound.c` | beeper sound of the Specialist and the Lviv |
| `frames.c` | tempo and sound of the other machines |
| `mx2.c` | clock and sound of the Specialist-MX2 |
| `vector.c` | palette, tempo and sound of the Vector |
| `lviv.c` | the Lviv's palettes |
| `beeper.asm`, `beeper_lviv.asm` | cycle-exact sound and delay loops |
| `tiles_art.inc`, `tiles_ids.h` | pictures made by `art.py` - not to be edited by hand |
| `art.py` | pictures drawn as text; `python art.py` rebuilds the two files above |
| `build.bat` | build for every machine |
