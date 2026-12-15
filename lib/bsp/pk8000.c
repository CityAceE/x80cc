/* pk8000.c -- the board support package for the ПК8000 (pk8000.h). Compiled with the program as a
 * library module: what the program does not use is not in the image, and a putchar or getchar of
 * the program's own takes the place of these. */
#include "conio.h"
#include "pk8000.h"
#include <stdbool.h>
#include <stdint.h>

#define OUT(port, v) __asm__ volatile("OUT (%1),A" : : "a"((uint8_t)(v)), "n"(port) : "cc")
#define IN(port, v) __asm__ volatile("IN A,(%1)" : "=a"(v) : "n"(port) : "cc")

#define P_KBD_IN 0x81   /* the keys of the row chosen, a key pressed a 0 */
#define P_PORT_C 0x82   /* bits 3-0 the keyboard's row; bit 7 the speaker */
#define P_CONTROL 0x83  /* the 8255's control: 0Eh/0Fh clears/sets port C's bit 7 */
#define P_COLOR 0x88    /* the background's colour in bits 7-4, the characters' in 3-0 */

void pk_color(uint8_t ink, uint8_t paper) { OUT(P_COLOR, (uint8_t)(paper << 4 | (ink & 0x0F))); }

#define P_VIDEO 0x84    /* bits 7-6 the RAM shown, bit 5 40 columns, bit 4 graphics */

/* OUT (n),A / RET, n the port a group's colour is at, A0h..BFh: the 8080's OUT has its port in
 * the instruction, and the group is a variable. The program runs in RAM, so the port is written
 * into it. */
uint8_t pk_out_op[3] = {0xD3, 0xA0, 0xC9};

/* The colour registers take a write only while the picture is blanked: bit 4 of port C of the
 * second 8255 (86h) cleared, through its control word at 87h -- 08h clears it, 09h sets it again
 * -- and in the 32-column mode, as BASIC does it. */
#define P_VIDEO_CONTROL 0x87

void pk_group_color(uint8_t group, uint8_t ink, uint8_t paper) {
    pk_out_op[1] = (uint8_t)(0xA0u + (group & 31u));
    OUT(P_VIDEO_CONTROL, 0x08);
    __asm__ volatile("CALL _pk_out_op" : : "a"((uint8_t)(paper << 4 | (ink & 0x0F))) : "memory");
    OUT(P_VIDEO_CONTROL, 0x09);
}

void pk_mode32(void) {
    OUT(P_VIDEO, 0x00);
    for (uint8_t g = 0; g < 32; g++) pk_group_color(g, PK_WHITE, PK_BLACK);
    pk_color(PK_WHITE, PK_BLACK); /* the border black */
    volatile unsigned char *p = &PK_AT32(0, 0);
    for (unsigned i = 0; i < 32u * PK_ROWS; i++) *p++ = ' ';
}

/* ------------------------------------------------------------------------- */
/* Graphics                                                                  */
/* ------------------------------------------------------------------------- */

/* The screen in the window from C000h (port 84h's bits 7-6, 3): the dots at C000h (port 92h's bit
 * 3 set), the colours at E000h (port 93h's bit 3 clear), the names at D800h (port 91h, 6) --
 * 0..255 for each third of the screen, so that the cell at row y, column x is the character
 * 32 * (y % 8) + x of its third, whose dots are at 2048 * (y / 8) + 8 * (32 * (y % 8) + x), which
 * is 256 * y + 8 * x. */
void pk_gfx(void) {
    volatile unsigned char *n = (volatile unsigned char *)0xD800u;
    for (uint8_t third = 0; third < 3; third++) {
        uint8_t c = 0;
        do *n++ = c++;
        while (c);
    }
    pk_gfx_cls();
    OUT(0x91, 0x06);
    OUT(0x92, 0xFF);
    OUT(0x93, 0xF7);
    OUT(P_COLOR, 0x00); /* the border black */
    OUT(P_VIDEO, 0xD0);
}

void pk_gfx_cls(void) {
    volatile unsigned char *p = (volatile unsigned char *)0xC000u, *c = (volatile unsigned char *)0xE000u;
    for (unsigned i = 0; i < 24u * 256u; i++) {
        *p++ = 0;
        *c++ = 0;
    }
}

