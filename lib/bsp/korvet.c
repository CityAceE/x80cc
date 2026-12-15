/* korvet.c -- the board support package for the ПК8020 "Корвет": see korvet.h. Compiled with the
 * program by `x80cc --target=korvet`. */

#include "conio.h"
#include "korvet.h"
#include <stdbool.h>
#include <stdint.h>

/* The system registers at FA00h (configuration 4Ch): the palette's at FBh of them. */
#define KV_LUT (*(volatile unsigned char *)0xFAFBu)
/* The devices at FB00h: the timer, the interrupt controller, the second and first 8255s. */
#define KV_PIT0 (*(volatile unsigned char *)0xFB00u)
#define KV_PIT_CONTROL (*(volatile unsigned char *)0xFB03u)
#define KV_PIC0 (*(volatile unsigned char *)0xFB28u)
#define KV_PIC1 (*(volatile unsigned char *)0xFB29u)
#define KV_PPI2_CONTROL (*(volatile unsigned char *)0xFB33u)
#define KV_PPI1_A (*(volatile unsigned char *)0xFB38u) /* bit 1: the frame's picture */

void kv_palette(uint8_t index, uint8_t color) { KV_LUT = (uint8_t)(color << 4 | (index & 0x0F)); }

/* ------------------------------------------------------------------------- */
/* Graphics                                                                  */
/* ------------------------------------------------------------------------- */

void kv_gfx_cls(uint8_t color) {
    kv_gfx_on();
    KV_COLOR_REG = KV_PAINT(color);
    volatile unsigned char *p = &KV_GFX(0, 0);
    do *p++ = 0xFF;
    while (p);
    kv_gfx_off();
}

void kv_gfx_plot(unsigned x, uint8_t y, uint8_t color) {
    kv_gfx_on();
    KV_COLOR_REG = KV_PAINT(color);
    KV_GFX(x >> 3, y) = (uint8_t)(0x80u >> (x & 7u));
    kv_gfx_off();
}

void kv_gfx_fill(uint8_t x8, uint8_t y, uint8_t w8, uint8_t h, uint8_t color) {
    kv_gfx_on();
    KV_COLOR_REG = KV_PAINT(color);
    volatile unsigned char *row = &KV_GFX(x8, y);
    for (; h; h--, row += 64) {
        volatile unsigned char *p = row;
        for (uint8_t i = w8; i; i--) *p++ = 0xFF;
    }
    kv_gfx_off();
}

/* Each byte written twice where the 0s have a colour too: its 1s in ink, then its 0s in paper. */
void kv_gfx_bitmap(uint8_t x8, uint8_t y, uint8_t w8, uint8_t h, const uint8_t *bits, uint8_t ink,
                   uint8_t paper) {
    kv_gfx_on();
    volatile unsigned char *row = &KV_GFX(x8, y);
    if (paper == KV_CLEAR) {
        KV_COLOR_REG = KV_PAINT(ink);
        for (; h; h--, row += 64) {
            volatile unsigned char *p = row;
            for (uint8_t i = w8; i; i--) *p++ = *bits++;
        }
    } else {
        uint8_t in = KV_PAINT(ink), out = KV_PAINT(paper);
        for (; h; h--, row += 64) {
            volatile unsigned char *p = row;
            for (uint8_t i = w8; i; i--) {
                uint8_t b = *bits++;
                KV_COLOR_REG = in;
                *p = b;
                KV_COLOR_REG = out;
                *p++ = (uint8_t)~b;
            }
        }
    }
    kv_gfx_off();
}

#include "font8x8.c"

void kv_char(uint8_t cx, uint8_t cy, uint8_t color, char c) {
    unsigned char k = (unsigned char)c;
    if (k >= 'a' && k <= 'z') k = (unsigned char)(k - 0x20);
    if (k < SP_FONT_FIRST || k > SP_FONT_LAST) k = '?';
    kv_glyph(cx, cy, color, &sp_font8x8[(k - SP_FONT_FIRST) * 8u]);
}

/* ------------------------------------------------------------------------- */
/* The frames                                                                */
/* ------------------------------------------------------------------------- */

volatile uint16_t kv_frames;
volatile uint8_t kv_irq;

