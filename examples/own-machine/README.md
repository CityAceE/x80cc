# A machine of your own, shown on the MSX

x80cc 0.11.0 has `--target=msx`, but a machine needs no target of its own to
be programmed: this example shows how, on the MSX. `--target=bin` gives plain
8080 code for any address, and the MSX's Z80 runs it as it is. The rest is
three small files:

| File | What it does |
|---|---|
| `msx.h` | declares the BIOS routines as C functions with `[[x80::at]]`: `CHPUT` (a character), `CHGET` (a key), `INITXT` (the text screen), `BEEP` |
| `msx.c` | makes `putchar` and `getchar` of them, so `printf` and the rest of `<stdio.h>` work |
| `mkrom.py` | wraps the binary into a 16 KB cartridge (`.rom`) that the MSX starts at power-on |
| `hello.c` | the program: `printf`, `strlen`, the keyboard and the beep |

## Build

```
x80cc --target=bin --org=0x8000 --stack-top=0xF380 -o hello.bin hello.c msx.c
python mkrom.py hello.bin hello.rom
```

`hello.rom` runs in any MSX emulator or from a flash cartridge. It was checked
in openMSX with its free C-BIOS on the MSX1 and the MSX2+:

```
openmsx -machine C-BIOS_MSX1_EU -cart hello.rom
```

For an MSX with only 16 KB of RAM, build with `--org=0xC000` and run
`python mkrom.py --org 0xC000 hello.bin hello.rom`.

## How the cartridge works

An MSX cartridge is ROM at 4000h. It starts with the letters `AB` and the
address of a routine that the BIOS calls at power-on. Here that routine is a
loader of 14 bytes: it copies the program from the cartridge into RAM at
`--org` and calls it there. The program needs to be in RAM because x80cc puts
its initialized variables in the image, and they must be writable.

The same steps work for any machine with an 8080 or a Z80: your own `putchar`
through the machine's ROM, `--target=bin` with addresses in its free RAM, and
a short script that makes a file the machine can load. If your machine works
this way, tell us: it can become a `--target` of its own.

Needs x80cc 0.10.0 or newer and Python 3.
