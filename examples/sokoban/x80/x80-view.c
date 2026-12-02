/* x80-view.c -- view.h for the machines x80cc builds for: the game in pictures of 16 by 16 dots.
 *
 * The pictures are drawn here once, in sixteen colours (RGBI), after the original's tiles of 32 by
 * 32 (tiles/), and each machine makes its own of them as the program starts: the Вектор in its
 * sixteen colours, the Корвет in eight, the Специалист a colour for each eight dots of a row, the
 * ZX Spectrum two for each cell of 8 by 8, the ПК8000 two for each eight dots of a row, the Львов and
 * the Океан four for the whole screen. The Радио-86РК and its kin, CP/M and x80run draw a cell as two
 * characters.
 *
 * A level of up to 20 by 16 cells is wider than 16 of them, what a screen of 256 dots holds: the
 * screen shows a window of it, which moves when the worker comes near its edge. What each cell of
 * the window shows is kept, and a move draws only the cells that changed. The status line above
 * says the level and the keys: the arrows, R to start the level again, S to skip it, Q to stop.
 *
 * Each machine's section gives SCREEN_COLS and SCREEN_ROWS (the screen in characters), CELL_W and
 * CELL_H (a cell of the level in characters), and:
 *
 *   m_init()                  the machine set up, its pictures made from art[]
 *   m_cls()                   the screen cleared
 *   m_tile(cx, cy, t)         picture t with its top left at character (cx, cy)
 *   m_text(cx, cy, c, s)      string s at character (cx, cy) in colour c (RGBI)
 *   m_key()                   the next key pressed, as <conio.h>'s cgetc gives it
 *   m_sleep(s)                s seconds
 */
#include "world.h" /* before view.h, whose prototypes name struct world */
#include "view.h"

#include <stdbool.h>
#include <stdint.h>

/* ------------------------------------------------------------------------- */
/* The pictures                                                              */
/* ------------------------------------------------------------------------- */

/* RGBI: bit 3 bright, 2 red, 1 green, 0 blue; 6 is brown, 7 light grey, 8 dark grey. A letter for
 * each in the pictures below. */
enum {
    C_BLACK, C_BLUE, C_GREEN, C_CYAN, C_RED, C_MAGENTA, C_BROWN, C_GREY,
    C_DGREY, C_LBLUE, C_LGREEN, C_LCYAN, C_LRED, C_LMAGENTA, C_YELLOW, C_WHITE
};

static uint8_t colour_of(char c) {
    switch (c) {
        case 'b': return C_BLUE;
        case 'g': return C_GREEN;
        case 'c': return C_CYAN;
        case 'r': return C_RED;
        case 'm': return C_MAGENTA;
        case 'y': return C_BROWN;
        case 'w': return C_GREY;
        case 'K': return C_DGREY;
        case 'B': return C_LBLUE;
        case 'G': return C_LGREEN;
        case 'C': return C_LCYAN;
        case 'R': return C_LRED;
        case 'M': return C_LMAGENTA;
        case 'Y': return C_YELLOW;
        case 'W': return C_WHITE;
        default: return C_BLACK;
    }
}

/* In the order of view.h's VIEW_TILE_*. The floor is black: the window around a small level is
 * the same floor. */
static const char art[VIEW_TILE_MAX][16][17] = {
    /* VIEW_TILE_BOX: a crate, its boards brown, the frame and the cross yellow */
    {"YYYYYYYYYYYYYYYK",
     "YyyyyyyyyyyyyyyK",
     "YyYyyyyyyyyyyYyK",
     "YyyYyyyyyyyyYyyK",
     "YyyyYyyyyyyYyyyK",
     "YyyyyYyyyyYyyyyK",
     "YyyyyyYyyYyyyyyK",
     "YyyyyyyYYyyyyyyK",
     "YyyyyyyYYyyyyyyK",
     "YyyyyyYyyYyyyyyK",
     "YyyyyYyyyyYyyyyK",
     "YyyyYyyyyyyYyyyK",
     "YyyYyyyyyyyyYyyK",
     "YyYyyyyyyyyyyYyK",
     "YyyyyyyyyyyyyyyK",
     "KKKKKKKKKKKKKKKK"},
    /* VIEW_TILE_BOX_DOCKED: the crate in its place, green */
    {"GGGGGGGGGGGGGGGK",
     "GggggggggggggggK",
     "GgGgggggggggggGK",
     "GggGggggggggGggK",
     "GgggGggggggGgggK",
     "GggggGggggGggggK",
     "GgggggGggGgggggK",
     "GggggggGGggggggK",
     "GggggggGGggggggK",
     "GgggggGggGgggggK",
     "GggggGggggGggggK",
     "GgggGggggggGgggK",
     "GggGggggggggGggK",
     "GgGggggggggggGgK",
     "GggggggggggggggK",
     "KKKKKKKKKKKKKKKK"},
    /* VIEW_TILE_DOCK: where a crate goes, a red disc */
    {"................",
     "................",
     "................",
     "................",
     "................",
     "......RRRR......",
     ".....RRRRRR.....",
     ".....RRWRRR.....",
     ".....RRRRRR.....",
     ".....RRRRRR.....",
     "......RRRR......",
     "................",
     "................",
     "................",
     "................",
     "................"},
    /* VIEW_TILE_FLOOR */
    {"................", "................", "................", "................",
     "................", "................", "................", "................",
     "................", "................", "................", "................",
     "................", "................", "................", "................"},
    /* VIEW_TILE_WALL: stones, grey */
    {"WWWWWWW.WWWWWWW.",
     "WwwwwwK.WwwwwwK.",
     "wwwwwwK.wwwwwwK.",
     "KKKKKKK.KKKKKKK.",
     "................",
     "WWW.WWWWWWW.WWWW",
     "WwK.WwwwwwK.Wwww",
     "wwK.wwwwwwK.wwww",
     "KKK.KKKKKKK.KKKK",
     "................",
     "WWWWWWW.WWWWWWW.",
     "WwwwwwK.WwwwwwK.",
     "wwwwwwK.wwwwwwK.",
     "KKKKKKK.KKKKKKK.",
     "................",
     "WWW.WWWWWWW.WWWW"},
    /* VIEW_TILE_WORKER: black hair, a white shirt, blue trousers, brown boots */
    {"......KKKK......",
     ".....KKKKKK.....",
     ".....KYYYYK.....",
     ".....YKYYKY.....",
     ".....YYYYYY.....",
     "......YrrY......",
     "....WWWWWWWW....",
     "...WWWWWWWWWW...",
     "...WW.WWWW.WW...",
     "...YY.WWWW.YY...",
     "......BBBB......",
     ".....BBBBBB.....",
     ".....BB..BB.....",
     ".....BB..BB.....",
     ".....BB..BB.....",
     "....yyy..yyy...."},
};

