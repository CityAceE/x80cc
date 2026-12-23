/* banked.h -- x80run's machine with pages, --target=banked: what it gives a program.
 *
 * The memory: 0000h-BFFFh is common -- the program from 100h, its variables and the stack below
 * C000h -- and C000h-FFFFh a window onto one of 256 pages of 16 KB, chosen by writing the page's
 * number to port 10h. An object or a function declared [[x80::bank(n)]] is in page n:
 *
 *     [[x80::bank(1)]] const uint8_t level[12000] = { ... };
 *     [[x80::bank(3)]] void make_level(uint8_t n) { ... }
 *
 * A function in a page is called as any other: the compiler's trampoline switches its page in and
 * back (lib/crt/banked_far.asm). An object in a page is read and written only while its page is
 * at C000h, which banked_page switches. The program starts with page 0 there; the machine and the
 * console are x80run's test machine's (putchar, the exit status). lib/crt/banked_start.asm is the
 * startup; the build writes NAME.bin, NAME_pN.bin for each page and NAME.map, which x80run --banked
 * reads to stop a program the moment it runs or reads in the wrong page.
 */
#ifndef X80_BSP_BANKED_H
#define X80_BSP_BANKED_H

#include <stdint.h>

/* On a machine of your own, --target=bin --page-window=ADDR:SIZE, the program defines this one, and the
 * calls into pages and the accesses to objects in them switch pages by it: page `page` into the window,
 * by a port, a register in memory, a call of the system -- the number is the compiler's, 0 to 255 or
 * as --page-window says, and may be looked up in a table. It is in common memory with whatever it
 * calls, and may change any register. The startup calls it with the first page before main. An
 * interrupt's handler that calls into pages calls it too, perhaps while it runs.
 *
 *     void banked_select(uint8_t page) { __builtin_x80_out(0xE1, page); }
 *
 * banked_page and banked_now below are there as on --target=banked, the window where you said. */
void banked_select(uint8_t page);

/* And this one, on a machine with two windows, --data-window=ADDR as well: page `page` into the second
 * one, of the same size, where the objects in pages are then, functions alone being in the first. A
 * function in a page then reads and writes the objects of any other page itself, banked_page and
 * banked_now being about the second window. As banked_select in all else. */
void banked_select_data(uint8_t page);

/* Page `page` (0 to 255) at C000h, and the one that was there returned. */
uint8_t banked_page(uint8_t page);

/* The page at C000h now. */
uint8_t banked_now(void);

#endif
