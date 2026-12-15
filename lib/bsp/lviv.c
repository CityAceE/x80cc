/* lviv.c -- the board support package for the ПК-01 «Львов»: see lviv.h. */
#include "lviv.h"
#include "conio.h"

#include "font8x8.c"

/* IN and OUT, which C has no way to say. */
#define OUT(port, v) __asm__ volatile("OUT (%1),A" : : "a"((uint8_t)(v)), "n"(port) : "cc")
#define IN(port, v) __asm__ volatile("IN A,(%1)" : "=a"(v) : "n"(port) : "cc")

enum {
    P_PALETTE = 0xC1, /* port B of the first PPI: the palette, and bit 7 the speaker allowed */
    P_KBD_ROW = 0xD0, /* the keyboard's PPI: A selects half rows of the main matrix */
    P_KBD_IN = 0xD1,  /* B reads them */
    P_KBD_FUNC = 0xD2 /* C: the low half selects rows of the other matrix, the high half reads */
};

/* The routines at 8000h (lviv_start.asm): they open the screen, and close it before returning. */
extern void lv_fill_screen(void);
extern void lv_put_cell(uint16_t at, const uint8_t *src);

/* The eight colours, as the bits of their red, green and blue, and the four of each palette. */
static const uint8_t rgb_of[8] = {0, 1, 2, 3, 4, 5, 6, 7}; /* the numbering is the RGB bits: B=1 G=2 R=4 */

static uint8_t colours_of(uint8_t pal, uint8_t code) {
    /* Emu80's model of the machine: each code's red, green and blue from the palette's bits. */
    uint8_t b0 = pal & 1, b1 = pal >> 1 & 1, b2 = pal >> 2 & 1, b3 = pal >> 3 & 1;
    uint8_t b4 = pal >> 4 & 1, b5 = pal >> 5 & 1, b6 = pal >> 6 & 1;
    uint8_t r, g, b;
    switch (code) {
        case 0: r = b3 == b4; g = b5; b = b2 == b6; break;
        case 1: r = b0 == b4; g = b5; b = !b6; break;
        case 2: r = b4; g = !b5; b = b6; break;
        default: r = !b4; g = b1 == b5; b = b6; break;
    }
    return (uint8_t)(r << 2 | g << 1 | b);
}

static uint8_t bits(uint8_t v) { return (uint8_t)((v & 1) + (v >> 1 & 1) + (v >> 2 & 1)); }

uint8_t lv_code[8];

void lv_palette(uint8_t pal) {
    uint8_t shows[4];
    for (uint8_t k = 0; k < 4; k++) shows[k] = colours_of(pal, k);
    /* Each colour as the code whose colour shares most of its red, green and blue, then has the
     * fewest besides: black as black. */
    for (uint8_t c = 0; c < 8; c++) {
        uint8_t best = 0, best_common = 0, best_extra = 3;
        for (uint8_t k = 1; k < 4; k++) {
            uint8_t common = bits(rgb_of[c] & shows[k]), extra = bits(shows[k] & ~rgb_of[c]);
            if (common > best_common || (common == best_common && extra < best_extra)) {
                best = k;
                best_common = common;
                best_extra = extra;
            }
        }
        lv_code[c] = c ? best : 0;
    }
    OUT(P_PALETTE, pal | 0x80);
}

static bool lv_up; /* lv_init has been: the console need not */

void lv_init(uint8_t pal) {
    lv_up = true;
    lv_palette(pal);
    lv_cls();
}

void lv_cls(void) { lv_fill_screen(); }

void lv_cell(uint8_t cx, uint8_t cy, const uint8_t *src) {
    lv_put_cell((uint16_t)(0x4000u + (uint16_t)cy * 512u + (uint16_t)cx * 2u), src);
}

/* A cell made in a buffer above 8000h -- the objects that start as zeros are there
 * (lviv_start.asm) -- by lv_glyph_rows there, and put. */
uint8_t lv_cell_buf[16];
extern void lv_glyph_rows(uint8_t mask, const uint8_t *shape);

void lv_glyph(uint8_t cx, uint8_t cy, uint8_t code, const uint8_t *shape) {
    lv_glyph_rows((uint8_t)(((code & 2) ? 0xF0 : 0) | ((code & 1) ? 0x0F : 0)), shape);
    lv_cell(cx, cy, lv_cell_buf);
}

void lv_char(uint8_t cx, uint8_t cy, uint8_t code, char ch) {
    int c = (unsigned char)ch;
    if (c >= 'a' && c <= 'z') c -= 0x20;
    if (c < SP_FONT_FIRST || c > SP_FONT_LAST) c = ' ';
    lv_glyph(cx, cy, code, &sp_font8x8[(c - SP_FONT_FIRST) * 8]);
}

uint8_t lv_kbd_row(uint8_t row) {
    uint8_t v;
    OUT(P_KBD_ROW, (uint8_t)~(1u << row));
    IN(P_KBD_IN, v);
    return (uint8_t)~v;
}

uint8_t lv_kbd_func(uint8_t row) {
    uint8_t v;
    OUT(P_KBD_FUNC, (uint8_t)~(1u << row));
    IN(P_KBD_FUNC, v);
    return (uint8_t)(~v >> 4 & 0x0F);
}

/* ------------------------------------------------------------------------- */
/* The console of <stdio.h>                                                  */
/* ------------------------------------------------------------------------- */