/* The colour of dot (x, y) of picture t. */
static uint8_t px(uint8_t t, uint8_t x, uint8_t y) { return colour_of(art[t][y][x]); }

/* The eight colours, RGB in bits 2-0, of the sixteen: bright as plain, brown as red -- so that a
 * crate is yellow on red -- the greys white and black. */
static const uint8_t rgb_of[16] = {0, 1, 2, 3, 4, 5, 4, 7, 0, 1, 2, 3, 4, 5, 6, 7};

/* ========================================================================= */
/* The machines                                                              */
/* ========================================================================= */

#if defined(X80_TARGET_VECTOR)
/* ------------------------------------------------------------------------- */
/* Вектор-06Ц: sixteen colours, the four planes of each cell of 8 by 8       */
/* ------------------------------------------------------------------------- */
#include <conio.h>
#include <vector06c.h>

#define SCREEN_COLS 32
#define SCREEN_ROWS 32
#define CELL_W 2
#define CELL_H 2

/* The sixteen as BBGGGRRR. */
static const uint8_t palette[16] = {0x00, 0x80, 0x28, 0xA8, 0x05, 0x85, 0x15, 0xAD,
                                    0x52, 0xD2, 0x7A, 0xFA, 0x57, 0xD7, 0x7F, 0xFF};

/* A picture as four tiles of vc_tile: each its four planes' eight rows, the bottom row first. */
static uint8_t tiles[VIEW_TILE_MAX][4][32];

/* A row of a picture at a time: its sixteen colours shifted up to bit 7, and for each half and each
 * plane the byte made of the top bits of the half's eight, each shifted off as it is taken -- the
 * plane of bit 3 first. Each byte is made in a register and written once. */
static void m_init(void) {
    vc_init(palette);
    for (uint8_t t = 0; t < VIEW_TILE_MAX; t++)
        for (uint8_t y = 0; y < 16; y++) {
            uint8_t c[16];
            for (uint8_t x = 0; x < 16; x++) c[x] = (uint8_t)(px(t, x, y) << 4);
            for (uint8_t h = 0; h < 2; h++) {
                uint8_t *d = &tiles[t][(y >> 3) * 2 + h][7 - (y & 7)];
                uint8_t *s = c + h * 8;
                for (uint8_t p = 0; p < 4; p++) {
                    uint8_t b = 0;
                    for (uint8_t x = 0; x < 8; x++) {
                        b = (uint8_t)(b << 1 | s[x] >> 7);
                        s[x] = (uint8_t)(s[x] << 1);
                    }
                    d[p * 8] = b;
                }
            }
        }
}

static void m_cls(void) { vc_cls(); }

static void m_tile(uint8_t cx, uint8_t cy, uint8_t t) {
    vc_tile(cx, cy, tiles[t][0]);
    vc_tile((uint8_t)(cx + 1), cy, tiles[t][1]);
    vc_tile(cx, (uint8_t)(cy + 1), tiles[t][2]);
    vc_tile((uint8_t)(cx + 1), (uint8_t)(cy + 1), tiles[t][3]);
}

static void m_text(uint8_t cx, uint8_t cy, uint8_t c, const char *s) {
    while (*s) vc_char(cx++, cy, c, *s++);
}

static char m_key(void) { return cgetc(); }
static void m_sleep(unsigned s) { vc_wait((uint16_t)(50u * s)); }

#elif defined(X80_TARGET_KORVET)
/* ------------------------------------------------------------------------- */
/* Корвет: eight colours of the palette, dots narrow: a picture 32 dots wide */
/* ------------------------------------------------------------------------- */
#include <conio.h>
#include <korvet.h>

/* The text in cells of 16 by 8 dots (kv_char), 32 across and 32 down. */
#define SCREEN_COLS 32
#define SCREEN_ROWS 32
#define CELL_W 2
#define CELL_H 2

/* The eight colours of the graphics, from the sixteen: black, white, grey, yellow, brown, red,
 * blue, green; and which of them each of the sixteen is drawn in. */
static const uint8_t kv_colour[8] = {C_BLACK, C_WHITE, C_GREY, C_YELLOW, C_BROWN, C_LRED, C_LBLUE, C_LGREEN};
static const uint8_t kv_index[16] = {0, 6, 7, 6, 5, 5, 4, 2, 0, 6, 7, 6, 5, 5, 3, 1};

static uint8_t dots[VIEW_TILE_MAX][16][16];

static void m_init(void) {
    for (uint8_t i = 0; i < 8; i++) kv_palette(i, kv_colour[i]);
    kv_frames_start();
    for (uint8_t t = 0; t < VIEW_TILE_MAX; t++)
        for (uint8_t y = 0; y < 16; y++)
            for (uint8_t x = 0; x < 16; x++) dots[t][y][x] = kv_index[px(t, x, y)];
}

static void m_cls(void) { kv_gfx_cls(KV_BLACK); }

/* Each byte of the screen four dots of the picture, two dots each: cleared, then for each colour
 * it has, its dots written in it (korvet.h: the colour register). */