#ifdef X80_KORVET_COM
/* Under CP/M the controller is the BIOS's, with its table at F7E0h: the frame's entry there, a JP
 * at F7F0h, is made to go through the startup's __x80_kv_frame, which counts and jumps on to where
 * the entry went -- the BIOS's handler, whose end of interrupt the controller gets. The exit puts
 * the entry back (lib/crt/korvet_start.asm). */
extern void __x80_kv_frame(void);
extern uint16_t __x80_kv_chain;

void kv_frames_start(void) {
    __asm__ volatile("DI");
    volatile unsigned char *v = (volatile unsigned char *)0xF7F0u;
    if (!kv_irq && v[0] == 0xC3) {
        void (*isr)(void) = __x80_kv_frame;
        __x80_kv_chain = (uint16_t)(v[1] | v[2] << 8);
        v[1] = (uint8_t)(uintptr_t)isr;
        v[2] = (uint8_t)((uintptr_t)isr >> 8);
    }
    kv_irq = 1;
    __asm__ volatile("EI");
}
#else
/* The controller's end of interrupt: the next frame's may come. */
[[x80::interrupt]] void kv_isr(void) {
    kv_frames++;
    KV_PIC0 = 0x20;
}

/* The controller as the 8080 has it: a CALL to 0000h + 4 * level, level 4 the frame's; edge
 * triggered, no other controller, no fourth word (16h, then the high byte 00h); every level but 4
 * masked. */
void kv_frames_start(void) {
    __asm__ volatile("DI");
    volatile unsigned char *v = (volatile unsigned char *)0x0010u;
    void (*isr)(void) = kv_isr;
    v[1] = (uint8_t)(uintptr_t)isr;
    v[2] = (uint8_t)((uintptr_t)isr >> 8);
    v[0] = 0xC3; /* JP kv_isr */
    KV_PIC0 = 0x16;
    KV_PIC1 = 0x00;
    KV_PIC1 = 0xEF;
    kv_irq = 1;
    __asm__ volatile("EI");
}
#endif

void kv_wait_until(uint16_t until) {
    while ((int16_t)(uint16_t)(kv_frames - until) < 0) __asm__ volatile("HALT");
}

void kv_wait(uint16_t frames) { kv_wait_until((uint16_t)(kv_frames + frames)); }

/* The first 8255's port A, bit 1: 1 while the picture is drawn, 0 from its end to the next. */
void kv_wait_frame(void) {
    while (!(KV_PPI1_A & 2u)) {
    }
    while (KV_PPI1_A & 2u) {
    }
}

/* ------------------------------------------------------------------------- */
/* The console of <stdio.h>                                                  */
/* ------------------------------------------------------------------------- */

static uint8_t con_x, con_y;

static void con_clear_row(uint8_t cy) {
    volatile unsigned char *p = &KV_AT(0, cy);
    for (uint8_t cx = 0; cx < KV_COLS; cx++) *p++ = ' ';
}

void kv_cls(void) {
    for (uint8_t cy = 0; cy < KV_ROWS; cy++) con_clear_row(cy);
    con_x = con_y = 0;
}

void kv_locate(uint8_t x, uint8_t y) {
    con_x = x;
    con_y = y;
}

/* The screen a line up, the last cleared. */
static void con_scroll(void) {
    volatile unsigned char *to = &KV_AT(0, 0), *from = &KV_AT(0, 1);
    for (unsigned n = (KV_ROWS - 1) * KV_COLS; n; n--) *to++ = *from++;
    con_clear_row(KV_ROWS - 1);
}

static void con_newline(void) {
    con_x = 0;
    if (con_y < KV_ROWS - 1)
        con_y++;
    else
        con_scroll();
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
        if (con_x >= KV_COLS) con_newline();
        KV_AT(con_x, con_y) = (unsigned char)c;
        con_x++;
    }
    return (unsigned char)c;
}

/* ------------------------------------------------------------------------- */
/* The text's look                                                           */
/* ------------------------------------------------------------------------- */

