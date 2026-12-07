;; banked_start.asm -- what runs before main on x80run's machine with pages (--target=banked,
; x80run --banked): the test machine's, test_start.asm, with 256 pages of 16 KB at C000h.
;
; The memory: 0000h-BFFFh is common to all the pages -- the image from 100h, the zeros and the stack
; below C000h -- and C000h-FFFFh is a window onto one of 256 pages of 16 KB, chosen by writing its
; number to port 10h, OUT (10h),A, the 8080's own. The program starts with page 0 there. An object
; or a function declared [[x80::bank(n)]] is in page n (codegen.c, gen_banked and open_page); a call
; into a page goes through the function's trampoline and lib/crt/banked_far.asm, which the driver
; assembles last, with the pages' entries it writes itself (link.c, write_pages_asm). The image is
; NAME.bin and each page with something in it NAME_pN.bin beside it; x80run --banked NAME.bin reads
; them, and NAME.map, which says what is where, for its page guard.
;
; The assembler's device memory keeps the pages apart: ZXSPECTRUM8192's 512 pages of 16 KB, of which
; 0 to 255 are the machine's, in slot 3 at C000h, and 256 to 258 the common memory, slots 0 to 2.

    DEFINE X80_BANKED
    device ZXSPECTRUM8192
    MMU 0 2,256
__x80_window EQU 0C000H     ; where the pages are, for the compiler's code (codegen.c, open_page)
__x80_window_slot EQU 3
    DEFINE X80_FAR_PORT         ; how the runtime's __x80_far_* switch the page (runtime.asm)
    INCLUDE "test_start.asm"