static void m_tile(uint8_t cx, uint8_t cy, uint8_t t) {
    kv_gfx_on();
    for (uint8_t y = 0; y < 16; y++) {
        volatile unsigned char *p = &KV_GFX(cx * 2u, cy * 8u + y);
        const uint8_t *row = dots[t][y];
        for (uint8_t b = 0; b < 4; b++, row += 4) {
            KV_COLOR_REG = KV_PAINT(0);
            *p = 0xFF;
            uint8_t done = 1; /* black, a bit for each colour written */
            for (uint8_t k = 0; k < 4; k++) {
                uint8_t c = row[k];
                if (done & (1u << c)) continue;
                done |= (uint8_t)(1u << c);
                uint8_t mask = 0;
                for (uint8_t j = 0; j < 4; j++)
                    if (row[j] == c) mask |= (uint8_t)(0xC0u >> (2 * j));
                KV_COLOR_REG = KV_PAINT(c);
                *p = mask;
            }
            p++;
        }
    }
    kv_gfx_off();
}

static void m_text(uint8_t cx, uint8_t cy, uint8_t c, const char *s) {
    while (*s) kv_char(cx++, cy, kv_index[c], *s++);
}

static char m_key(void) { return cgetc(); }
static void m_sleep(unsigned s) { kv_wait((uint16_t)(50u * s)); }

#elif defined(X80_TARGET_OKEAN) || defined(X80_TARGET_LVIV)
/* ------------------------------------------------------------------------- */
/* Океан-240, Львов: four colours for the whole screen                       */
/* ------------------------------------------------------------------------- */
#include <conio.h>
#ifdef X80_TARGET_OKEAN
#include <okean.h>
#else
#include <lviv.h>
#endif

/* The code each of the sixteen is drawn in, chosen rather than the nearest: four colours have no
 * room for a crate's two, so its boards are black and its frame and cross the crate's colour, the
 * one in its place another; the stones of the wall a third. The Океан's palette 3 is black, green,
 * yellow and white: the crate yellow, in its place green, the wall white, the place for a crate
 * yellow. The Lviv's has black, blue, green and yellow: the wall blue. */
#ifdef X80_TARGET_OKEAN
static const uint8_t code_of[16] = {0, 1, 1, 3, 2, 2, 0, 3, 0, 1, 1, 3, 2, 2, 2, 3};
#else
static const uint8_t code_of[16] = {0, 1, 2, 1, 3, 1, 0, 1, 0, 1, 2, 1, 3, 1, 3, 1};
#endif

#define SCREEN_COLS 32
#define SCREEN_ROWS 32
#define CELL_W 2
#define CELL_H 2

/* A picture as four cells of 8 by 8, each of eight rows of two bytes; each dot the code of its
 * colour among the screen's four. The Lviv's cell is read with the screen open, above 8000h,
 * where the objects that start as zeros are (lviv.h). */
static uint8_t cells[VIEW_TILE_MAX][4][16];

static void m_init(void) {
#ifdef X80_TARGET_OKEAN
    ok_palette(OK_PAL_GYW); /* black, green, yellow, white */
#else
    lv_init(LV_PAL_BGY); /* black, blue, green, yellow */
#endif
    for (uint8_t t = 0; t < VIEW_TILE_MAX; t++)
        for (uint8_t q = 0; q < 4; q++)
            for (uint8_t r = 0; r < 8; r++) {
                uint8_t a = 0, b = 0;
                for (uint8_t x = 0; x < 8; x++) {
                    uint8_t code = code_of[px(t, (uint8_t)((q & 1) * 8 + x), (uint8_t)((q >> 1) * 8 + r))];
#ifdef X80_TARGET_OKEAN
                    /* the first plane's byte and the second's, bit 0 the left dot */
                    if (code & 1) a |= (uint8_t)(1u << x);
                    if (code & 2) b |= (uint8_t)(1u << x);
#else
                    /* four dots a byte, the left one bit 3, code 2 in the high half */
                    uint8_t bit = (uint8_t)(8u >> (x & 3));
                    uint8_t v = (uint8_t)(((code & 2) ? bit << 4 : 0) | ((code & 1) ? bit : 0));
                    if (x < 4) a |= v;
                    else b |= v;
#endif
                }
                cells[t][q][2 * r] = a;
                cells[t][q][2 * r + 1] = b;
            }
}

#ifdef X80_TARGET_OKEAN
#define CELL(cx, cy, src) ok_cell(cx, cy, src)
static void m_cls(void) { ok_cls(); }
static void m_text(uint8_t cx, uint8_t cy, uint8_t c, const char *s) {
    while (*s) ok_char(cx++, cy, code_of[c], *s++);
}
static void m_sleep(unsigned s) { ok_wait((uint16_t)(50u * s)); }
#else
#define CELL(cx, cy, src) lv_cell(cx, cy, src)
static void m_cls(void) { lv_cls(); }
static void m_text(uint8_t cx, uint8_t cy, uint8_t c, const char *s) {
    while (*s) lv_char(cx++, cy, code_of[c], *s++);
}
/* No clock: a delay. */
static void m_sleep(unsigned s) {
    while (s--)
        for (unsigned i = 0; i < 40000u; i++) __asm__ volatile("");
}
#endif

static void m_tile(uint8_t cx, uint8_t cy, uint8_t t) {
    CELL(cx, cy, cells[t][0]);
    CELL((uint8_t)(cx + 1), cy, cells[t][1]);
    CELL(cx, (uint8_t)(cy + 1), cells[t][2]);
    CELL((uint8_t)(cx + 1), (uint8_t)(cy + 1), cells[t][3]);
}

static char m_key(void) { return cgetc(); }

#elif defined(X80_TARGET_ZX) || defined(X80_TARGET_ZX128)
/* ------------------------------------------------------------------------- */
/* ZX Spectrum: two colours for each cell of 8 by 8                          */
/* ------------------------------------------------------------------------- */
#include <conio.h>
#include <zx.h>