/* pk_gfx_cell and pk_gfx_glyph are lib/crt/pk8000_start.asm's: eight rows written out, the address
 * a byte for the row and a byte for the column. */

/* The font is BASIC's, in the RAM under the ROM at 0800h, which the program has in its window 0. */
void pk_gfx_char(uint8_t x, uint8_t y, uint8_t color, char ch) {
    pk_gfx_glyph(x, y, color, (const uint8_t *)PK_GLYPH(ch));
}

/* ------------------------------------------------------------------------- */
/* The frame interrupt                                                       */
/* ------------------------------------------------------------------------- */

volatile uint16_t pk_frames;

[[x80::interrupt]] void pk_isr(void) { pk_frames++; }

void pk_frames_start(void) {
    volatile unsigned char *v = (volatile unsigned char *)0x0038u;
    void (*isr)(void) = pk_isr;
    v[1] = (uint8_t)(uintptr_t)isr;
    v[2] = (uint8_t)((uintptr_t)isr >> 8);
    v[0] = 0xC3; /* JP pk_isr */
    __asm__ volatile("EI");
}

void pk_wait_until(uint16_t until) {
    while ((int16_t)(uint16_t)(pk_frames - until) < 0) __asm__ volatile("HALT");
}

void pk_wait(uint16_t frames) { pk_wait_until((uint16_t)(pk_frames + frames)); }

/* ------------------------------------------------------------------------- */
/* The console of <stdio.h>                                                  */
/* ------------------------------------------------------------------------- */

static uint8_t con_x, con_y;

static void con_clear_row(uint8_t cy) {
    volatile unsigned char *p = &PK_AT(0, cy);
    for (uint8_t cx = 0; cx < PK_COLS; cx++) *p++ = ' ';
}

void pk_cls(void) {
    for (uint8_t cy = 0; cy < PK_ROWS; cy++) con_clear_row(cy);
    con_x = con_y = 0;
}

void pk_mode40(void) {
    OUT(P_VIDEO, 0x20);
    pk_cls();
}

void pk_locate(uint8_t x, uint8_t y) {
    con_x = x;
    con_y = y;
}

/* The screen a line up, the last cleared: the first 40 bytes of each of its lines moved. */
static void con_scroll(void) {
    for (uint8_t cy = 1; cy < PK_ROWS; cy++) {
        volatile unsigned char *to = &PK_AT(0, cy - 1), *from = &PK_AT(0, cy);
        for (uint8_t cx = 0; cx < PK_COLS; cx++) *to++ = *from++;
    }
    con_clear_row(PK_ROWS - 1);
}

static void con_newline(void) {
    con_x = 0;
    if (con_y < PK_ROWS - 1)
        con_y++;
    else
        con_scroll();
}

/* The first character clears what BASIC left on the screen, unless the program has cleared it. */
static bool con_up;

int putchar(int c) {
    if (!con_up) {
        con_up = true;
        pk_cls();
    }
    if (c == '\n') {
        con_newline();
    } else if (c == '\r') {
        con_x = 0;
    } else if (c == '\b') {
        if (con_x) con_x--;
    } else if ((unsigned char)c >= ' ') {
        /* A full line goes on to the next with the next character, not with a newline after it. */
        if (con_x >= PK_COLS) con_newline();
        PK_AT(con_x, con_y) = (unsigned char)c;
        con_x++;
    }
    return (unsigned char)c;
}

/* ------------------------------------------------------------------------- */
/* The keyboard                                                              */
/* ------------------------------------------------------------------------- */

uint8_t pk_kbd_row(uint8_t row) {
    uint8_t v;
    OUT(P_PORT_C, row); /* the speaker's bit 0 with it: quiet */
    IN(P_KBD_IN, v);
    return (uint8_t)~v;
}

/* What the keys of rows 0 to 8 type, row 0 and bit 0 first: ВК the end of a line, ВШ and УДЛ the
 * rubout, СБР the cursor home. РГ (the shift), УПР, ГРФ, АЛФ, ТАБ, СТОП, СЕЛ and ВСТ type
 * nothing; F1..F5 are 81h..85h. */
