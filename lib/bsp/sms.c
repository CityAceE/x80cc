/* sms.c -- the board support package for the Sega Master System: see sms.h. Compiled with the
 * program by `x80cc --target=sms`. */

#include "conio.h"
#include "sms.h"
#include <stdbool.h>
#include <stdint.h>

/* IN and OUT, which C has no way to say. */
#define OUT(port, v) __asm__ volatile("OUT (%1),A" : : "a"((uint8_t)(v)), "n"(port) : "cc")
#define IN(port, v) __asm__ volatile("IN A,(%1)" : "=a"(v) : "n"(port) : "cc")

/* The video chip's data and control (and status), the joypads', the sound chip's. */
enum { P_VDP_DATA = 0xBE, P_VDP_CTL = 0xBF, P_PAD1 = 0xDC, P_PAD2 = 0xDD, P_PSG = 0x7F };

/* ------------------------------------------------------------------------- */
/* The video chip                                                            */
/* ------------------------------------------------------------------------- */

/* The two bytes with the interrupts off: the frame interrupt reads the status, and a read in
 * between would make the second the first. */
static void vdp_ctl2(uint8_t lo, uint8_t hi) {
    __asm__ volatile("DI");
    OUT(P_VDP_CTL, lo);
    OUT(P_VDP_CTL, hi);
    __asm__ volatile("EI");
}

void sms_vdp_reg(uint8_t reg, uint8_t v) { vdp_ctl2(v, (uint8_t)(0x80u | reg)); }

void sms_vram_at(uint16_t vram) { vdp_ctl2((uint8_t)vram, (uint8_t)((vram >> 8 & 0x3Fu) | 0x40u)); }

[[gnu::noinline]] void sms_vram_put(uint8_t v) { OUT(P_VDP_DATA, v); }

void sms_vram_write(uint16_t vram, const void *src, uint16_t n) {
    const uint8_t *p = src;
    sms_vram_at(vram);
    for (; n; n--) OUT(P_VDP_DATA, *p++);
}

void sms_vram_fill(uint16_t vram, uint8_t v, uint16_t n) {
    sms_vram_at(vram);
    for (; n; n--) sms_vram_put(v);
}

void sms_color(uint8_t index, uint8_t rgb) {
    vdp_ctl2((uint8_t)(index & 31u), 0xC0);
    OUT(P_VDP_DATA, rgb);
}

void sms_tile(uint16_t n, const uint8_t *data) { sms_vram_write(SMS_TILES + n * 32u, data, 32); }

void sms_tile_shape(uint16_t n, const uint8_t *shape, uint8_t ink, uint8_t paper) {
    uint8_t tile[32], *t = tile;
    for (uint8_t r = 0; r < 8; r++) {
        uint8_t on = shape[r], off = (uint8_t)~on;
        for (uint8_t plane = 1; plane < 16; plane <<= 1)
            *t++ = (uint8_t)((ink & plane ? on : 0) | (paper & plane ? off : 0));
    }
    sms_tile(n, tile);
}

/* The row of the cells' table that the screen's row 0 shows: the console scrolls by it. */
static uint8_t top;

void sms_cell(uint8_t cx, uint8_t cy, uint16_t name) {
    uint8_t row = (uint8_t)(cy + top);
    if (row >= SMS_ROWS_ALL) row = (uint8_t)(row - SMS_ROWS_ALL);
    sms_vram_at(SMS_NAMES + (uint16_t)(row * 32u + cx) * 2u);
    sms_vram_put((uint8_t)name);
    sms_vram_put((uint8_t)(name >> 8));
}

/* How many times the screen was cleared: sms_draw starts its tiles afresh after it, as no cell shows
 * them any more -- counted here rather than called, so that sms_cls does not bring sms_draw's 512
 * bytes along. */
static uint8_t cleared;

void sms_cls(void) {
    sms_vram_fill(SMS_NAMES, 0, SMS_ROWS_ALL * 32u * 2u);
    cleared++;
    top = 0;
    sms_vdp_reg(9, 0);
}

void sms_sprite(uint8_t n, uint8_t x, uint8_t y, uint8_t tile) {
    sms_vram_at(SMS_SPRITES + n);
    sms_vram_put((uint8_t)(y - 1u)); /* the chip shows a sprite a line below its y */
    sms_vram_at(SMS_SPRITES + 0x80u + n * 2u);
    sms_vram_put(x);
    sms_vram_put(tile);
}