#define SCREEN_COLS 32
#define SCREEN_ROWS 24
#define CELL_W 2
#define CELL_H 2

/* A picture as four cells: the dots of each, after a byte zx_tile skips, and its attribute -- the
 * colour most of its dots have as the ink, the next as the paper, bright. Black counts a quarter
 * for the paper: the crate's corner below on the right, more of its dots the black edge than the
 * yellow frame, lost its yellow and stood out from the other three; no other picture's colours
 * change. On black paper every other colour of two dots or more is drawn in the ink: the worker's
 * face and hands, yellow under a white shirt, were the paper's black and his head was not there.
 * A dot alone stays black -- the light on the dock's disc. */
static uint8_t rows[VIEW_TILE_MAX][4][16], attrs[VIEW_TILE_MAX][4];

static void m_init(void) {
    zx_cls();
    for (uint8_t t = 0; t < VIEW_TILE_MAX; t++)
        for (uint8_t q = 0; q < 4; q++) {
            uint8_t count[8] = {0}, ink = 0, paper = 0, n_ink = 0, n_paper = 0;
            for (uint8_t r = 0; r < 8; r++)
                for (uint8_t x = 0; x < 8; x++)
                    count[rgb_of[px(t, (uint8_t)((q & 1) * 8 + x), (uint8_t)((q >> 1) * 8 + r))]]++;
            for (uint8_t c = 1; c < 8; c++)
                if (count[c] > n_ink) ink = c, n_ink = count[c];
            count[0] >>= 2;
            for (uint8_t c = 0; c < 8; c++)
                if (c != ink && count[c] > n_paper) paper = c, n_paper = count[c];
            for (uint8_t r = 0; r < 8; r++) {
                uint8_t d = 0;
                for (uint8_t x = 0; x < 8; x++) {
                    uint8_t v = rgb_of[px(t, (uint8_t)((q & 1) * 8 + x), (uint8_t)((q >> 1) * 8 + r))];
                    if (v == ink || (!paper && v && count[v] >= 2)) d |= (uint8_t)(0x80u >> x);
                }
                rows[t][q][2 * r + 1] = d;
            }
            attrs[t][q] = (uint8_t)(zx_ink(ink) | zx_ink(paper) << 3 | ZX_BRIGHT);
        }
}

static void m_cls(void) { zx_cls(); }

static void m_tile(uint8_t cx, uint8_t cy, uint8_t t) {
    zx_tile(cx, cy, rows[t][0], attrs[t][0]);
    zx_tile((uint8_t)(cx + 1), cy, rows[t][1], attrs[t][1]);
    zx_tile(cx, (uint8_t)(cy + 1), rows[t][2], attrs[t][2]);
    zx_tile((uint8_t)(cx + 1), (uint8_t)(cy + 1), rows[t][3], attrs[t][3]);
}

static void m_text(uint8_t cx, uint8_t cy, uint8_t c, const char *s) {
    while (*s) zx_char(cx++, cy, (uint8_t)(zx_ink(rgb_of[c]) | ZX_BRIGHT), *s++);
}

static char m_key(void) { return cgetc(); }
static void m_sleep(unsigned s) {
    while (s--) zx_wait(50);
}

#elif defined(X80_TARGET_PK8000)
/* ------------------------------------------------------------------------- */
/* ПК8000: two colours of sixteen for each eight dots of a row               */
/* ------------------------------------------------------------------------- */
#include <conio.h>
#include <pk8000.h>

#define SCREEN_COLS 32
#define SCREEN_ROWS 24
#define CELL_W 2
#define CELL_H 2

/* RGBI in the machine's sixteen: black, then dark and bright of green 2/3, blue 4/5, cyan 6/7, red
 * 8/9, yellow 10/11, magenta 12/13, grey and white 14/15. */
static const uint8_t pk_of_rgbi[16] = {0, 4, 2, 6, 8, 12, 10, 14, 14, 5, 3, 7, 9, 13, 11, 15};

/* A picture as four cells, each eight rows of dots and their colour bytes: the colour most of the
 * row's dots have, the dots', and the next, the background's. */
static uint8_t dots[VIEW_TILE_MAX][4][8], cols[VIEW_TILE_MAX][4][8];

static void m_init(void) {
    pk_gfx();
    pk_frames_start();
    for (uint8_t t = 0; t < VIEW_TILE_MAX; t++)
        for (uint8_t q = 0; q < 4; q++)
            for (uint8_t r = 0; r < 8; r++) {
                uint8_t c8[8], fg = 0, bg = 0, nfg = 0, nbg = 0;
                for (uint8_t x = 0; x < 8; x++)
                    c8[x] = pk_of_rgbi[px(t, (uint8_t)((q & 1) * 8 + x), (uint8_t)((q >> 1) * 8 + r))];
                /* the commonest colour but black the dots', the commonest other the background's */
                for (uint8_t i = 0; i < 8; i++) {
                    uint8_t n = 0;
                    for (uint8_t j = 0; j < 8; j++) n += c8[j] == c8[i];
                    if (c8[i] && n > nfg) fg = c8[i], nfg = n;
                }
                for (uint8_t i = 0; i < 8; i++) {
                    uint8_t n = 0;
                    for (uint8_t j = 0; j < 8; j++) n += c8[j] == c8[i];
                    if (c8[i] != fg && n > nbg) bg = c8[i], nbg = n;
                }
                uint8_t d = 0;
                for (uint8_t x = 0; x < 8; x++)
                    if (c8[x] == fg) d |= (uint8_t)(0x80u >> x);
                dots[t][q][r] = d;
                cols[t][q][r] = (uint8_t)(bg << 4 | fg);
            }
}

static void m_cls(void) { pk_gfx_cls(); }

static void m_tile(uint8_t cx, uint8_t cy, uint8_t t) {
    pk_gfx_cell(cx, cy, dots[t][0], cols[t][0]);
    pk_gfx_cell((uint8_t)(cx + 1), cy, dots[t][1], cols[t][1]);
    pk_gfx_cell(cx, (uint8_t)(cy + 1), dots[t][2], cols[t][2]);
    pk_gfx_cell((uint8_t)(cx + 1), (uint8_t)(cy + 1), dots[t][3], cols[t][3]);
}

