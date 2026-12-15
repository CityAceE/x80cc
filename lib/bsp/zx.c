/* zx.c -- the board support package for the ZX Spectrum 48: see zx.h. */
#include "zx.h"
#include "conio.h"

void zx_wait_until(uint8_t until) {
    while ((int8_t)(uint8_t)(zx_frames - until) < 0) __asm__ volatile("HALT");
}

void zx_wait(uint8_t frames) { zx_wait_until((uint8_t)(zx_frames + frames)); }

static bool zx_up; /* zx_cls has been: the console need not */

void zx_cls(void) {
    zx_up = true;
    __asm__ volatile("OUT (0FEH),A" : : "a"((uint8_t)0)); /* the border black, the speaker still */
    uint8_t *p = (uint8_t *)0x4000u;
    for (uint16_t n = 6144u + 768u; n; n--) *p++ = 0;
}

void zx_tile(uint8_t cx, uint8_t cy, const uint8_t *rows, uint8_t attr) {
    uint8_t *p = zx_cell_at(cx, cy);
    rows++;
    for (uint8_t r = 8; r; r--) {
        *p = *rows;
        rows += 2;
        p += 256;
    }
    *(uint8_t *)(0x5800u + (uint16_t)cy * 32u + cx) = attr;
}

void zx_glyph(uint8_t cx, uint8_t cy, uint8_t attr, const uint8_t *shape) {
    uint8_t *p = zx_cell_at(cx, cy);
    for (uint8_t r = 8; r; r--) {
        *p = *shape++;
        p += 256;
    }
    *(uint8_t *)(0x5800u + (uint16_t)cy * 32u + cx) = attr;
}

void zx_char(uint8_t cx, uint8_t cy, uint8_t attr, char ch) {
    /* The ROM's own font, 20h to 7Fh at 3D00h, lowercase too (60h is the pound sign, 7Fh the
     * copyright sign): nothing of the program's memory spent on one. */
    uint8_t c = (uint8_t)ch;
    if (c < 0x20u || c > 0x7Fu) c = ' ';
    zx_glyph(cx, cy, attr, (const uint8_t *)0x3D00u + (uint16_t)(c - 0x20u) * 8u);
}

uint8_t zx_kbd(uint8_t half) {
    uint8_t v = half;
    /* IN A,(n) puts A on the high half of the address: the half row. */
    __asm__ volatile("IN A,(0FEH)" : "+a"(v));
    return (uint8_t)(~v & 0x1Fu);
}

/* ------------------------------------------------------------------------- */
/* The console of <stdio.h>                                                  */
/* ------------------------------------------------------------------------- */

/* putchar for printf and puts: a cursor on the character grid, a newline a line down, a carriage
 * return the start of the line, a backspace one cell back. The screen does not scroll: past the
 * last row the cursor goes back to the top, and each new line is cleared as it is entered, so what
 * is on the screen is always the last ZX_ROWS lines, the newest where the cleared one is. The machine is
 * set up by the first character, if the program has not done so itself (zx_cls, unless the program has cleared the screen itself). A program that has its
 * own putchar keeps it: this package is a library module, and its definitions give way. */
static uint8_t con_x, con_y;
static bool con_ready;

static void con_clear_row(uint8_t cy) {
    for (uint8_t cx = 0; cx < ZX_COLS; cx++) zx_char(cx, cy, zx_ink(ZX_WHITE), ' ');
}

static void con_newline(void) {
    con_x = 0;
    if (++con_y >= ZX_ROWS) con_y = 0;
    con_clear_row(con_y);
}

static void con_start(void) {
    if (!con_ready) {
        con_ready = true;
        if (!zx_up) zx_cls();
        con_x = con_y = 0;
    }
}

int putchar(int c) {
    con_start();
    if (c == '\n') {
        con_newline();
    } else if (c == '\r') {
        con_x = 0;
    } else if (c == '\b') {
        if (con_x) con_x--;
    } else if (c >= ' ') {
        /* A full line goes on to the next with the next character, not with a newline after it. */
        if (con_x >= ZX_COLS) con_newline();
        zx_char(con_x, con_y, zx_ink(ZX_WHITE), (char)c);
        con_x++;
    }
    return (unsigned char)c;
}

/* ------------------------------------------------------------------------- */
/* <conio.h>                                                                 */
/* ------------------------------------------------------------------------- */

void clrscr(void) {
    bool cleared = !zx_up; /* the first character clears it */
    con_start();
    if (!cleared) zx_cls();
    con_x = con_y = 0;
}

void gotoxy(unsigned char x, unsigned char y) {
    con_start();
    con_x = x;
    con_y = y;
}

void screensize(unsigned char *x, unsigned char *y) {
    *x = ZX_COLS;
    *y = ZX_ROWS;
}

