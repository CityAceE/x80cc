/* msx.c -- the board support package for the MSX: see msx.h. Compiled with the program by
 * `x80cc --target=msx`. */

#include "conio.h"
#include "msx.h"
#include <stdbool.h>
#include <stdint.h>

/* IN and OUT, which C has no way to say. */
#define OUT(port, v) __asm__ volatile("OUT (%1),A" : : "a"((uint8_t)(v)), "n"(port) : "cc")

enum { P_VDP_DATA = 0x98, P_VDP_CTL = 0x99, P_PSG_REG = 0xA0, P_PSG_DATA = 0xA1 };

/* ------------------------------------------------------------------------- */
/* The video chip and the sound chip                                         */
/* ------------------------------------------------------------------------- */

void msx_vram_at(uint16_t vram) {
    __asm__ volatile("DI");
    OUT(P_VDP_CTL, (uint8_t)vram);
    OUT(P_VDP_CTL, (uint8_t)(vram >> 8 & 0x3Fu) | 0x40u);
    __asm__ volatile("EI");
}

[[gnu::noinline]] void msx_vram_put(uint8_t v) { OUT(P_VDP_DATA, v); }

void msx_vram_write(uint16_t vram, const void *src, uint16_t n) {
    const uint8_t *p = src;
    msx_vram_at(vram);
    for (; n; n--) OUT(P_VDP_DATA, *p++);
}

/* The register and its value with the interrupts off: the BIOS's interrupt plays its music through
 * the same two ports. */
void msx_psg(uint8_t reg, uint8_t v) {
    __asm__ volatile("DI");
    OUT(P_PSG_REG, reg);
    OUT(P_PSG_DATA, v);
    __asm__ volatile("EI");
}

void msx_tone(uint8_t ch, uint16_t n, uint8_t volume) {
    ch &= 3u;
    msx_psg((uint8_t)(2u * ch), (uint8_t)n);
    msx_psg((uint8_t)(2u * ch + 1u), (uint8_t)(n >> 8 & 15u));
    msx_psg((uint8_t)(8u + ch), volume & 15u);
    /* The mixer: this channel's tone on, its noise off; bits 6 and 7, the joystick ports'
     * directions, as the BIOS has them -- 6 in, 7 out. */
    __asm__ volatile("DI");
    OUT(P_PSG_REG, 7);
    uint8_t m;
    __asm__ volatile("IN A,(0A2H)" : "=a"(m) : : "cc");
    OUT(P_PSG_DATA, (uint8_t)(((m & (uint8_t)~(9u << ch)) | (8u << ch)) & 0x3Fu) | 0x80u);
    __asm__ volatile("EI");
}

void msx_quiet(void) {
    for (uint8_t ch = 0; ch < 3; ch++) msx_psg((uint8_t)(8u + ch), 0);
}

/* ------------------------------------------------------------------------- */
/* Graphics: SCREEN 2                                                        */
/* ------------------------------------------------------------------------- */

void msx_gfx(void) {
    MSX_FORCLR = MSX_WHITE;
    MSX_BAKCLR = MSX_BLACK;
    MSX_BDRCLR = MSX_BLACK;
    msx_inigrp();
    msx_chgclr();
    msx_gfx_cls();
}

void msx_gfx_cls(void) {
    msx_filvrm(0, 6144u, 0);
    msx_filvrm(0x2000u, 6144u, MSX_INK(MSX_BLACK, MSX_BLACK));
}

void msx_gfx_cell(uint8_t x, uint8_t y, const uint8_t *dots, const uint8_t *colors) {
    msx_vram_at(MSX_GFX_DOTS(x, y));
    for (uint8_t i = 0; i < 8; i++) msx_vram_put(dots[i]);
    msx_vram_at(MSX_GFX_COLORS(x, y));
    for (uint8_t i = 0; i < 8; i++) msx_vram_put(colors[i]);
}

void msx_gfx_glyph(uint8_t x, uint8_t y, uint8_t ink, const uint8_t *dots) {
    msx_vram_at(MSX_GFX_DOTS(x, y));
    for (uint8_t i = 0; i < 8; i++) msx_vram_put(dots[i]);
    msx_vram_at(MSX_GFX_COLORS(x, y));
    uint8_t c = MSX_INK(ink, MSX_BLACK);
    for (uint8_t i = 0; i < 8; i++) msx_vram_put(c);
}

void msx_gfx_char(uint8_t x, uint8_t y, uint8_t ink, char c) {
    msx_gfx_glyph(x, y, ink, MSX_FONT + (uint8_t)c * 8u);
}

/* ------------------------------------------------------------------------- */
/* The time                                                                  */
/* ------------------------------------------------------------------------- */

void msx_wait_until(uint16_t until) {
    while ((int16_t)(uint16_t)(MSX_JIFFY - until) < 0) __asm__ volatile("HALT");
}

void msx_wait(uint16_t frames) { msx_wait_until((uint16_t)(MSX_JIFFY + frames)); }