static void m_text(uint8_t cx, uint8_t cy, uint8_t c, const char *s) {
    while (*s) pk_gfx_char(cx++, cy, pk_of_rgbi[c | 8], *s++);
}

static char m_key(void) { return cgetc(); }
static void m_sleep(unsigned s) { pk_wait((uint16_t)(50u * s)); }

#elif defined(X80_TARGET_MSX)
/* ------------------------------------------------------------------------- */
/* MSX: SCREEN 2, two colours of fifteen for each eight dots of a row        */
/* ------------------------------------------------------------------------- */
#include <conio.h>
#include <msx.h>

#define SCREEN_COLS 32
#define SCREEN_ROWS 24
#define CELL_W 2
#define CELL_H 2

/* RGBI as the video chip's colours: the dark ones and the bright, brown as dark red -- its dark
 * yellow is hardly told from the yellow of a crate's frame -- the greys its grey. */
static const uint8_t msx_of_rgbi[16] = {
    MSX_BLACK, MSX_DARK_BLUE, MSX_DARK_GREEN, MSX_CYAN, MSX_DARK_RED, MSX_MAGENTA, MSX_DARK_RED, MSX_GREY,
    MSX_GREY, MSX_LIGHT_BLUE, MSX_LIGHT_GREEN, MSX_CYAN, MSX_LIGHT_RED, MSX_MAGENTA, MSX_LIGHT_YELLOW, MSX_WHITE,
};

/* A picture as four cells, each eight rows of dots and their colour bytes, as on the ПК8000: the
 * colour most of the row's dots have, the dots', and the next, the background's. */
static uint8_t dots[VIEW_TILE_MAX][4][8], cols[VIEW_TILE_MAX][4][8];

static void m_init(void) {
    msx_gfx();
    for (uint8_t t = 0; t < VIEW_TILE_MAX; t++)
        for (uint8_t q = 0; q < 4; q++)
            for (uint8_t r = 0; r < 8; r++) {
                uint8_t c8[8], fg = MSX_BLACK, bg = MSX_BLACK, nfg = 0, nbg = 0;
                for (uint8_t x = 0; x < 8; x++)
                    c8[x] = msx_of_rgbi[px(t, (uint8_t)((q & 1) * 8 + x), (uint8_t)((q >> 1) * 8 + r))];
                for (uint8_t i = 0; i < 8; i++) {
                    uint8_t n = 0;
                    for (uint8_t j = 0; j < 8; j++) n += c8[j] == c8[i];
                    if (c8[i] != MSX_BLACK && n > nfg) fg = c8[i], nfg = n;
                }
                for (uint8_t i = 0; i < 8; i++) {
                    uint8_t n = 0;
                    for (uint8_t j = 0; j < 8; j++) n += c8[j] == c8[i];
                    if (c8[i] != fg && n > nbg) bg = c8[i], nbg = n;
                }
                uint8_t d = 0;
                for (uint8_t x = 0; x < 8; x++)
                    if (c8[x] == fg) d |= (uint8_t)(0x80u >> x);
                dots[t][q][r] = d;
                cols[t][q][r] = MSX_INK(fg, bg);
            }
}

static void m_cls(void) { msx_gfx_cls(); }

static void m_tile(uint8_t cx, uint8_t cy, uint8_t t) {
    msx_gfx_cell(cx, cy, dots[t][0], cols[t][0]);
    msx_gfx_cell((uint8_t)(cx + 1), cy, dots[t][1], cols[t][1]);
    msx_gfx_cell(cx, (uint8_t)(cy + 1), dots[t][2], cols[t][2]);
    msx_gfx_cell((uint8_t)(cx + 1), (uint8_t)(cy + 1), dots[t][3], cols[t][3]);
}

static void m_text(uint8_t cx, uint8_t cy, uint8_t c, const char *s) {
    while (*s) msx_gfx_char(cx++, cy, msx_of_rgbi[c | 8], *s++);
}

static char m_key(void) { return cgetc(); }
static void m_sleep(unsigned s) { msx_wait((uint16_t)(50u * s)); }

#elif defined(X80_TARGET_SMS)
/* ------------------------------------------------------------------------- */
/* Master System: tiles of sixteen colours, the palette the pictures' RGBI   */
/* ------------------------------------------------------------------------- */
#include <conio.h>
#include <sms.h>

#define SCREEN_COLS 32
#define SCREEN_ROWS 24
#define CELL_W 2
#define CELL_H 2
#define KEYS_TEXT "1-AGAIN 2-SKIP P-QUIT"

/* Picture t is tiles TILES + 4t .. 4t + 3, its four quarters, made once with each dot's own colour:
 * the palette is RGBI, a dark colour's channels 2, a bright one's 3 and the others 1, grey 1,
 * brown red 2 and green 1. The text is sms_draw's, from the tiles after them. */
#define TILES 0x60u

static void m_init(void) {
    for (uint8_t c = 0; c < 16; c++) {
        uint8_t on = c & 8 ? 3 : 2, off = c & 8 ? 1 : 0;
        uint8_t r = c & 4 ? on : off, g = c & 2 ? on : off, b = c & 1 ? on : off;
        if (c == C_BROWN) g = 1;
        sms_color(c, SMS_RGB(r, g, b));
    }
    for (uint8_t t = 0; t < VIEW_TILE_MAX; t++)
        for (uint8_t q = 0; q < 4; q++) {
            uint8_t tile[32], *p = tile;
            for (uint8_t r = 0; r < 8; r++) {
                uint8_t c8[8];
                for (uint8_t x = 0; x < 8; x++) c8[x] = px(t, (uint8_t)((q & 1) * 8 + x), (uint8_t)((q >> 1) * 8 + r));
                for (uint8_t plane = 1; plane < 16; plane <<= 1) {
                    uint8_t b = 0;
                    for (uint8_t x = 0; x < 8; x++)
                        if (c8[x] & plane) b |= (uint8_t)(0x80u >> x);
                    *p++ = b;
                }
            }
            sms_tile((uint16_t)(TILES + t * 4u + q), tile);
        }
    sms_draw_from = TILES + 4u * VIEW_TILE_MAX;
}

