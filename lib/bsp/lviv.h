/* lviv.h -- the board support package for the ПК-01 «Львов».
 *
 * lib/bsp/lviv.c is the implementation; lib/crt/lviv_start.asm the startup, which also puts the
 * routines that work with the screen at 8000h. What the machine gives a program:
 *
 *   the screen    256 by 256 dots in four colours, 16 KB of its own. It is not in the address
 *                 space normally: bit 1 of port C2h, 0, puts it at 4000h-7FFFh, and then the RAM of
 *                 0000h-7FFFh is gone -- 0000h-3FFFh shows 8000h-BFFFh -- so what runs with the
 *                 screen open, and what it reads, is at 8000h or above. A row is 64 bytes, a byte
 *                 four dots, a dot's colour code 0 to 3 its bit in the high half (2) and in the low
 *                 half (1) of the byte;
 *   the palette   port C1h, bits 0 to 6: which four of the eight colours the codes are, seven sets
 *                 with a black background (LV_PAL_*); bit 7 lets the speaker sound;
 *   the speaker   bit 0 of port C2h, set and cleared through the control word, C3h;
 *   the keyboard  a matrix of 8 by 8 on ports D0h (out, a 0 selects) and D1h (in, 0 for pressed),
 *                 and one of 4 by 4 on the halves of D2h;
 *   no interrupt, and no timer: time is what the program counts.
 */
#ifndef X80_BSP_LVIV_H
#define X80_BSP_LVIV_H

#include <stdbool.h>
#include <stdint.h>

/* The screen in character cells of eight by eight dots. */
#define LV_COLS 32
#define LV_ROWS 32

/* Colours as the game's pictures number them: the bits are the blue, green and red. */
enum { LV_BLACK, LV_BLUE, LV_GREEN, LV_CYAN, LV_RED, LV_MAGENTA, LV_YELLOW, LV_WHITE };

/* The seven palettes with a black background: the value of port C1h (bits 0 to 6), and what the
 * codes 0 to 3 show (Emu80's model of the machine). */
enum {
    LV_PAL_RCW = 72, /* black, red, cyan, white */
    LV_PAL_RWB = 83, /* black, red, white, blue */
    LV_PAL_RCM = 74, /* black, red, cyan, magenta */
    LV_PAL_BGR = 15, /* black, blue, green, red */
    LV_PAL_BGY = 13, /* black, blue, green, yellow */
    LV_PAL_MGR = 14, /* black, magenta, green, red */
    LV_PAL_MGY = 12, /* black, magenta, green, yellow */
};

/* The machine set up: the screen closed and cleared, the palette `pal`, the speaker allowed. */
void lv_init(uint8_t pal);
/* Another palette; and the colour, 0..3, that each of the eight shows best in it -- the nearest of
 * its three. */
void lv_palette(uint8_t pal);
extern uint8_t lv_code[8];

/* The screen, through the routines at 8000h (lviv_start.asm). */
void lv_cls(void);
/* Eight rows of two bytes -- a character cell -- from `src`, which must be at 8000h or above, to
 * cell (cx, cy). */
void lv_cell(uint8_t cx, uint8_t cy, const uint8_t *src);
/* A row of eight dots in colour code `code` as the cell's two bytes. */
static inline uint16_t lv_row(uint8_t dots, uint8_t code) {
    uint8_t l = dots >> 4, r = dots & 0x0Fu;
    uint8_t a = (uint8_t)(((code & 2) ? l << 4 : 0) | ((code & 1) ? l : 0));
    uint8_t b = (uint8_t)(((code & 2) ? r << 4 : 0) | ((code & 1) ? r : 0));
    return (uint16_t)(a | (uint16_t)b << 8);
}
/* An 8 by 8 shape, top row first, high bit left, in colour code `code` on black. */
void lv_glyph(uint8_t cx, uint8_t cy, uint8_t code, const uint8_t *shape);
void lv_char(uint8_t cx, uint8_t cy, uint8_t code, char ch);

/* The keyboard: the eight half rows of the main matrix, as port D1h reads them with the half row
 * of D0h's bit `row` selected, a bit set for a key held; and the four of the cursor keys and F. */
uint8_t lv_kbd_row(uint8_t row);
uint8_t lv_kbd_func(uint8_t row);
/* Where the keys the game uses are. */
enum {
    LV_ROW_SPACE = 3, LV_KEY_SPACE = 0x01,
    LV_ROW_ENTER = 1, LV_KEY_ENTER = 0x08,
    LV_ROW_CLEAR = 4, LV_KEY_CLEAR = 0x01, /* СТР */
    LV_ROW_DIGITS = 4,                     /* 1..5: bits 7..3 */
    LV_ROW_DIGITS2 = 0,                    /* 6, 7, 8: bits 0..2; 0 and 9: bits 6, 7 */
    LV_FUNC_ARROWS = 3,                    /* right, up, left, down: bits 0..3 */
};

#endif
