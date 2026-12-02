# Startup code

What runs before `main` and after it on each machine: where the program is
loaded, the stack, clearing the variables that start as zeros, copying the
initial values to RAM for a cartridge, the frame interrupt where the machine
has one, and where the program goes when it ends - the monitor, BASIC, CP/M.
It is assembly for sjasmplus, the same files as in `lib/crt/` of the x80cc
archive. These here are from release 0.11.0 and are updated with each
release; `zx_start.asm` is already the next one's (see below).

You do not need to add these files to your build yourself. When you build with
`--target=NAME`, x80cc assembles the machine's file first, then your program.
So if you edit a file in `lib/crt/` of your own copy of x80cc, your next build
uses the edited version: another address, another stack, another way back.

| File | Machine | `--target=` |
|---|---|---|
| `spec_start.asm` | Specialist | `specialist` |
| `vector_start.asm` | Vector-06C | `vector` |
| `rk86_start.asm` | Radio-86RK, Mikrosha, Krista, Apogey BK-01, Partner 01.01 | `rk86`, `rk86-16k`, `mikrosha`, `krista`, `apogey`, `partner` |
| `korvet_start.asm` | PK8020 Korvet | `korvet` |
| `okean_start.asm` | Okean-240 | `okean` |
| `lviv_start.asm` | PK-01 Lviv | `lviv` |
| `pk8000_start.asm` | PK8000 (Vesta, Hobbit, Sura) | `pk8000` |
| `cpm_start.asm` | CP/M 2.2 | `cpm` |
| `zx_start.asm` | ZX Spectrum 48 | `zx` |
| `zx128_start.asm`, `zx128_far.asm` | ZX Spectrum 128, Pentagon: the 48's start with the memory pages, and the calls of functions in a page | `zx128` |
| `msx_start.asm` | MSX, MSX2 (a cartridge) | `msx` |
| `sms_start.asm` | Sega Master System (a cartridge) | `sms` |
| `test_start.asm`, `testio.asm` | x80run, the emulator in the archive | `test` |
| `bin_start.asm` | no machine: a bare image | `bin` |

Each file begins with a description of the machine as the program finds it
and of what the file does.

**`zx_start.asm`, a replacement for 0.11.0's.** In 0.11.0 a program for the ZX
Spectrum stops with HALT when `main` ends. This version returns to BASIC, as a
routine called by `USR` does: the value `main` returns (or `exit`'s) is what
`USR` gives, so `PRINT USR 32768` prints it; BASIC's stack, IM 1 and on the 128
its memory page come back. Put it into `lib/crt/` of x80cc 0.11.0 in place of
the old one; nothing else is needed. It is the default from the next release.

The compiler's own runtime (`runtime.asm`, `runtime32.asm`: multiplication,
division, shifts, copying) is not here: it belongs to the compiler, not to a
machine.

If you have improved a machine's code, open an issue or a pull request: the
improvement can go into the next release.