/* putchar for printf and puts: a cursor on the character grid, a newline a line down, a carriage
 * return the start of the line, a backspace one cell back. The screen does not scroll: past the
 * last row the cursor goes back to the top, and each new line is cleared as it is entered, so what
 * is on the screen is always the last LV_ROWS lines, the newest where the cleared one is. The machine is
 * set up by the first character, if the program has not done so itself (lv_init, with the palette of black, red, cyan and white). A program that has its
 * own putchar keeps it: this package is a library module, and its definitions give way. */
static uint8_t con_x, con_y;
static bool con_ready;

static void con_clear_row(uint8_t cy) {
    for (uint8_t cx = 0; cx < LV_COLS; cx++) lv_char(cx, cy, 3, ' ');
}

static void con_newline(void) {
    con_x = 0;
    if (++con_y >= LV_ROWS) con_y = 0;
    con_clear_row(con_y);
}

static void con_start(void) {
    if (!con_ready) {
        con_ready = true;
        if (!lv_up) lv_init(LV_PAL_RCW);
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
        if (con_x >= LV_COLS) con_newline();
        lv_char(con_x, con_y, 3, (char)c);
        con_x++;
    }
    return (unsigned char)c;
}

/* ------------------------------------------------------------------------- */
/* <conio.h>                                                                 */
/* ------------------------------------------------------------------------- */

void clrscr(void) {
    bool cleared = !lv_up; /* lv_init clears it */
    con_start();
    if (!cleared) lv_cls();
    con_x = con_y = 0;
}

void gotoxy(unsigned char x, unsigned char y) {
    con_start();
    con_x = x;
    con_y = y;
}

void screensize(unsigned char *x, unsigned char *y) {
    *x = LV_COLS;
    *y = LV_ROWS;
}

/* What the keys of the main matrix type, row 0 and bit 0 first: ВК and ПС the end
 * of a line, ЗБ the rubout, СТР Esc, which the machine has not. НР, the shift, ВР, ЛАТ, РУС, СУ, ГТ
 * and the colour keys type nothing. */
static const unsigned char con_keys[64] = {
    '6', '7', '8', 0, '\t', '-', '0', '9',
    'G', '[', ']', '\n', '\n', ':', 'H', 'Z',
    'R', 'O', 'L', CH_DEL, '.', '\\', 'V', 'D',
    ' ', 'B', '@', 0, '_', 0, '/', ',',
    CH_ESC, 0, 0, '5', '4', '3', '2', '1',
    0, 0, 'J', 'N', 'E', 'K', 'U', 'C',
    ';', 0, 0, 'P', 'A', 'W', 'Y', 'F',
    0, 'Q', '^', 'X', 'T', 'I', 'M', 'S',
};
/* And those of the other matrix, its rows 1 to 3, bit 0 first: F1 and F2 at bits 2 and 3 of row 1;
 * ↖, F5, F4 and F3 in row 2; the arrows right, up, left and down in row 3. */
static const unsigned char con_func_keys[12] = {0, 0, 0x81, 0x82,
                                                CH_HOME, 0x85, 0x84, 0x83,
                                                CH_CURS_RIGHT, CH_CURS_UP, CH_CURS_LEFT, CH_CURS_DOWN};

/* A key's second character, with НР, as the keycaps have it: a digit's or a sign's 10h away (1 and
 * !, : and *, - and =), a letter's 20h, its small one. */
static unsigned char con_shifted(unsigned char k) {
    if (k >= ',' && k <= '?' && k != '0') return k ^ 0x10u;
    if (k >= '@' && k <= '^') return k ^ 0x20u;
    return k;
}

/* The key held now, or -1: the first one found. */
static int con_scan(void) {
    for (uint8_t row = 1; row < 4; row++) {
        uint8_t bits = lv_kbd_func(row);
        for (uint8_t col = 0; bits; col++, bits >>= 1) {
            unsigned char k = con_func_keys[(row - 1u) * 4u + col];
            if ((bits & 1u) && k) return k;
        }
    }
    for (uint8_t row = 0; row < 8; row++) {
        uint8_t bits = lv_kbd_row(row);
        for (uint8_t col = 0; bits; col++, bits >>= 1) {
            if (!(bits & 1u)) continue;
            unsigned char k = con_keys[row * 8u + col];
            if (k) return (lv_kbd_row(7) & 1u) ? con_shifted(k) : k;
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

/* One press, one key: a key believed only when it still reads so a moment later -- a contact
 * bounces. */
char cgetc(void) {
    for (;;) {
        int k = con_new();
        if (k < 0) continue;
        for (volatile uint8_t d = 0; d < 200; d++) {
        }
        if (con_scan() == k) {
            con_taken = k;
            return (char)k;
        }
    }
}

/* stdin is the keyboard, a line at a time, as a terminal gives it: what is typed is shown,
 * ЗБ rubs the last character out, and the line is handed over, its '\n' included, when ВК or ПС
 * is pressed -- so scanf and fgets read from it. */
static char con_line[LV_COLS];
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

/* The speaker, bit 0 of port C2h, through the control word: half-waves of a delay loop, about
 * 1 kHz for a tenth of a second. */
void beep(void) {
    for (uint8_t i = 0; i < 196; i++) {
        __asm__ volatile("OUT (0C3H),A" : : "a"((uint8_t)(i & 1u)));
        for (volatile uint8_t d = 0; d < 13; d++) {
        }
    }
    __asm__ volatile("OUT (0C3H),A" : : "a"((uint8_t)0));
}