static void m_cls(void) { sms_cls(); }

static void m_tile(uint8_t cx, uint8_t cy, uint8_t t) {
    uint16_t n = TILES + t * 4u;
    sms_cell(cx, cy, n);
    sms_cell((uint8_t)(cx + 1), cy, (uint16_t)(n + 1));
    sms_cell(cx, (uint8_t)(cy + 1), (uint16_t)(n + 2));
    sms_cell((uint8_t)(cx + 1), (uint8_t)(cy + 1), (uint16_t)(n + 3));
}

static void m_text(uint8_t cx, uint8_t cy, uint8_t c, const char *s) {
    while (*s) sms_draw_char(cx++, cy, c, *s++);
}

/* The joypad's keys as <conio.h> gives them (sms.h): the D-pad the arrows, button 1 Enter, button
 * 2 the space, Pause the escape -- the level again, skipped, the game over. */
static char m_key(void) {
    char k = cgetc();
    return k == '\n' ? 'R' : k == ' ' ? 'S' : k == 0x1B ? 'Q' : k;
}
static void m_sleep(unsigned s) { sms_wait((uint16_t)(50u * s)); }

#elif defined(X80_TARGET_SPECIALIST)
/* ------------------------------------------------------------------------- */
/* Специалист: a colour for each eight dots of a row, on black               */
/* ------------------------------------------------------------------------- */
#include <conio.h>
#include <specialist.h>
#include <stdlib.h>

#define SCREEN_COLS 48
#define SCREEN_ROWS 32
#define CELL_W 2
#define CELL_H 2

#ifdef SOKOBAN_SP_5COLOURS
/* The five-colour module of the machine as the magazine had it: white, red, green and blue on
 * black, by bits 7 and 6 of port C alone (01 red, 10 green, 11 blue). The eight-colour module's
 * codes have bit 4 too, which on that machine is the signal that switches its memory to the
 * mirror: a colour written would reset it. Of the eight, cyan is drawn blue, magenta red, yellow
 * white (a crate: red boards, a white frame); a byte with no dots is left white, bit 4 clear. */
static const uint8_t sp_group[8] = {0, 1, 2, 1, 3, 3, 4, 4};
#define SP_GROUP(c) sp_group[c]
static const uint8_t sp_code[8] = {0x00, 0xC0, 0x80, 0x40, 0x00};
#else
/* The eight-colour module's codes of the eight (RG0B: a machine whose memory switch is not on bit
 * 4 of port C any more). */
#define SP_GROUP(c) (c)
static const uint8_t sp_code[8] = {SP_BLACK, SP_BLUE, SP_GREEN, SP_CYAN, SP_RED, SP_MAGENTA, SP_YELLOW, SP_WHITE};
#endif

/* A picture as its two columns of bytes, sixteen rows each, and their colours: of a byte's eight
 * dots, those of the colour most of them have but black. */
static uint8_t dots[VIEW_TILE_MAX][2][16], cols[VIEW_TILE_MAX][2][16];

/* Q, and the end of the game: to the monitor, C800h -- x80cc 0.5.0 ended a program of this machine
 * with a HALT, which with no frame interrupt was a black screen and a hang (Sergey1970, zx-pk.ru).
 * Later versions go there by themselves (SP_EXITS_TO_MONITOR); this is for the game built by 0.5.0. */
#ifndef SP_EXITS_TO_MONITOR
static void to_monitor(void) { __asm__ volatile("JP 0C800H"); }
#endif

static void m_init(void) {
    sp_init();
#ifndef SP_EXITS_TO_MONITOR
    atexit(to_monitor);
#endif
    for (uint8_t t = 0; t < VIEW_TILE_MAX; t++)
        for (uint8_t h = 0; h < 2; h++)
            for (uint8_t y = 0; y < 16; y++) {
                uint8_t count[8] = {0}, best = 0;
                for (uint8_t x = 0; x < 8; x++) count[SP_GROUP(rgb_of[px(t, (uint8_t)(h * 8 + x), y)])]++;
                for (uint8_t c = 1; c < 8; c++)
                    if (count[c] > count[best] || (!best && count[c])) best = c;
                uint8_t d = 0;
                for (uint8_t x = 0; x < 8; x++)
                    if (best && SP_GROUP(rgb_of[px(t, (uint8_t)(h * 8 + x), y)]) == best)
                        d |= (uint8_t)(0x80u >> x);
                dots[t][h][y] = d;
                cols[t][h][y] = sp_code[best];
            }
}

static void m_cls(void) { sp_cls(); }

static void m_tile(uint8_t cx, uint8_t cy, uint8_t t) {
    for (uint8_t h = 0; h < 2; h++) {
        volatile uint8_t *p = (volatile uint8_t *)(SP_VIDEO + (unsigned)(cx + h) * SP_COLUMN_STRIDE + cy * 8u);
        const uint8_t *d = dots[t][h], *c = cols[t][h];
        for (uint8_t y = 16; y; y--) {
            sp_color(*c++);
            *p++ = *d++;
        }
    }
}

static void m_text(uint8_t cx, uint8_t cy, uint8_t c, const char *s) {
    sp_color(sp_code[SP_GROUP(rgb_of[c])]);
    while (*s) sp_draw_char(cx++, cy, *s++);
}

static char m_key(void) { return cgetc(); }
/* No clock: a delay for the 2 MHz. */
static void m_sleep(unsigned s) {
    while (s--)
        for (unsigned i = 0; i < 60000u; i++) __asm__ volatile("");
}

