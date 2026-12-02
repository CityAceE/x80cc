# Zoo

"Zoo" (ZOO) is a game for the Specialist published in the Soviet magazine
Modelist-Konstruktor, issues 5 and 6 of 1990: program by E. Filippov,
animation by S. Pereverzev, 1988.

Here it is restored by disassembly and translated into C, without a single
assembly insert, and built with x80cc for several Soviet machines and the ZX
Spectrum. The game's logic is the authors': the policemen's decisions, the
pits, the points, the levels. On the Specialist the screens of the C version
match the original at every step of the demo and of real games, at 98-100% of
its speed. The comments in the sources are in Russian; the Russian README of
the original archive is `README.ru.txt`.

For screens 256 pixels wide every maze was redrawn for a 16x12 field, with the
same tricks the authors used; a bot playing by the real game logic recorded a
new demo for them.

## Machines

| Machine | Field | Loading |
|---|---|---|
| ZX Spectrum 48, 128 / Pentagon | 16x12 | `LOAD ""` |
| Specialist | the authors' 24x16, or 16x12 in the middle of the screen | run from 0000h |
| Vector-06C, 512x256 mode | 24x16, the Specialist's screen pixel for pixel | runs from 0100h |
| Vector-06C, 256x256 mode | 16x12 | runs from 0100h |
| PK8020 Korvet | 24x16 (the Specialist's screen pixel for pixel) or 16x12 | boot disk in drive A, then reset |
| PK8000 (Vesta, Hobby) | 16x12 | `BLOAD"ZOO_PK",R` |
| PK-01 Lviv | 16x12 | `BLOAD"ZOO_LV",R` |
| MSX, MSX2 | 16x12 | a cartridge (x80cc 0.11.0+) |
| Sega Master System | 16x12 | a cartridge of 64 KB with RAM, Sega mapper (x80cc 0.11.0+) |

Each machine's speed is tuned to the Specialist from measurements in Emu80:
at the usual level 12 the difference is within 0.1%.

## Build

Common options: `-O2 -fexec-charset=KOI-7` (the texts in the sources are
UTF-8, in the image they are KOI-7).

| Machine | Options and files |
|---|---|
| Specialist 24x16 | `--target=specialist` `zoo.c zoo_data.c plat_spec.c` |
| Specialist 16x12 | `--target=specialist -DZOO_SMALL` `zoo.c zoo_data.c plat_spec.c mazes_256x192.c` |
| Vector 512 | `--target=vector -DZOO_BIG -DZOO_MON_SOFT` `zoo.c zoo_data.c font_koi7.c plat_spec.c mon_soft.c hw512_vector.c` |
| Korvet 24x16 | `--target=korvet -DZOO_BIG -DZOO_MON_SOFT` `zoo.c zoo_data.c font_koi7.c plat_spec.c mon_soft.c hw512_korvet.c` |
| Korvet 16x12 | `--target=korvet -DZOO_SMALL -DZOO_MON_SOFT` `zoo.c zoo_data.c font_koi7.c plat_spec.c mon_soft.c mazes_256x192.c hw512_korvet.c` |
| ZX 48, ZX 128 | `--target=zx`, `--target=zx128` `zoo.c zoo_data.c mazes_256x192.c font_koi7.c plat_gfx256.c hw_zx.c` |
| Vector 256 | `--target=vector` ... `plat_gfx256.c hw_vector.c` |
| PK8000 | `--target=pk8000` ... `plat_gfx256.c hw_pk8000.c` |
| Lviv | `--target=lviv` ... `plat_gfx256.c hw_lviv.c` |
| MSX | `--target=msx` ... `plat_gfx256.c hw_msx.c` |
| Master System | `--target=sms -DZOO_SHADOW_AT=0x8000` ... `plat_gfx256.c hw_sms.c`, then the file filled with FFh up to 64 KB |

(`...` is `zoo.c zoo_data.c mazes_256x192.c font_koi7.c`, as for the ZX.)
For example:

```
x80cc --target=zx -O2 -fexec-charset=KOI-7 -o zoo_zx.tap zoo.c zoo_data.c mazes_256x192.c font_koi7.c plat_gfx256.c hw_zx.c
```

The speed constants (`HW_DELAY_MUL/SUB` in `hw.h`, `HW512_DELAY_MUL/SUB` in
`hw512.h`) were measured in Emu80 with the x80cc of October 2026; a later
compiler makes faster code and may shift them slightly. The MSX's and the
Master System's are estimates: Emu80 does not have these machines.

The Master System has 8 KB of RAM, and the shadow buffer of the screen alone
takes 8 KB: it goes to the cartridge's RAM at 8000h, which the Sega mapper
switches on. Emulators give a cartridge the mapper when its file is larger
than 32 KB, hence the 64 KB; a flash cartridge has it too. Its screen is made
of the video chip's tiles, and there are 448 of them for 768 cells: cells with
the same picture share a tile (`hw_sms.c`).

## Keys

Specialist, Vector, Korvet, PK8000, Lviv - the same on all of them, chosen by
Russian letters, which every one of these machines has in the same JCUKEN
places:

| Key | |
|---|---|
| Space | play (from the demo) |
| Arrows | move |
| Я / Ч | fire left / right |
| Б / Ю | level -1 / +1 (+1 is slower; also - and +) |
| К | end the game |
| П | help (from the demo) |
| В | exit to the system (from the demo) |

ZX Spectrum:

| Key | |
|---|---|
| Enter | play |
| 6 7 8 9 | left, right, down, up (Sinclair; also CAPS+5..8) |
| 0 or Z | fire left |
| Space or X | fire right |
| N / M | level -1 / +1 |
| BREAK (CAPS+Space) | end the game; in the demo - back to BASIC |
| H | help |

MSX: the arrows move, Z and X fire left and right, N and M change the level,
ESC ends the game, H is help, Space plays. Master System: the D-pad moves,
buttons 1 and 2 fire left and right, Pause ends the game; in the demo a button
plays and Pause shows the help.

## Files

| File | What |
|---|---|
| `zoo.c` | all of the game's logic, one for every machine |
| `zoo_data.c/.h` | graphics, the authors' 24x16 mazes, demo, texts |
| `mazes_256x192.c/.h` | 16x12 mazes for 256-pixel screens and their demo |
| `font_koi7.c/.h` | the Specialist's ROM font (characters 20h-7Fh) |
| `plat.h` | what the game takes from the machine |
| `plat_keys.h` | common keys and help screen of the Soviet machines |
| `plat_spec.c` | Specialist: screen at 9000h, ROM monitor routines |
| `mon_soft.c/.h` | the Specialist's monitor routines in C, for machines that show its screen pixel for pixel |
| `hw512.h`, `hw512_vector.c`, `hw512_korvet.c` | their machine parts: Vector 512x256, Korvet |
| `plat_gfx256.c` | machines with a 256-pixel screen: shadow buffer, text, keys |
| `hw.h`, `hw_zx.c`, `hw_vector.c`, `hw_pk8000.c`, `hw_lviv.c`, `hw_msx.c`, `hw_sms.c` | their machine parts and speed constants |
