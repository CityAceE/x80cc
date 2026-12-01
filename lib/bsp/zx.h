/* zx.h -- the board support package for the ZX Spectrum 48.
 *
 * lib/bsp/zx.c is the implementation; lib/crt/zx_start.asm the startup. The program is 8080 code,
 * which the Spectrum's Z80 runs as it is. What the machine gives a program:
 *
 *   the screen    256 by 192 dots at 4000h, a dot a bit, and at 5800h an attribute for each
 *                 character cell of 8 by 8: the colour of its set dots (ink), of the rest
 *                 (paper), bright, flashing. The rows of dots are in an order of their own:
 *                 a cell's eight rows are 256 bytes apart (zx_cell_at);
 *   the border    and the speaker: port FEh, bits 0 to 2 the border's colour, bit 4 the speaker;
 *   the keyboard  eight half rows of five keys, read from port FEh with the half row selected by
 *                 a 0 in the high byte of the port's address -- which IN A,(n) takes from A;
 *   the clock     the ROM's frame interrupt, fifty a second (IM 1, left on by BASIC), which
 *                 counts the frames in FRAMES, 5C78h. It needs IY as BASIC left it: 8080 code
 *                 never touches IY.
 */
#ifndef X80_BSP_ZX_H
#define X80_BSP_ZX_H

#include <stdbool.h>
#include <stdint.h>

#define ZX_COLS 32
#define ZX_ROWS 24

/* Colours as the game's pictures number them: the bits are the blue, green and red. The
 * Spectrum's own numbering (blue 1, red 2, green 4) is zx_ink's. */
enum { ZX_BLACK, ZX_BLUE, ZX_GREEN, ZX_CYAN, ZX_RED, ZX_MAGENTA, ZX_YELLOW, ZX_WHITE };
enum { ZX_BRIGHT = 0x40 };

/* The attribute of ink `rgb` (0..7, the pictures' numbering) on black paper. */
static inline uint8_t zx_ink(uint8_t rgb) {
    return (uint8_t)((rgb & 1) | ((rgb & 4) >> 1) | ((rgb & 2) << 1));
}

/* The frames counted by the ROM's interrupt: the low byte of FRAMES. */
#define zx_frames (*(volatile uint8_t *)0x5C78u)
/* Waits until `zx_frames` reaches `until` (a byte already past counts as reached, up to 127
 * frames), or for `frames` more. */
void zx_wait_until(uint8_t until);
void zx_wait(uint8_t frames);

/* The screen black, dots and attributes, and the border black. */
void zx_cls(void);
/* The address of row 0 of character cell (cx, cy); row r is r * 256 on. */
static inline uint8_t *zx_cell_at(uint8_t cx, uint8_t cy) {
    return (uint8_t *)(((uint16_t)(0x40u | (cy & 0x18u)) << 8) | (uint8_t)((uint8_t)(cy << 5) | cx));
}
/* A picture of eight rows from `rows`, every other byte of it (the pictures keep a colour
 * before each row, zx_tile skips them), with attribute `attr`. */
void zx_tile(uint8_t cx, uint8_t cy, const uint8_t *rows, uint8_t attr);
/* An 8 by 8 shape, top row first, high bit left, with attribute `attr`. */
void zx_glyph(uint8_t cx, uint8_t cy, uint8_t attr, const uint8_t *shape);
void zx_char(uint8_t cx, uint8_t cy, uint8_t attr, char ch);

/* The keys held in half row `half` -- the high byte of the port's address, a 0 bit selecting a
 * half row, 00h all of them -- as bits 0 to 4, a bit set for a key held. */
uint8_t zx_kbd(uint8_t half);
enum {
    ZX_HALF_CAPS_V = 0xFE,  /* CAPS SHIFT, Z, X, C, V */
    ZX_HALF_A_G = 0xFD,     /* A, S, D, F, G */
    ZX_HALF_Q_T = 0xFB,     /* Q, W, E, R, T */
    ZX_HALF_1_5 = 0xF7,     /* 1, 2, 3, 4, 5 */
    ZX_HALF_0_6 = 0xEF,     /* 0, 9, 8, 7, 6 */
    ZX_HALF_P_Y = 0xDF,     /* P, O, I, U, Y */
    ZX_HALF_ENTER_H = 0xBF, /* ENTER, L, K, J, H */
    ZX_HALF_SPACE_B = 0x7F, /* SPACE, SYMBOL SHIFT, M, N, B */
    ZX_HALF_ALL = 0x00,
};

/* The speaker: a square wave whose half is 61 + 24 * `loops` T-states, until `zx_frames` is
 * `until` (zx_start.asm; loops 1 or more). */
void zx_beep(uint8_t until, uint16_t loops);

#if defined(X80_TARGET_ZX128)
/* The ZX Spectrum 128's pages, --target=zx128: page `page` (0 to 7) at C000h, and the one that was
 * there returned. An object declared [[x80::bank(n)]] is in page n at C000h, and is read and
 * written only while page n is there; the program starts with page 0 there. */
uint8_t zx_bank(uint8_t page);
#endif

#endif
