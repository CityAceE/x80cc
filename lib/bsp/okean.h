/* okean.h -- the board support package for the "Океан-240", as a header.
 *
 * lib/bsp/okean.c is the implementation, which `x80cc --target=okean` compiles with the program;
 * lib/crt/okean_start.asm the startup. The program is a .COM, which CP/M loads at 100h and starts;
 * from then the machine is the program's, the ROM switched out. What the machine gives it:
 *
 *   the memory    RAM from 0000h to FFFFh: the program from 100h, its zeros and stack below
 *                 C000h, the screen above. 0000h-00FFh holds the interrupts' jumps (0004h, 0010h).
 *   the screen    256 by 256 dots in four colours, a code 0..3 for each dot, which the palette
 *                 makes one of eight sets of four (OK_PAL_*). Column x8 of 8 dots is 512 bytes at
 *                 C000h + 512 * x8: a byte for each line of the first plane, then each line's of
 *                 the second (OK_PLANE1, OK_PLANE2); bit 0 the left dot, a dot's code its bit in the
 *                 first plane (1) and in the second (2). OK_COLS by OK_ROWS cells of 8 by 8.
 *   the keyboard  a code for each key pressed, as a terminal's: letters and signs as they are, the
 *                 arrows 08h, 18h, 19h, 1Ah, ВК 0Dh, and again as a held key repeats -- not which
 *                 keys are down. The interrupt keeps the last few (ok_key).
 *   the sound     a speaker the processor flips (ok_beep).
 *   the time      the timer's interrupt, 50 a second: ok_frames.
 *
 * putchar writes at a cursor of its own in the 8x8 font of lib/bsp/font8x8.c: '\n' a new line,
 * '\r' its start, '\b' a column back, the screen scrolled up past the last line (by the machine's
 * own scroll, OK_SCROLL). getchar reads a line, shown as it is typed.
 */
#ifndef X80_BSP_OKEAN_H
#define X80_BSP_OKEAN_H

#include <stdbool.h>
#include <stdint.h>

/* The screen in cells of eight by eight dots. */
#define OK_COLS 32
#define OK_ROWS 32
/* Line y (0..255) of column x8 (0..31), its first plane's byte and its second's; as the screen is
 * not scrolled -- OK_SCROLL lines on the screen are line 0 of memory. */
#define OK_PLANE1(x8, y) (((volatile unsigned char *)0xC000u)[(unsigned)(x8) * 512u + (uint8_t)(y)])
#define OK_PLANE2(x8, y) (((volatile unsigned char *)0xC100u)[(unsigned)(x8) * 512u + (uint8_t)(y)])
/* The line of memory the screen starts with: the console scrolls by it. */
extern uint8_t ok_scroll;

/* Colours as the eight-colour pictures number them: the bits are the blue, green and red. */
enum { OK_BLACK, OK_BLUE, OK_GREEN, OK_CYAN, OK_RED, OK_MAGENTA, OK_YELLOW, OK_WHITE };

/* The palettes: what the codes 0..3 show (Emu80's model of the machine). */
enum {
    OK_PAL_GBR = 0,   /* black, green, blue, red */
    OK_PAL_W_GBR = 1, /* white, green, blue, red */
    OK_PAL_G_BMC = 2, /* green, blue, magenta, cyan */
    OK_PAL_GYW = 3,   /* black, green, yellow, white: CP/M's, and the program's as it starts */
    OK_PAL_GCR = 4,   /* black, green, cyan, red */
    OK_PAL_RBC = 5,   /* black, red, blue, cyan */
    OK_PAL_B_WCR = 6, /* blue, white, cyan, red */
};

/* Another palette; and the code, 0..3, that each of the eight colours shows best in it: the code
 * of black for black, of the nearest of the other three for the rest. */
void ok_palette(uint8_t pal);
extern uint8_t ok_code[8];

/* The screen cleared, code 0. */
void ok_cls(void);
/* A cell, eight rows of two bytes from `src` -- each row's first plane, then its second -- to
 * cell (cx, cy). */
void ok_cell(uint8_t cx, uint8_t cy, const uint8_t *src);
/* A row of eight dots, bit 7 the left, in code `code`, as a cell's two bytes: the first plane's in
 * the low byte. */
uint16_t ok_row(uint8_t dots, uint8_t code);
/* An 8 by 8 shape, top row first, bit 7 the left, in code `code` on code 0. */
void ok_glyph(uint8_t cx, uint8_t cy, uint8_t code, const uint8_t *shape);
/* Character c of the 8x8 font (lib/bsp/font8x8.c: 20h-5Fh, small Latin letters as capitals,
 * anything else as a space). */
void ok_char(uint8_t cx, uint8_t cy, uint8_t code, char c);

/* The keyboard. ok_key: the next code typed, of those the interrupt has kept, or 0 when there is
 * none. ok_inkey: the key held, as near as a keyboard that only types can tell -- the last code
 * typed, while it is no older than OK_HOLD frames, else -1; a key held down repeats, and stays so. */
uint8_t ok_key(void);
int ok_inkey(void);
enum { OK_HOLD = 12 };
/* The keys with no letter on them. */
enum { OK_KEY_LEFT = 0x08, OK_KEY_RIGHT = 0x18, OK_KEY_UP = 0x19, OK_KEY_DOWN = 0x1A, OK_KEY_ENTER = 0x0D,
       OK_KEY_ESC = 0x1B };

/* The frames: 50 a second, from the start. Waits, halted, until ok_frames reaches `until`; and
 * for `frames` frames. */
extern volatile uint16_t ok_frames;
void ok_wait_until(uint16_t until);
void ok_wait(uint16_t frames);

/* A square wave on the speaker until the low byte of ok_frames is `until`, each half 64 + 24 *
 * loops T-states of the 2.4 MHz (lib/crt/okean_start.asm). */
void ok_beep(uint8_t until, uint16_t loops);

/* The interrupts' handlers, which the startup puts at 0004h and 0010h. */
void ok_isr_key(void);
void ok_isr_tick(void);

#endif