#elif defined(X80_TARGET_RK86) || defined(X80_TARGET_RK86_16K) || defined(X80_TARGET_MIKROSHA) || defined(X80_TARGET_KRISTA) || \
    defined(X80_TARGET_APOGEY) || defined(X80_TARGET_PARTNER)
/* ------------------------------------------------------------------------- */
/* Радио-86РК and its kin: the monitor's screen, a cell two characters       */
/* ------------------------------------------------------------------------- */
#include <conio.h>
#include <rk86.h>

#define SCREEN_COLS 64
#define SCREEN_ROWS 25
#define CELL_W 2
#define CELL_H 1

/* What the fonts of the family share: Latin, signs, the block (17h) and the man (09h). */
static const char chars[VIEW_TILE_MAX][2] = {{'[', ']'}, {'<', '>'}, {' ', '.'}, {' ', ' '}, {0x17, 0x17}, {0x09, ' '}};

static void m_init(void) { clrscr(); }
static void m_cls(void) { clrscr(); }

static void m_tile(uint8_t cx, uint8_t cy, uint8_t t) {
    RK_AT(cx, cy) = (unsigned char)chars[t][0];
    RK_AT(cx + 1, cy) = (unsigned char)chars[t][1];
}

static void m_text(uint8_t cx, uint8_t cy, uint8_t c, const char *s) {
    (void)c;
    while (*s) RK_AT(cx++, cy) = (unsigned char)*s++;
}

static char m_key(void) { return cgetc(); }
static void m_sleep(unsigned s) {
    while (s--)
        for (unsigned i = 0; i < 50000u; i++) __asm__ volatile("");
}

#elif defined(X80_TARGET_CPM)
/* ------------------------------------------------------------------------- */
/* CP/M: a VT100 (ANSI) terminal of 80 by 24, a cell two characters          */
/* ------------------------------------------------------------------------- */
#define SCREEN_COLS 80
#define SCREEN_ROWS 24
#define CELL_W 2
#define CELL_H 1

static void con_out(uint8_t c) { __asm__ volatile("LD E,A\n\tLD C,6\n\tCALL 5" : : "a"(c)); }

static uint8_t con_key(void) {
    uint8_t c;
    __asm__ volatile("LD C,6\n\tLD E,0FFH\n\tCALL 5" : "=a"(c));
    return c;
}

static void con_str(const char *s) {
    while (*s) con_out((uint8_t)*s++);
}

static void con_num(uint8_t n) {
    if (n >= 10) con_out((uint8_t)('0' + n / 10));
    con_out((uint8_t)('0' + n % 10));
}

static void con_at(uint8_t cx, uint8_t cy, uint8_t c) {
    con_out(27);
    con_out('[');
    con_num((uint8_t)(cy + 1));
    con_out(';');
    con_num((uint8_t)(cx + 1));
    con_str("H\x1b[1;3");
    con_out((uint8_t)('0' + ((c & 4) >> 2 | (c & 2) | (c & 1) << 2))); /* ANSI: 1 red, 2 green, 4 blue */
    con_out('m');
}

/* The pictures as two characters in a colour each. */
static const char chars[VIEW_TILE_MAX][3] = {"[]", "[]", " .", "  ", "##", "@ "};
static const uint8_t ink[VIEW_TILE_MAX] = {C_YELLOW, C_LGREEN, C_LRED, C_BLACK, C_WHITE, C_LCYAN};

static void m_init(void) {}
static void m_cls(void) { con_str("\x1b[0m\x1b[2J\x1b[?25l"); }

static void m_tile(uint8_t cx, uint8_t cy, uint8_t t) {
    con_at(cx, cy, rgb_of[ink[t]]);
    con_str(chars[t]);
}

static void m_text(uint8_t cx, uint8_t cy, uint8_t c, const char *s) {
    con_at(cx, cy, rgb_of[c]);
    con_str(s);
}

/* A key: the arrows as the WordStar keys (^E ^X ^S ^D) or VT100's ESC [ A..D. */
static char m_key(void) {
    uint8_t c;
    while (!(c = con_key())) {
    }
    if (c == 27) {
        while (!(c = con_key())) {
        }
        if (c != '[') return 0;
        while (!(c = con_key())) {
        }
        return c == 'A' ? 0x19 : c == 'B' ? 0x1A : c == 'C' ? 0x18 : c == 'D' ? 0x08 : 0;
    }
    switch (c) {
        case 5: return 0x19;
        case 24: return 0x1A;
        case 4: return 0x18;
        case 19: return 0x08;
        default: return (char)(c >= 'a' && c <= 'z' ? c - 32 : c);
    }
}

static void m_sleep(unsigned s) {
    while (s--)
        for (unsigned i = 0; i < 60000u; i++) __asm__ volatile("");
}

#elif defined(X80_TARGET_TEST)
/* ------------------------------------------------------------------------- */
/* x80run: no screen -- the moves of a solution of the first level, and the  */
/* levels printed as the original's world_dump prints them                  */
/* ------------------------------------------------------------------------- */
#include <stdio.h>

#define SCREEN_COLS 40
#define SCREEN_ROWS 24
#define CELL_W 1
#define CELL_H 1
#define NO_SCREEN

/* The first level solved (U D L R), the second skipped, the third started again after a step,
 * and the game stopped. */
static const char script[] = "lllluullruulldddduurrrddrruullllruulldddurrrddrrrruullllllruulldd" "S" "lR" "Q";
static const char *next_key = script;

static void m_init(void) {}
static void m_cls(void) {}
static void m_tile(uint8_t cx, uint8_t cy, uint8_t t) {
    (void)cx;
    (void)cy;
    (void)t;
}
static void m_text(uint8_t cx, uint8_t cy, uint8_t c, const char *s) {
    (void)cx;
    (void)cy;
    (void)c;
    puts(s);
}