/* The first 8255's port C, as the startup leaves it -- page 0 shown and written, the first font,
 * 64 columns, the inversions left as they are -- and what the program has made of it since: bits
 * 5-4 what a character written does to its inversion (0 leaves it, 1 sets it, 2 clears it, 3 gives
 * it the one of the character read last), bit 3 the wide characters, bit 2 the font.
 *
 * The console that knows of the inversions and the wide characters is a second one, the
 * __x80_kv_*_full functions below: a program that calls kv_text_inverse or kv_text_wide has it as
 * its putchar, kv_cls and screensize (lib/crt/korvet_start.asm), one that does not has the plain
 * ones above, not a byte longer for these. */
#define KV_PPI1_C (*(volatile unsigned char *)0xFB3Au)
static uint8_t text_mode;
static uint8_t con_cols = KV_COLS;
static bool con_wide;

static void text_set(uint8_t mode) {
    text_mode = mode;
    KV_PPI1_C = mode;
}

void kv_text_inverse(bool on) { text_set((uint8_t)((text_mode & 0x0Fu) | (on ? 0x10u : 0x20u))); }

void kv_text_wide(bool on) {
    con_cols = on ? KV_COLS / 2 : KV_COLS;
    con_wide = on;
    if (con_x >= con_cols) con_x = (uint8_t)(con_cols - 1);
    text_set((uint8_t)((text_mode & ~0x08u) | (on ? 0x08u : 0u)));
}

void kv_text_font(uint8_t font) { text_set((uint8_t)((text_mode & ~0x04u) | (font ? 0x04u : 0u))); }

/* A row of spaces, their inversions cleared. */
static void full_clear_row(uint8_t cy) {
    KV_PPI1_C = (uint8_t)((text_mode & 0x0Fu) | 0x20u);
    volatile unsigned char *p = &KV_AT(0, cy);
    for (uint8_t cx = 0; cx < KV_COLS; cx++) *p++ = ' ';
    KV_PPI1_C = text_mode;
}

void __x80_kv_cls_full(void) {
    for (uint8_t cy = 0; cy < KV_ROWS; cy++) full_clear_row(cy);
    con_x = con_y = 0;
}

/* The screen a line up, each character's inversion with it -- the mode that gives a character
 * written the inversion of the one read before -- the last line cleared. */
static void full_newline(void) {
    con_x = 0;
    if (con_y < KV_ROWS - 1) {
        con_y++;
        return;
    }
    KV_PPI1_C = (uint8_t)(text_mode | 0x30u);
    volatile unsigned char *to = &KV_AT(0, 0), *from = &KV_AT(0, 1);
    for (unsigned n = (KV_ROWS - 1) * KV_COLS; n; n--) *to++ = *from++;
    KV_PPI1_C = text_mode;
    full_clear_row(KV_ROWS - 1);
}

int __x80_kv_putchar_full(int c) {
    if (c == '\n') {
        full_newline();
    } else if (c == '\r') {
        con_x = 0;
    } else if (c == '\b') {
        if (con_x) con_x--;
    } else if ((unsigned char)c >= ' ') {
        /* A full line goes on to the next with the next character, not with a newline after it. */
        if (con_x >= con_cols) full_newline();
        uint8_t x = con_x;
        if (con_wide) x += x; /* the even columns */
        KV_AT(x, con_y) = (unsigned char)c;
        con_x++;
    }
    return (unsigned char)c;
}

void __x80_kv_screensize_full(unsigned char *x, unsigned char *y) {
    *x = con_cols;
    *y = KV_ROWS;
}

/* ------------------------------------------------------------------------- */
/* The keyboard                                                              */
/* ------------------------------------------------------------------------- */

/* Rows 0-7 are read at F800h plus a bit for each row, the other three at F900h plus one. */
uint8_t kv_kbd_row(uint8_t row) {
    if (row < 8) return ((volatile unsigned char *)0xF800u)[1u << row];
    return ((volatile unsigned char *)0xF900u)[1u << (row - 8u)];
}

/* What the keys of rows 0 to 10 type, row 0 and bit 0 first: ВК the end of a line, ЗБ and ИЗ the
 * rubout, ПРФ escape, СТРН the cursor home, the arrows theirs; F1..F5 are 81h..85h. Row 7 -- РГ
 * (the shift), АЛФ, ГРФ, СЕЛ, УПР, ФКС -- and СТОП and ВЗ type nothing. */