void sms_sprites_end(uint8_t n) {
    if (n >= 64) return;
    sms_vram_at(SMS_SPRITES + n);
    sms_vram_put(0xD0);
}

#include "font8x8.c"

const uint8_t *sms_glyph(char c) {
    uint8_t k = (uint8_t)c;
    if (k >= 'a' && k <= 'z') k = (uint8_t)(k - 0x20);
    if (k < SP_FONT_FIRST || k > SP_FONT_LAST) k = ' ';
    return &sp_font8x8[(k - SP_FONT_FIRST) * 8u];
}

/* The tiles made by sms_draw: for each slot of the hash the shape, the ink and the tile, as its
 * distance from sms_draw_from -- 512 bytes in all, of the 8 K. */
enum { DRAW_SLOTS = 128 };
static const uint8_t *draw_shape[DRAW_SLOTS];
static uint8_t draw_ink[DRAW_SLOTS], draw_tile[DRAW_SLOTS];
static uint8_t draw_made;
uint16_t sms_draw_from = SMS_DRAW_FIRST;

void sms_draw_reset(void) {
    for (uint8_t i = 0; i < DRAW_SLOTS; i++) draw_shape[i] = 0;
    draw_made = 0;
}

void sms_draw(uint8_t cx, uint8_t cy, uint8_t ink, const uint8_t *shape) {
    static uint8_t cleared_seen;
    if (cleared_seen != cleared) {
        cleared_seen = cleared;
        sms_draw_reset();
    }
    uint16_t t = 0;
    if (ink) {
        uint8_t h = (uint8_t)((uint8_t)((uintptr_t)shape >> 3) ^ (uint8_t)((uintptr_t)shape >> 8) ^
                              (uint8_t)(ink * 37u)) & (DRAW_SLOTS - 1u);
        for (; draw_shape[h]; h = (uint8_t)((h + 1u) & (DRAW_SLOTS - 1u)))
            if (draw_shape[h] == shape && draw_ink[h] == ink) {
                t = sms_draw_from + draw_tile[h];
                goto found;
            }
        /* A free slot is left always, so that a search ends. */
        if (draw_made == DRAW_SLOTS - 1u || sms_draw_from + draw_made > SMS_DRAW_LAST) goto found;
        t = sms_draw_from + draw_made;
        draw_shape[h] = shape;
        draw_ink[h] = ink;
        draw_tile[h] = draw_made++;
        sms_tile_shape(t, shape, ink, SMS_BLACK);
    }
found:
    sms_cell(cx, cy, t);
}

void sms_draw_char(uint8_t cx, uint8_t cy, uint8_t ink, char c) { sms_draw(cx, cy, ink, sms_glyph(c)); }

/* ------------------------------------------------------------------------- */
/* The joypads and the time                                                  */
/* ------------------------------------------------------------------------- */

uint8_t sms_joypad(void) {
    uint8_t p;
    IN(P_PAD1, p);
    return (uint8_t)(~p & 0x3Fu);
}

/* The second's: up and down in bits 6 and 7 of the first port, the rest in the low four of the
 * second. */
uint8_t sms_joypad2(void) {
    uint8_t a, b;
    IN(P_PAD1, a);
    IN(P_PAD2, b);
    return (uint8_t)(~(a >> 6 | b << 2) & 0x3Fu);
}

volatile uint16_t sms_frames;

/* Reading the status tells the chip the interrupt is taken. */
[[x80::interrupt]] void sms_isr(void) {
    uint8_t s;
    IN(P_VDP_CTL, s);
    (void)s;
    sms_frames++;
    sms_on_frame();
}

void sms_wait_until(uint16_t until) {
    while ((int16_t)(uint16_t)(sms_frames - until) < 0) __asm__ volatile("HALT");
}

void sms_wait(uint16_t frames) { sms_wait_until((uint16_t)(sms_frames + frames)); }

/* ------------------------------------------------------------------------- */
/* The sound                                                                 */
/* ------------------------------------------------------------------------- */

void sms_tone(uint8_t ch, uint16_t n, uint8_t volume) {
    uint8_t c = (uint8_t)((ch & 3u) << 5);
    OUT(P_PSG, 0x80u | c | (n & 15u));
    OUT(P_PSG, n >> 4 & 0x3Fu);
    OUT(P_PSG, 0x90u | c | (uint8_t)(15u - (volume & 15u)));
}