/* ------------------------------------------------------------------------- */
/* The console of <stdio.h>                                                  */
/* ------------------------------------------------------------------------- */

/* The BIOS moves the cursor down on LF and to the line's start on CR: a C newline is both. */
int putchar(int c) {
    if (c == '\n') msx_chput('\r');
    msx_chput((char)c);
    return (unsigned char)c;
}

/* ------------------------------------------------------------------------- */
/* <conio.h>                                                                 */
/* ------------------------------------------------------------------------- */

void clrscr(void) { msx_chput(0x0C); }

void gotoxy(unsigned char x, unsigned char y) {
    MSX_CSRX = (uint8_t)(x + 1u);
    MSX_CSRY = (uint8_t)(y + 1u);
}

void screensize(unsigned char *x, unsigned char *y) {
    *x = MSX_LINL40;
    *y = MSX_ROWS;
}

/* The matrix, rows 0 to 8, eight keys each from bit 0: the codes <conio.h> gives them, as on the
 * international keyboard; 0 for the keys that type nothing (the shifts, STOP, SELECT, INS). F1..F5
 * are 81h..85h, F6..F10 with SHIFT. */
static const uint8_t keymap[9][8] = {
    {'0', '1', '2', '3', '4', '5', '6', '7'},
    {'8', '9', '-', '=', '\\', '[', ']', ';'},
    {'\'', '`', ',', '.', '/', 0, 'A', 'B'},
    {'C', 'D', 'E', 'F', 'G', 'H', 'I', 'J'},
    {'K', 'L', 'M', 'N', 'O', 'P', 'Q', 'R'},
    {'S', 'T', 'U', 'V', 'W', 'X', 'Y', 'Z'},
    {0, 0, 0, 0, 0, 0x81, 0x82, 0x83},
    {0x84, 0x85, CH_ESC, '\t', 0, CH_DEL, 0, CH_ENTER},
    {' ', CH_HOME, 0, CH_DEL, CH_CURS_LEFT, CH_CURS_UP, CH_CURS_DOWN, CH_CURS_RIGHT},
};

/* The first key of the matrix that is down and types something; with SHIFT down, a letter small and
 * a function key five on. */
int con_inkey(void) {
    for (uint8_t row = 0; row < 9; row++) {
        uint8_t down = (uint8_t)~msx_snsmat(row);
        if (!down) continue;
        for (uint8_t bit = 0; bit < 8; bit++, down >>= 1) {
            uint8_t k;
            if (!(down & 1) || !(k = keymap[row][bit])) continue;
            if (!(msx_snsmat(6) & 1)) {
                if (k >= 'A' && k <= 'Z') k |= 0x20;
                else if (k >= 0x81 && k <= 0x85) k = (uint8_t)(k + 5u);
            }
            return k;
        }
    }
    return -1;
}

unsigned char kbhit(void) { return con_inkey() >= 0; }

/* What CHGET gives, as <conio.h> has it: RETURN '\n', the arrows and HOME its codes, BS and DEL the
 * rubout, the letters' case turned round -- the capitals plain, the small ones with SHIFT, as on
 * the other machines; SELECT and INS, which have codes of the arrows, nothing. */
static int con_code(uint8_t k) {
    switch (k) {
        case 0x0D: return CH_ENTER;
        case 0x1C: return CH_CURS_RIGHT;
        case 0x1D: return CH_CURS_LEFT;
        case 0x1E: return CH_CURS_UP;
        case 0x1F: return CH_CURS_DOWN;
        case 0x0B: return CH_HOME;
        case 0x08: return CH_DEL;
        case 0x12:
        case 0x18: return -1;
    }
    if ((k >= 'a' && k <= 'z') || (k >= 'A' && k <= 'Z')) return k ^ 0x20;
    return k;
}

char cgetc(void) {
    int k;
    while ((k = con_code((uint8_t)msx_chget())) < 0) {}
    return (char)k;
}

/* stdin is the keyboard, a line at a time, as a terminal gives it: what is typed is shown, the
 * rubout takes the last character back, and the line is handed over, its '\n' included, when
 * RETURN is pressed. */
static char con_line[MSX_COLS];
static uint8_t con_line_len, con_line_pos;

int getchar(void) {
    if (con_line_pos == con_line_len) {
        con_line_len = con_line_pos = 0;
        for (;;) {
            char k = cgetc();
            if (k == '\n') {
                putchar('\n');
                con_line[con_line_len++] = '\n';
                break;
            }
            if (k == CH_DEL || k == CH_CURS_LEFT) {
                if (con_line_len) {
                    con_line_len--;
                    putchar('\b');
                    putchar(' ');
                    putchar('\b');
                }
                continue;
            }
            if ((unsigned char)k >= ' ' && (unsigned char)k < 0x7F && con_line_len < sizeof con_line - 1) {
                con_line[con_line_len++] = k;
                putchar(k);
            }
        }
    }
    return (unsigned char)con_line[con_line_pos++];
}

void beep(void) { msx_beep(); }
