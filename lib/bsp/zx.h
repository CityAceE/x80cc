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
 *                 never touches IY;
 *   the AY        the 128's and the Pentagon's sound chip, AY-3-8910 or YM2149 (and a 48's AY
 *                 interface on the same ports): three square-wave channels, noise, an envelope
 *                 -- zx_ay_write and the rest below.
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

/* The AY sound chip: its sixteen registers -- the three channels' tone periods (0 and 1 for A, 2
 * and 3 for B, 4 and 5 for C: twelve bits, low byte first), the noise's period (6), the mixer
 * (7), the channels' volumes (8, 9, 10: 0 to 15, or 16 for the envelope's), the envelope's period
 * (11 and 12) and shape (13). Port FFFDh selects a register, BFFDh writes it: the Z80's OUT (C),
 * which the 8080 has not, so these are the one place the program's code is the Z80's. A tone of
 * `period` sounds at 1773400 / (16 * period) Hz on the 128 (its chip's clock 1.7734 MHz).
 * Not from the main program and an interrupt handler both: the register selected in between is
 * the other's. On a 48 with no AY nothing happens. */
enum {
    ZX_AY_TONE_A = 0, ZX_AY_TONE_B = 2, ZX_AY_TONE_C = 4, ZX_AY_NOISE = 6, ZX_AY_MIXER = 7,
    ZX_AY_VOLUME_A = 8, ZX_AY_VOLUME_B = 9, ZX_AY_VOLUME_C = 10, ZX_AY_ENV_PERIOD = 11,
    ZX_AY_ENV_SHAPE = 13,
};
/* The mixer's bits: a 0 lets a channel's tone or noise through. */
enum {
    ZX_AY_NO_TONE_A = 0x01, ZX_AY_NO_TONE_B = 0x02, ZX_AY_NO_TONE_C = 0x04,
    ZX_AY_NO_NOISE_A = 0x08, ZX_AY_NO_NOISE_B = 0x10, ZX_AY_NO_NOISE_C = 0x20,
};
enum { ZX_AY_ENVELOPE = 16 }; /* a volume: the envelope's, not a fixed one */

void zx_ay_write(uint8_t reg, uint8_t value);
uint8_t zx_ay_read(uint8_t reg);

/* Channel `ch` (0, 1, 2 for A, B, C) at tone period `period` (1 to 4095). */
static inline void zx_ay_tone(uint8_t ch, uint16_t period) {
    zx_ay_write((uint8_t)(ch * 2), (uint8_t)period);
    zx_ay_write((uint8_t)(ch * 2 + 1), (uint8_t)(period >> 8));
}
/* Channel `ch`'s volume: 0 (silent) to 15, or ZX_AY_ENVELOPE. */
static inline void zx_ay_volume(uint8_t ch, uint8_t volume) {
    zx_ay_write((uint8_t)(ZX_AY_VOLUME_A + ch), volume);
}
/* The mixer: ZX_AY_NO_* bits of what is kept quiet; 0x38, the noise off and the three tones on. */
static inline void zx_ay_mixer(uint8_t bits) { zx_ay_write(ZX_AY_MIXER, bits); }
/* The noise's period, 0 to 31. */
static inline void zx_ay_noise(uint8_t period) { zx_ay_write(ZX_AY_NOISE, period); }
/* The envelope: its period, and its shape (0 to 15), which starts it again. */
static inline void zx_ay_envelope(uint16_t period, uint8_t shape) {
    zx_ay_write(ZX_AY_ENV_PERIOD, (uint8_t)period);
    zx_ay_write(ZX_AY_ENV_PERIOD + 1, (uint8_t)(period >> 8));
    zx_ay_write(ZX_AY_ENV_SHAPE, shape);
}
/* All three channels silent: their volumes 0. */
static inline void zx_ay_off(void) {
    zx_ay_write(ZX_AY_VOLUME_A, 0);
    zx_ay_write(ZX_AY_VOLUME_B, 0);
    zx_ay_write(ZX_AY_VOLUME_C, 0);
}

#if defined(X80_TARGET_ZX128)
/* The ZX Spectrum 128's pages, --target=zx128: page `page` (0 to 7) at C000h, and the one that was
 * there returned. An object declared [[x80::bank(n)]] is in page n at C000h, and is read and
 * written only while page n is there; the program starts with page 0 there. */
uint8_t zx_bank(uint8_t page);
#endif

#endif
