/* okean.c -- the board support package for the "Океан-240": see okean.h. Compiled with the program
 * by `x80cc --target=okean`. */

#include "conio.h"
#include "okean.h"
#include <stdbool.h>
#include <stdint.h>

/* IN and OUT, which C has no way to say. */
#define OUT(port, v) __asm__ volatile("OUT (%1),A" : : "a"((uint8_t)(v)), "n"(port) : "cc")
#define IN(port, v) __asm__ volatile("IN A,(%1)" : "=a"(v) : "n"(port) : "cc")

/* The ports: the first 8255's (the keyboard's code on A, its acknowledgement bit 7 of C), the
 * interrupt controller's, the second 8255's port A (the vertical scroll) and the third's port B
 * (the palette, the mode, the page). */
enum {
    P_KEY = 0x40,
    P_KEY_CONTROL = 0x43,
    P_PIC0 = 0x80,
    P_VSCROLL = 0xC0,
    P_VIDEO = 0xE1,
};

/* ------------------------------------------------------------------------- */
/* The screen                                                                */
/* ------------------------------------------------------------------------- */

uint8_t ok_scroll;
uint8_t ok_code[8];

/* What each palette shows for the codes 1..3, as RGB in the colours' bits (okean.h); code 0 is the
 * background, black but in 1, 2 and 6. */
static const uint8_t pal_shows[7][3] = {
    {OK_GREEN, OK_BLUE, OK_RED},     {OK_GREEN, OK_BLUE, OK_RED},   {OK_BLUE, OK_MAGENTA, OK_CYAN},
    {OK_GREEN, OK_YELLOW, OK_WHITE}, {OK_GREEN, OK_CYAN, OK_RED},   {OK_RED, OK_BLUE, OK_CYAN},
    {OK_WHITE, OK_CYAN, OK_RED},
};

static uint8_t bits(uint8_t c) { return (uint8_t)((c & 1) + (c >> 1 & 1) + (c >> 2 & 1)); }

/* Each colour as the code whose colour shares most of its red, green and blue, then has the fewest
 * besides -- as on the Львов; black as code 0. */
void ok_palette(uint8_t pal) {
    const uint8_t *shows = pal_shows[pal < 7 ? pal : 3];
    for (uint8_t c = 0; c < 8; c++) {
        uint8_t best = 0, best_common = 0, best_extra = 3;
        for (uint8_t k = 0; k < 3; k++) {
            uint8_t common = bits(c & shows[k]), extra = bits(shows[k] & (uint8_t)~c);
            if (common > best_common || (common == best_common && extra < best_extra)) {
                best = (uint8_t)(k + 1);
                best_common = common;
                best_extra = extra;
            }
        }
        ok_code[c] = c ? best : 0;
    }
    OUT(P_VIDEO, 0x40u | pal);
}

void ok_cls(void) {
    volatile unsigned char *p = (volatile unsigned char *)0xC000u;
    do *p++ = 0;
    while (p);
    ok_scroll = 0;
    OUT(P_VSCROLL, 0);
}

void ok_cell(uint8_t cx, uint8_t cy, const uint8_t *src) {
    volatile unsigned char *col = &OK_PLANE1(cx, 0);
    uint8_t y = (uint8_t)(cy * 8u + ok_scroll);
    for (uint8_t r = 8; r; r--, y++) {
        col[y] = *src++;
        col[256u + y] = *src++;
    }
}

/* The dots turned round: the screen's left dot is bit 0, the pictures' bit 7. */
static const uint8_t mirror4[16] = {0x0, 0x8, 0x4, 0xC, 0x2, 0xA, 0x6, 0xE,
                                    0x1, 0x9, 0x5, 0xD, 0x3, 0xB, 0x7, 0xF};

uint16_t ok_row(uint8_t dots, uint8_t code) {
    uint8_t m = (uint8_t)(mirror4[dots & 0x0Fu] << 4 | mirror4[dots >> 4]);
    return (uint16_t)(((code & 1) ? m : 0) | (uint16_t)((code & 2) ? m : 0) << 8);
}

void ok_glyph(uint8_t cx, uint8_t cy, uint8_t code, const uint8_t *shape) {
    uint8_t cell[16];
    for (uint8_t r = 0; r < 8; r++) {
        uint16_t w = ok_row(shape[r], code);
        cell[2 * r] = (uint8_t)w;
        cell[2 * r + 1] = (uint8_t)(w >> 8);
    }
    ok_cell(cx, cy, cell);
}

#include "font8x8.c"

void ok_char(uint8_t cx, uint8_t cy, uint8_t code, char c) {
    unsigned char k = (unsigned char)c;
    if (k >= 'a' && k <= 'z') k = (unsigned char)(k - 0x20);
    if (k < SP_FONT_FIRST || k > SP_FONT_LAST) k = ' ';
    ok_glyph(cx, cy, code, &sp_font8x8[(k - SP_FONT_FIRST) * 8u]);
}

/* ------------------------------------------------------------------------- */
/* The interrupts                                                            */
/* ------------------------------------------------------------------------- */

volatile uint16_t ok_frames;

/* The codes typed and not yet taken, and the last one with the frame it came in. */
enum { KEYS_MAX = 8 };
static volatile uint8_t keys[KEYS_MAX], keys_in, keys_out;
static volatile uint8_t key_last;
static volatile uint16_t key_when;