static char m_key(void) {
    char k = *next_key ? *next_key++ : 'Q';
    switch (k) {
        case 'u': return 0x19;
        case 'd': return 0x1A;
        case 'l': return 0x08;
        case 'r': return 0x18;
        default: return k;
    }
}
static void m_sleep(unsigned s) { (void)s; }

#else
#error "build with x80cc --target=specialist, vector, lviv, zx, zx128, pk8000, korvet, okean, rk86 (or its kin), cpm or test"
#endif

/* ========================================================================= */
/* view.h                                                                    */
/* ========================================================================= */

/* The window: the status line on the first row, the cells below it. */
enum {
    WIN_COLS = SCREEN_COLS / CELL_W,
    WIN_ROWS = (SCREEN_ROWS - 1) / CELL_H,
    WIN_X = (SCREEN_COLS - WIN_COLS * CELL_W) / 2,
    WIN_Y = 1,
};

/* What each cell of the window shows, 0xFF for not known; the level's first row and column in
 * the window, and where in the window a level smaller than it starts. */
static uint8_t shown[WIN_ROWS][WIN_COLS];
static uint8_t org_row, org_col, pad_row, pad_col;

/* Every cell of the window as showing `t`: 0xFF, not known, after the window moved; the floor
 * after the screen was cleared, which is black as the floor is -- so a new level draws only what
 * is not floor (on a terminal, a dozen escape sequences a cell fewer). */
static void forget(uint8_t t) {
    for (uint8_t y = 0; y < WIN_ROWS; y++)
        for (uint8_t x = 0; x < WIN_COLS; x++) shown[y][x] = t;
}

/* One axis of the window: a level that fits it centred, a larger one shown from `*org`, which
 * moves to put the worker in the middle when he comes within two cells of an edge. True when the
 * window moved. */
static bool place(uint8_t *org, uint8_t *pad, unsigned n, unsigned win, unsigned at) {
    uint8_t o = *org, p = 0;
    if (n <= win) {
        o = 0;
        p = (uint8_t)((win - n) / 2);
    } else if (at < o + 2u || at + 3u > o + win) {
        int want = (int)at - (int)(win / 2);
        if (want < 0) want = 0;
        if (want > (int)(n - win)) want = (int)(n - win);
        o = (uint8_t)want;
    }
    bool moved = o != *org || p != *pad;
    *org = o;
    *pad = p;
    return moved;
}

/* The picture of a cell of the level, as the original's views choose it. */
static uint8_t tile_of(int flags) {
    if (flags & WORLD_TILE_WALL) return VIEW_TILE_WALL;
    if (flags & WORLD_TILE_WORKER) return VIEW_TILE_WORKER;
    if ((flags & WORLD_TILE_BOX) && (flags & WORLD_TILE_DOCK)) return VIEW_TILE_BOX_DOCKED;
    if (flags & WORLD_TILE_BOX) return VIEW_TILE_BOX;
    if (flags & WORLD_TILE_DOCK) return VIEW_TILE_DOCK;
    return VIEW_TILE_FLOOR;
}

bool view_init(struct view *view) {
    view->level = 0;
    m_init();
    return true;
}

void view_cleanup(struct view *view) {
    (void)view;
    m_cls();
}

void view_draw(struct view *view, struct world *world) {
    (void)view;
    bool moved = place(&org_row, &pad_row, world->nrows, WIN_ROWS, world->worker_row);
    moved |= place(&org_col, &pad_col, world->ncols, WIN_COLS, world->worker_col);
    if (moved) forget(0xFF);
#ifdef NO_SCREEN
    world_dump(world);
#else
    for (uint8_t y = 0; y < WIN_ROWS; y++) {
        int r = (int)org_row + y - pad_row;
        for (uint8_t x = 0; x < WIN_COLS; x++) {
            int c = (int)org_col + x - pad_col;
            uint8_t t = VIEW_TILE_FLOOR;
            if (r >= 0 && c >= 0 && r < (int)world->nrows && c < (int)world->ncols) t = tile_of(world_get(world, r, c));
            if (shown[y][x] != t) {
                shown[y][x] = t;
                m_tile((uint8_t)(WIN_X + x * CELL_W), (uint8_t)(WIN_Y + y * CELL_H), t);
            }
        }
    }
#endif
}

/* The status line: the level's number and the keys. */
static void status(uint8_t level) {
    char buf[8];
    uint8_t n = 0;
    if (level >= 100) buf[n++] = (char)('0' + level / 100);
    if (level >= 10) buf[n++] = (char)('0' + level / 10 % 10);
    buf[n++] = (char)('0' + level % 10);
    buf[n] = 0;
    m_text(0, 0, C_YELLOW, "LEVEL");
    m_text(6, 0, C_WHITE, buf);
#ifndef KEYS_TEXT
#define KEYS_TEXT "R-AGAIN S-SKIP Q-QUIT"
#endif
    m_text((uint8_t)(SCREEN_COLS - 22), 0, C_LCYAN, KEYS_TEXT);
}

bool view_new_level(struct view *view, struct world *world) {
    view->level++;
    m_cls();
    status(view->level);
    org_row = org_col = 0;
    place(&org_row, &pad_row, world->nrows, WIN_ROWS, world->worker_row);
    place(&org_col, &pad_col, world->ncols, WIN_COLS, world->worker_col);
    forget(VIEW_TILE_FLOOR);
    view_draw(view, world);
    return true;
}

enum view_key view_get_key(struct view *view) {
    (void)view;
    switch (m_key()) {
        case 0x19: return VIEW_KEY_UP;
        case 0x1A: return VIEW_KEY_DOWN;
        case 0x08: return VIEW_KEY_LEFT;
        case 0x18: return VIEW_KEY_RIGHT;
        case 'R': case 'r': return VIEW_KEY_RESTART;
        case 'S': case 's': return VIEW_KEY_SKIP;
        case 'Q': case 'q': return VIEW_KEY_QUIT;
        default: return VIEW_KEY_NONE;
    }
}

unsigned sleep(unsigned seconds) {
    m_sleep(seconds);
    return 0;
}
