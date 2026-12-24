# Startup code

What runs before `main` and after it on each machine: where the program is
loaded, the stack, clearing the variables that start as zeros, copying the
initial values to RAM for a cartridge, the frame interrupt where the machine
has one, and where the program goes when it ends - the monitor, BASIC, CP/M.
It is assembly for sjasmplus, the same files as in `lib/crt/` of the x80cc
archive. These here are from release 0.13.1 and are updated with each
release.

You do not need to add these files to your build yourself. When you build with
`--target=NAME`, x80cc assembles the machine's file first, then your program.
So if you edit a file in `lib/crt/` of your own copy of x80cc, your next build
uses the edited version: another address, another stack, another way back.

| File | Machine | `--target=` |
|---|---|---|
| `spec_start.asm` | Specialist | `specialist` |
| `vector_start.asm` | Vector-06C | `vector` |
| `vector_kd_start.asm`, `vector_kd_load.asm`, `vector_far.asm` | Vector-06C with a quasi-disk as memory pages: the start, the unpacking of the pages from the `.rom`, and the calls of functions in a page | `vector-kd` |
| `rk86_start.asm` | Radio-86RK, Mikrosha, Krista, Apogey BK-01, Partner 01.01 | `rk86`, `rk86-16k`, `mikrosha`, `krista`, `apogey`, `partner` |
| `korvet_start.asm` | PK8020 Korvet | `korvet` |
| `okean_start.asm` | Okean-240 | `okean` |
| `lviv_start.asm` | PK-01 Lviv | `lviv` |
| `pk8000_start.asm` | PK8000 (Vesta, Hobbit, Sura) | `pk8000` |
| `cpm_start.asm` | CP/M 2.2 | `cpm` |
| `zx_start.asm` | ZX Spectrum 48 | `zx` |
| `zx128_start.asm`, `zx128_far.asm` | ZX Spectrum 128, Pentagon: the 48's start with the memory pages, and the calls of functions in a page | `zx128` |
| `msx_start.asm`, `msx_far.asm` | MSX, MSX2 (a cartridge; over 32 KB with the ASCII16 mapper) | `msx` |
| `sms_start.asm`, `sms_far.asm` | Sega Master System (a cartridge; over 32 KB with the Sega mapper) | `sms` |
| `test_start.asm`, `testio.asm` | x80run, the emulator in the archive | `test` |
| `banked_start.asm`, `banked_far.asm` | x80run's machine with memory pages (256 of 16 KB, port 10h); `banked_far.asm` also serves a machine of your own with pages, `--page-window` | `banked`, `bin` |
| `bin_start.asm` | no machine: a bare image; with `--page-window`, pages switched by your `banked_select` | `bin` |

Each file begins with a description of the machine as the program finds it
and of what the file does.

The `*_far.asm` files are the calls of functions in a memory page: they switch
the page in, call the function and switch the previous page back.

With `-mcpu=z80` the files use the Z80's LDIR to clear the variables and copy
their initial values (`X80_Z80` in the files).

The compiler's own runtime (`runtime.asm`, `runtime32.asm`: multiplication,
division, shifts, copying) is not here: it belongs to the compiler, not to a
machine.

If you have improved a machine's code, open an issue or a pull request: the
improvement can go into the next release.