void sms_noise(uint8_t mode, uint8_t volume) {
    OUT(P_PSG, 0xE0u | (mode & 7u));
    OUT(P_PSG, 0xF0u | (uint8_t)(15u - (volume & 15u)));
}

void sms_quiet(void) {
    OUT(P_PSG, 0x9F);
    OUT(P_PSG, 0xBF);
    OUT(P_PSG, 0xDF);
    OUT(P_PSG, 0xFF);
}

/* ------------------------------------------------------------------------- */
/* The console of <stdio.h>                                                  */
/* ------------------------------------------------------------------------- */

/* The font's characters are tiles 20h-5Fh, a cell's name its character: made at the first. */
static bool font_made;
static uint8_t con_x, con_y;

static void con_font(void) {
    if (font_made) return;
    font_made = true;
    for (uint8_t c = SP_FONT_FIRST; c <= SP_FONT_LAST; c++)
        sms_tile_shape(c, &sp_font8x8[(c - SP_FONT_FIRST) * 8u], SMS_WHITE, SMS_BLACK);
}

void clrscr(void) {
    con_font();
    sms_cls();
    con_x = con_y = 0;
}

void gotoxy(unsigned char x, unsigned char y) {
    con_x = x;
    con_y = y;
}

/* Past the last line, the screen a row up: the chip's scrolling a row further into the table, and
 * the row that comes in at the bottom -- the one that went out at the top -- cleared. */
static void con_newline(void) {
    con_x = 0;
    if (con_y < SMS_ROWS - 1) {
        con_y++;
        return;
    }
    for (uint8_t x = 0; x < SMS_COLS; x++) sms_cell(x, SMS_ROWS, 0);
    top = (uint8_t)(top + 1u == SMS_ROWS_ALL ? 0 : top + 1u);
    sms_vdp_reg(9, (uint8_t)(top * 8u));
}

int putchar(int c) {
    con_font();
    if (c == '\n') {
        con_newline();
    } else if (c == '\r') {
        con_x = 0;
    } else if (c == '\b') {
        if (con_x) con_x--;
    } else if ((unsigned char)c >= ' ') {
        /* A full line goes on to the next with the next character, not with a newline after it. */
        if (con_x >= SMS_COLS) con_newline();
        uint8_t k = (uint8_t)c;
        if (k >= 'a' && k <= 'z') k = (uint8_t)(k - 0x20);
        if (k > SP_FONT_LAST) k = ' ';
        sms_cell(con_x, con_y, k);
        con_x++;
    }
    return (unsigned char)c;
}

/* ------------------------------------------------------------------------- */
/* <conio.h>: the keys are the first joypad's                                */
/* ------------------------------------------------------------------------- */

void screensize(unsigned char *x, unsigned char *y) {
    *x = SMS_COLS;
    *y = SMS_ROWS;
}

/* The direction as the arrows, button 1 as Enter, button 2 as the space, the Pause button as the
 * escape -- that one once, when it was pressed. */
int con_inkey(void) {
    if (sms_paused) {
        sms_paused = 0;
        return CH_ESC;
    }
    uint8_t p = sms_joypad();
    if (p & SMS_UP) return CH_CURS_UP;
    if (p & SMS_DOWN) return CH_CURS_DOWN;
    if (p & SMS_LEFT) return CH_CURS_LEFT;
    if (p & SMS_RIGHT) return CH_CURS_RIGHT;
    if (p & SMS_BUTTON1) return CH_ENTER;
    if (p & SMS_BUTTON2) return ' ';
    return -1;
}

/* The key cgetc gave last, while it is still held; -1 once it is let go. kbhit does not count it
 * again, and cgetc gives the key kbhit saw, without waiting for it to be let go and pressed again. */
static int con_taken = -1;

/* The key held now that cgetc has not given yet, or -1. */
static int con_new(void) {
    int k = con_inkey();
    if (k < 0) con_taken = -1;
    return k == con_taken ? -1 : k;
}

unsigned char kbhit(void) { return sms_paused || con_new() >= 0; }

/* One press, one key: what is held is let go first. */
char cgetc(void) {
    int k;
    while ((k = con_new()) < 0) __asm__ volatile("HALT");
    con_taken = k;
    return (char)k;
}

int getchar(void) { return (unsigned char)cgetc(); }

/* About 1 kHz -- 3579545 / (32 * 112) -- for a tenth of a second. */
void beep(void) {
    sms_tone(0, 112, 15);
    sms_wait(6);
    sms_tone(0, 112, 0);
}