static const unsigned char con_keys[72] = {
    '0', '1', '2', '3', '4', '5', '6', '7',
    '8', '9', ',', '-', '.', ':', ';', '/',
    '[', '\\', ']', '~', '^', '@', 'A', 'B',
    'C', 'D', 'E', 'F', 'G', 'H', 'I', 'J',
    'K', 'L', 'M', 'N', 'O', 'P', 'Q', 'R',
    'S', 'T', 'U', 'V', 'W', 'X', 'Y', 'Z',
    0, 0, 0, 0, 0, 0x81, 0x82, 0x83,
    0x84, 0x85, CH_ESC, 0, 0, CH_DEL, 0, '\n',
    ' ', CH_HOME, 0, CH_DEL, CH_CURS_LEFT, CH_CURS_UP, CH_CURS_DOWN, CH_CURS_RIGHT,
};

/* A key's second character, with РГ, as the keycaps have it: a digit's or a sign's 10h away (1 and
 * !, : and *, - and =), a letter's 20h, its small one. */
static unsigned char con_shifted(unsigned char k) {
    if (k >= ',' && k <= '?' && k != '0') return k ^ 0x10u;
    if (k >= '@' && k <= '^') return k ^ 0x20u;
    return k;
}

int pk_inkey(void) {
    for (uint8_t row = 0; row < 9; row++) {
        uint8_t bits = pk_kbd_row(row);
        for (uint8_t col = 0; bits; col++, bits >>= 1) {
            if (!(bits & 1u)) continue;
            unsigned char k = con_keys[row * 8u + col];
            if (k) return (pk_kbd_row(6) & 1u) ? con_shifted(k) : k;
        }
    }
    return -1;
}

/* ------------------------------------------------------------------------- */
/* <conio.h>                                                                 */
/* ------------------------------------------------------------------------- */

void clrscr(void) {
    con_up = true;
    pk_cls();
}

void gotoxy(unsigned char x, unsigned char y) {
    con_up = true;
    pk_locate(x, y);
}

void screensize(unsigned char *x, unsigned char *y) {
    *x = PK_COLS;
    *y = PK_ROWS;
}

/* The key cgetc gave last, while it is still held; -1 once it is let go. kbhit does not count it
 * again, and cgetc gives the key kbhit saw, without waiting for it to be let go and pressed again. */
static int con_taken = -1;

/* The key held now that cgetc has not given yet, or -1. */
static int con_new(void) {
    int k = pk_inkey();
    if (k < 0) con_taken = -1;
    return k == con_taken ? -1 : k;
}

unsigned char kbhit(void) { return con_new() >= 0; }

int con_inkey(void) { return pk_inkey(); }

/* One press, one key: the one held before let go first, and a key believed only when it still
 * reads so a moment later -- a contact bounces. */
char cgetc(void) {
    for (;;) {
        int k = con_new();
        if (k < 0) continue;
        for (volatile uint8_t d = 0; d < 200; d++) {
        }
        if (pk_inkey() == k) {
            con_taken = k;
            return (char)k;
        }
    }
}

/* stdin is the keyboard, a line at a time, as a terminal gives it: what is typed is shown, the
 * rubout takes the last character back, and the line is handed over, its '\n' included, when ВК
 * is pressed. */
static char con_line[PK_COLS];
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

void pk_tone(unsigned period, unsigned cycles) {
    while (cycles--) {
        OUT(P_CONTROL, 0x0F); /* bit 7 of port C set */
        for (volatile unsigned d = period; d; d--) {
        }
        OUT(P_CONTROL, 0x0E); /* and cleared */
        for (volatile unsigned d = period; d; d--) {
        }
    }
}

/* About 1 kHz for a tenth of a second at 2.5 MHz. */
void beep(void) { pk_tone(18, 100); }

/* The ROM back at 0000h, RAM above it, and BASIC's cold start. */
void pk_basic(void) {
    OUT(0x80, 0xFC);
    __asm__ volatile("JP 0");
}