/* What the keys type, half row by half row as zx.h has them, bit 0 first: alone, and with SYMBOL
 * SHIFT as the red signs of the keys -- and as the 48's E mode gives ~ | \ { } [ ], with SYMBOL
 * SHIFT alone here. CAPS SHIFT and SYMBOL SHIFT themselves type nothing, nor a sign that is not
 * ASCII (<=, AT). */
static const unsigned char con_keys[40] = {
    0, 'Z', 'X', 'C', 'V',
    'A', 'S', 'D', 'F', 'G',
    'Q', 'W', 'E', 'R', 'T',
    '1', '2', '3', '4', '5',
    '0', '9', '8', '7', '6',
    'P', 'O', 'I', 'U', 'Y',
    '\n', 'L', 'K', 'J', 'H',
    ' ', 0, 'M', 'N', 'B',
};
static const unsigned char con_symbols[40] = {
    0, ':', '`', '?', '/',
    '~', '|', '\\', '{', '}',
    0, 0, 0, '<', '>',
    '!', '@', '#', '$', '%',
    '_', ')', '(', '\'', '&',
    '"', ';', 0, ']', '[',
    '\n', '=', '+', '-', '^',
    ' ', 0, '.', ',', '*',
};
/* CAPS SHIFT with a digit: EDIT Esc, the arrows on 5 to 8, DELETE on 0; and with space, BREAK, Esc
 * too. With a letter, the small one. */
static const unsigned char con_caps_digits[10] = {
    CH_DEL, CH_ESC, 0, 0, 0, CH_CURS_LEFT, CH_CURS_DOWN, CH_CURS_UP, CH_CURS_RIGHT, 0,
};

static const uint8_t con_halves[8] = {ZX_HALF_CAPS_V, ZX_HALF_A_G, ZX_HALF_Q_T, ZX_HALF_1_5,
                                      ZX_HALF_0_6, ZX_HALF_P_Y, ZX_HALF_ENTER_H, ZX_HALF_SPACE_B};

/* The key held now, or -1: the first one found. */
static int con_scan(void) {
    uint8_t caps = zx_kbd(ZX_HALF_CAPS_V) & 1u, sym = zx_kbd(ZX_HALF_SPACE_B) & 2u;
    for (uint8_t h = 0; h < 8; h++) {
        uint8_t bits = zx_kbd(con_halves[h]);
        if (h == 0) bits &= 0x1Eu;
        if (h == 7) bits &= 0x1Du;
        for (uint8_t col = 0; bits; col++, bits >>= 1) {
            if (!(bits & 1u)) continue;
            uint8_t i = (uint8_t)(h * 5u + col);
            unsigned char k = con_keys[i];
            if (sym) {
                k = con_symbols[i];
            } else if (caps) {
                if (k >= '0' && k <= '9') k = con_caps_digits[k - '0'];
                else if (k >= 'A' && k <= 'Z') k += 0x20u;
                else if (k == ' ') k = CH_ESC;
            }
            if (k) return k;
        }
    }
    return -1;
}

/* The key cgetc gave last, while it is still held; -1 once it is let go. kbhit does not count it
 * again, and cgetc gives the key kbhit saw, without waiting for it to be let go and pressed again. */
static int con_taken = -1;

/* The key held now that cgetc has not given yet, or -1. */
static int con_new(void) {
    int k = con_scan();
    if (k < 0) con_taken = -1;
    return k == con_taken ? -1 : k;
}

unsigned char kbhit(void) { return con_new() >= 0; }

int con_inkey(void) { return con_scan(); }

/* One press, one key: a key believed only when it still reads so a frame later -- a contact
 * bounces. */
char cgetc(void) {
    for (;;) {
        int k = con_new();
        if (k < 0) continue;
        zx_wait(1);
        if (con_scan() == k) {
            con_taken = k;
            return (char)k;
        }
    }
}

/* stdin is the keyboard, a line at a time, as a terminal gives it: what is typed is shown,
 * DELETE (CAPS SHIFT and 0) rubs the last character out, and the line is handed over, its '\n'
 * included, when ENTER is pressed -- so scanf and fgets read from it. */
static char con_line[ZX_COLS];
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
            if (k == CH_DEL) {
                if (con_line_len) {
                    con_line_len--;
                    putchar('\b');
                    putchar(' ');
                    putchar('\b');
                }
                continue;
            }
            if ((unsigned char)k >= ' ' && (unsigned char)k < 0x7Fu &&
                con_line_len < sizeof con_line - 1u) {
                con_line[con_line_len++] = k;
                putchar(k);
            }
        }
    }
    return (unsigned char)con_line[con_line_pos++];
}

/* Half-waves of 61 + 24 * 72 T-states, about 980 Hz, for five frames. */
void beep(void) { zx_beep((uint8_t)(zx_frames + 5u), 72); }