/* The keyboard's: the code, kept; the keyboard told it was taken (bit 7 of the first 8255's port
 * C up and down); the controller's end of interrupt. */
[[x80::interrupt]] void ok_isr_key(void) {
    uint8_t k;
    IN(P_KEY, k);
    k &= 0x7Fu;
    OUT(P_KEY_CONTROL, 0x0F);
    OUT(P_KEY_CONTROL, 0x0E);
    uint8_t next = (uint8_t)((keys_in + 1u) & (KEYS_MAX - 1u));
    if (next != keys_out) {
        keys[keys_in] = k;
        keys_in = next;
    }
    key_last = k;
    key_when = ok_frames;
    OUT(P_PIC0, 0x20);
}

[[x80::interrupt]] void ok_isr_tick(void) {
    ok_frames++;
    OUT(P_PIC0, 0x20);
}

uint8_t ok_key(void) {
    uint8_t out = keys_out;
    if (out == keys_in) return 0;
    uint8_t k = keys[out];
    keys_out = (uint8_t)((out + 1u) & (KEYS_MAX - 1u));
    return k;
}

/* The code and its frame read again until the interrupt has not come between. */
int ok_inkey(void) {
    uint8_t k;
    uint16_t when;
    do {
        k = key_last;
        when = key_when;
    } while (k != key_last || when != key_when);
    return k && (uint16_t)(ok_frames - when) <= OK_HOLD ? k : -1;
}

void ok_wait_until(uint16_t until) {
    while ((int16_t)(uint16_t)(ok_frames - until) < 0) __asm__ volatile("HALT");
}

void ok_wait(uint16_t frames) { ok_wait_until((uint16_t)(ok_frames + frames)); }

/* ------------------------------------------------------------------------- */
/* The console of <stdio.h>                                                  */
/* ------------------------------------------------------------------------- */

/* The text in code 3, white in the palette the program starts with. */
enum { CON_CODE = 3 };
static uint8_t con_x, con_y;

static void con_clear_row(uint8_t cy) {
    uint8_t y = (uint8_t)(cy * 8u + ok_scroll);
    for (uint8_t cx = 0; cx < OK_COLS; cx++) {
        volatile unsigned char *col = &OK_PLANE1(cx, 0);
        uint8_t l = y;
        for (uint8_t r = 8; r; r--, l++) {
            col[l] = 0;
            col[256u + l] = 0;
        }
    }
}

void clrscr(void) {
    ok_cls();
    con_x = con_y = 0;
}

void gotoxy(unsigned char x, unsigned char y) {
    con_x = x;
    con_y = y;
}

/* The screen a line up: by the machine's scroll, eight lines further into the memory, and the line
 * that comes in at the bottom -- the one that went out at the top -- cleared. */
static void con_newline(void) {
    con_x = 0;
    if (con_y < OK_ROWS - 1) {
        con_y++;
        return;
    }
    ok_scroll = (uint8_t)(ok_scroll + 8u);
    OUT(P_VSCROLL, ok_scroll);
    con_clear_row(OK_ROWS - 1);
}

int putchar(int c) {
    if (c == '\n') {
        con_newline();
    } else if (c == '\r') {
        con_x = 0;
    } else if (c == '\b') {
        if (con_x) con_x--;
    } else if ((unsigned char)c >= ' ') {
        /* A full line goes on to the next with the next character, not with a newline after it. */
        if (con_x >= OK_COLS) con_newline();
        ok_char(con_x, con_y, CON_CODE, (char)c);
        con_x++;
    }
    return (unsigned char)c;
}

/* ------------------------------------------------------------------------- */
/* <conio.h>                                                                 */
/* ------------------------------------------------------------------------- */

void screensize(unsigned char *x, unsigned char *y) {
    *x = OK_COLS;
    *y = OK_ROWS;
}

/* A code as <conio.h> has keys: ВК '\n', the arrows the same, the rubout (7Fh) and the escape as
 * they are; a letter typed small as its capital, a capital -- typed with the shift -- as the small
 * one, the way the other machines give them. */
static int con_code(uint8_t k) {
    if (k == OK_KEY_ENTER) return '\n';
    if ((k >= 'a' && k <= 'z') || (k >= 'A' && k <= 'Z')) return k ^ 0x20;
    return k;
}

unsigned char kbhit(void) { return ok_inkey() >= 0; }

int con_inkey(void) {
    int k = ok_inkey();
    return k < 0 ? -1 : con_code((uint8_t)k);
}

/* One press, one key: the keyboard sends each once, and again as it repeats. */
char cgetc(void) {
    uint8_t k;
    while (!(k = ok_key())) __asm__ volatile("HALT");
    return (char)con_code(k);
}

/* stdin is the keyboard, a line at a time, as a terminal gives it: what is typed is shown, the
 * rubout takes the last character back, and the line is handed over, its '\n' included, when ВК
 * is pressed. */
static char con_line[OK_COLS];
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

/* About 1 kHz for a tenth of a second: a half of 1200 T-states of the 2.4 MHz. */
void beep(void) { ok_beep((uint8_t)(ok_frames + 5u), (1200u - 64u) / 24u); }
