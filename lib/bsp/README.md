# Board support packages

The code that connects x80cc programs to each machine: the screen, the
keyboard, the sound, the timer. It is ordinary C, the same files as in
`lib/bsp/` of the x80cc archive. These here are from release 0.13.1 and are
updated with each release.

You do not need to add these files to your build yourself. When you build with
`--target=NAME`, x80cc compiles the machine's file together with your program.
So if you edit a file in `lib/bsp/` of your own copy of x80cc, your next build
uses the edited version. You can use this to change the font or the palette,
add your own interrupt handler, or fix something.

| File | Machine | `--target=` |
|---|---|---|
| `zx.h`, `zx.c` | ZX Spectrum 48 and 128, Pentagon | `zx`, `zx128` |
| `specialist.h`, `specialist.c` | Specialist | `specialist` |
| `vector06c.h`, `vector06c.c` | Vector-06C, also with a quasi-disk as memory pages | `vector`, `vector-kd` |
| `lviv.h`, `lviv.c` | PK-01 Lviv | `lviv` |
| `pk8000.h`, `pk8000.c` | PK8000 (Vesta, Hobbit, Sura) | `pk8000` |
| `korvet.h`, `korvet.c` | PK8020 Korvet | `korvet` |
| `okean.h`, `okean.c` | Okean-240 | `okean` |
| `rk86.h`, `rk86.c` | Radio-86RK, Mikrosha, Krista, Apogey BK-01, Partner 01.01 | `rk86`, `rk86-16k`, `mikrosha`, `krista`, `apogey`, `partner` |
| `msx.h`, `msx.c` | MSX, MSX2 | `msx` |
| `sms.h`, `sms.c` | Sega Master System | `sms` |
| `banked.h`, `banked.c` | x80run's machine with memory pages: `banked_page`, `banked_now`; `banked.h` also declares `banked_select` for a machine of your own with pages | `banked`, `bin` |
| `conio.h` | all of the above | |
| `font8x8.c` | the 8x8 font for the machines that draw text themselves | |

Each header describes the machine and every function it offers. `conio.h`
provides the same console functions on every machine (`clrscr`, `gotoxy`,
`kbhit`, `cgetc` and others, named after cc65's). A program that uses only
these and `printf` builds for any of the machines without `#ifdef`.

If you have improved a machine's code, open an issue or a pull request: the
improvement can go into the next release. The startup code, what runs before
and after `main`, is in [lib/crt/](../crt/).
