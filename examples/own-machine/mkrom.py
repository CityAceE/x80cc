#!/usr/bin/env python3
"""mkrom.py -- an MSX cartridge (.rom) from the image x80cc --target=bin makes.

    python mkrom.py PROGRAM.bin PROGRAM.rom [--org ADDR]

--org is the address the image was built for, the same as x80cc's --org (8000h by default).

An MSX cartridge is 16 KB of ROM at 4000h. It starts with the letters AB and the address of its
INIT routine, which the BIOS calls at power-on. The program itself does not run in the ROM: its
variables must be writable, and x80cc puts the initialised ones in the image. So INIT is a loader of
fourteen bytes that copies the image from the cartridge to the RAM at --org and calls it there:

    4000h  'AB', INIT = 4010h, the rest of the header zeros
    4010h  LD HL,4020h / LD DE,org / LD BC,length / LDIR    the copy
           CALL org / RET                                   the program, then back to the BIOS
    4020h  the image

The loader is Z80 code (LDIR), as the MSX has a Z80; the program is 8080 code, which it also runs.
The image may be up to 16352 bytes. Below --stack-top it also needs room for its zeroed variables
and the stack: x80cc prints how much is left. The RAM from 8000h is there on any MSX with 32 KB or
more; a 16 KB MSX has only C000h-FFFFh, so build with --org=0xC000 for it.
"""
import argparse
import struct
import sys

ROM_BASE = 0x4000
ROM_SIZE = 0x4000      # 16 KB
LOADER = 0x4010        # INIT
IMAGE = 0x4020         # where the image lies in the cartridge


def main():
    ap = argparse.ArgumentParser(description='Wrap an x80cc --target=bin image into an MSX cartridge.')
    ap.add_argument('bin')
    ap.add_argument('rom')
    ap.add_argument('--org', type=lambda s: int(s, 0), default=0x8000,
                    help='the address the image was built for (x80cc --org), 0x8000 by default')
    a = ap.parse_args()

    image = open(a.bin, 'rb').read()
    room = ROM_BASE + ROM_SIZE - IMAGE
    if len(image) > room:
        sys.exit('mkrom.py: %s is %d bytes, a 16 KB cartridge holds %d' % (a.bin, len(image), room))
    if a.org < 0x8000 or a.org + len(image) > 0xF380:
        sys.exit('mkrom.py: the image must lie in the RAM between 8000h and F380h')

    header = b'AB' + struct.pack('<H', LOADER) + bytes(12)
    loader = (b'\x21' + struct.pack('<H', IMAGE) +       # LD HL,image in the cartridge
              b'\x11' + struct.pack('<H', a.org) +       # LD DE,org
              b'\x01' + struct.pack('<H', len(image)) +  # LD BC,length
              b'\xED\xB0' +                              # LDIR
              b'\xCD' + struct.pack('<H', a.org) +       # CALL org
              b'\xC9')                                   # RET
    rom = header + loader
    rom += bytes(IMAGE - ROM_BASE - len(rom)) + image
    rom += b'\xFF' * (ROM_SIZE - len(rom))
    with open(a.rom, 'wb') as f:
        f.write(rom)
    print('%s: %d bytes of program, from %04Xh' % (a.rom, len(image), a.org))


if __name__ == '__main__':
    main()