static const unsigned char con_keys[88] = {
    '@', 'A', 'B', 'C', 'D', 'E', 'F', 'G',
    'H', 'I', 'J', 'K', 'L', 'M', 'N', 'O',
    'P', 'Q', 'R', 'S', 'T', 'U', 'V', 'W',
    'X', 'Y', 'Z', '[', '\\', ']', '^', '_',
    '0', '1', '2', '3', '4', '5', '6', '7',
    '8', '9', ':', ';', ',', '-', '.', '/',
    '\n', CH_HOME, 0, 0, CH_DEL, CH_DEL, '\t', ' ',
    0, 0, 0, CH_ESC, 0, 0, 0, 0,
    '0', '1', CH_CURS_DOWN, '3', CH_CURS_LEFT, '5', CH_CURS_RIGHT, '7',
    CH_CURS_UP, '9', 0, 0, 0, 0, '.', 0,
    0x81, 0x82, 0x83, 0x84, 0x85, 0, 0, 0,
};

/* A key's second character, with РГ, as the keycaps have it: a digit's or a sign's 10h away (1 and
 * !, : and *, - and =), a letter's 20h, its small one. */
static unsigned char con_shifted(unsigned char k) {
    if (k >= ',' && k <= '?' && k != '0') return k ^ 0x10u;
    if (k >= '@' && k <= '^') return k ^ 0x20u;
    return k;
}

int kv_inkey(void) {
    for (uint8_t row = 0; row < 11; row++) {
        uint8_t bits = kv_kbd_row(row);
        for (uint8_t col = 0; bits; col++, bits >>= 1) {
            if (!(bits & 1u)) continue;
            unsigned char k = con_keys[row * 8u + col];
            if (k) return row < 6 && (kv_kbd_row(7) & 0x81u) ? con_shifted(k) : k;
        }
    }
    return -1;
}

/* ------------------------------------------------------------------------- */
/* <conio.h>                                                                 */
/* ------------------------------------------------------------------------- */

void clrscr(void) { kv_cls(); }

void gotoxy(unsigned char x, unsigned char y) { kv_locate(x, y); }

void screensize(unsigned char *x, unsigned char *y) {
    *x = KV_COLS;
    *y = KV_ROWS;
}

/* The key cgetc gave last, while it is still held; -1 once it is let go. kbhit does not count it
 * again, and cgetc gives the key kbhit saw, without waiting for it to be let go and pressed again. */
static int con_taken = -1;

/* The key held now that cgetc has not given yet, or -1. */
static int con_new(void) {
    int k = kv_inkey();
    if (k < 0) con_taken = -1;
    return k == con_taken ? -1 : k;
}

unsigned char kbhit(void) { return con_new() >= 0; }

int con_inkey(void) { return kv_inkey(); }

/* One press, one key: the one held before let go first, and a key believed only when it still
 * reads so a moment later -- a contact bounces. */
char cgetc(void) {
    for (;;) {
        int k = con_new();
        if (k < 0) continue;
        for (volatile uint8_t d = 0; d < 200; d++) {
        }
        if (kv_inkey() == k) {
            con_taken = k;
            return (char)k;
        }
    }
}

/* stdin is the keyboard, a line at a time, as a terminal gives it: what is typed is shown, the
 * rubout takes the last character back, and the line is handed over, its '\n' included, when ВК
 * is pressed. */
static char con_line[KV_COLS];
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

/* ------------------------------------------------------------------------- */
/* Sound                                                                     */
/* ------------------------------------------------------------------------- */

/* Channel 0, mode 3 (a square wave), the divider low byte first; the speaker's gate, bit 3 of the
 * second 8255's port C, set by its control word 07h and cleared by 06h. */
void kv_sound(uint16_t divider) {
    KV_PIT_CONTROL = 0x36;
    KV_PIT0 = (uint8_t)divider;
    KV_PIT0 = (uint8_t)(divider >> 8);
    KV_PPI2_CONTROL = 0x07;
}

void kv_quiet(void) { KV_PPI2_CONTROL = 0x06; }

/* About 1 kHz for a tenth of a second at 2.5 MHz. */
void beep(void) {
    kv_sound(2000);
    for (volatile unsigned d = 0; d < 1000; d++) {
    }
    kv_quiet();
}
