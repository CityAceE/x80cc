; vector_kd_start.asm -- what runs before main on the Вектор-06Ц with its quasi-disk's pages
; (--target=vector-kd): vector_start.asm's, with the window of the quasi-disk, A000h-DFFFh, onto
; pages 0 to 3 of it for the program's functions and objects in pages, [[x80::bank(n)]] or placed
; there by the compiler when the program does not fit below 8000h.
;
; The image is a .rom as on the plain Вектор, with the pages after it, compressed (link.c,
; write_vector_kd; vector_kd_load.asm): the startup puts them in the quasi-disk before anything else, and the window is off when main starts
; -- common memory and the screen at A000h-DFFFh, as on the plain Вектор. A call into a page goes
; through the function's trampoline and lib/crt/vector_far.asm, which switches the window on onto
; its page and back after; the page is in _vc_kd_port, the board support package's
; (lib/bsp/vector06c.c), as the port is not read back. With the window on, A000h-DFFFh is the page's,
; and the screen's planes there are out of reach: the package's drawing switches it off and back,
; and a program that writes the screen itself from a function in a page does the same
; (vc_kd_screen, vector06c.h).

    DEFINE X80_VECTOR_KD
    INCLUDE "vector_start.asm"
