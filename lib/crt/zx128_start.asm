; zx128_start.asm -- what runs before main, on the ZX Spectrum 128 (and the Pentagon): the 48's,
; zx_start.asm, with the image from 6100h (24832), the zeros and the stack below C000h, where the pages are,
; and zx_bank, which pages them in.
;
; The pages at C000h hold the objects declared [[x80::bank(n)]]: the loader of each format puts
; them there before it starts the program, which finds page 0 at C000h and the 48's ROM
; at 0000h, as the loader leaves them.

    DEFINE X80_ZX128
    INCLUDE "zx_start.asm"
