/* specialist.c -- the board support package for the "Специалист".
 *
 * Everything here is written in C and compiled by x80cc, which is the point: a board
 * support package is the first code that has to work on the real machine rather than in a
 * test, and writing it in the language the compiler is for is the strongest statement that
 * the compiler is usable. Only the few instructions before main runs are assembly, in
 * lib/crt/spec_start.asm.
 *
 * The screen is what makes this machine unusual, and it shapes the whole file. Video memory
 * is addressed by *columns*, not by rows:
 *
 *     address = 0x9000 + column * 0x100 + row       column 0..47, row 0..255
 *
 * So adding one to an address moves a pixel row *down*, and adding 0x100 moves eight pixels
 * right. The layout is transposed with respect to almost every other machine of its time,
 * and the consequence is a pleasant one: a character cell is eight pixels tall and eight
 * wide, so it is eight *consecutive* addresses, differing only in the low byte. Drawing a
 * character needs no carry check and no address arithmetic between the stores -- `INC L`
 * rather than `INC HL`, where the compiler can prove there is no carry.
 *
 * Scrolling is the other side of the same coin: it is 48 separate moves of 248 bytes, one
 * per column, rather than one move of the whole screen. There is no way around that, and it
 * is the reason a program for this machine avoids scrolling.
 *
 * `x80cc --target=specialist` compiles this file with the program; a program built otherwise
 * can include it directly.
 */
#ifndef X80_BSP_SPECIALIST_INCLUDED
#define X80_BSP_SPECIALIST_INCLUDED

#include "font8x8.c"
/* The screen's geometry, the colours and the keys. */
#include "specialist.h"
#include "conio.h"

/* The PPI, as memory: it answers at 0xF800-0xFFFF, four registers repeated -- and on the MX2, in
 * its own modes, at 0xFFE0-0xFFE3 only, the window of its devices (sp_mx2_enter). */
static volatile unsigned char *sp_ppi = (volatile unsigned char *)0xFF00u;
#define SP_PPI_A (sp_ppi[0])
#define SP_PPI_B (sp_ppi[1])
#define SP_PPI_C (sp_ppi[2])
#define SP_PPI_CTL (sp_ppi[3])

/* The colour port C holds: a change of the PPI's mode clears the port, and it is put back. */
static unsigned char sp_colour = SP_WHITE;

void sp_init(void) {
    /* Mode 0: A in, C high out, B out, C low in -- 1001 0001. */
    SP_PPI_CTL = 0x91;
    SP_PPI_C = sp_colour = SP_WHITE;
}

/* The timer, as memory: at 0xE000-0xE7FF, four registers repeated -- and on the MX2, in its own
 * modes, at 0xFFEC-0xFFEF, U4 of its device window. */
static volatile unsigned char *sp_pit = (volatile unsigned char *)0xE000u;

void sp_mx2_enter(void) {
    /* The mode register U0: at 0xF7FC in mode 3, the Specialist's own, where the device window is
     * at 0xF7E0; at 0xFFFC in the others, where it is at 0xFFE0 -- and in mode 3 that address is
     * the PPI's port A, an input, which a write leaves alone. Written both ways, the machine is in
     * mode 0 whichever it was in. */
    *(volatile unsigned char *)0xF7FCu = 0;
    *(volatile unsigned char *)0xFFFCu = 0;
    sp_ppi = (volatile unsigned char *)0xFFE0u;
    sp_pit = (volatile unsigned char *)0xFFECu;
    sp_init();
}

void sp_color(unsigned char color) { SP_PPI_C = sp_colour = color; }

/* The monitor's entry (specialist.h): a HALT there before was a black screen and a hang, the
 * machine having no frame interrupt to wake it (Sergey1970, zx-pk.ru: Q in the Sokoban). */
#ifndef SP_MONITOR
#define SP_MONITOR 0xC800
#endif
void sp_monitor(void) {
    /* Interrupts off again, if the program turned them on: the monitor has no handler. */
    __asm__ volatile("\tIFUSED _sp_isr\n\tDI\n\tENDIF\n\tJP %0" : : "i"(SP_MONITOR));
    __builtin_unreachable();
}

unsigned sp_kbd_row(int row) {
    /* A zero selects the row, bit 7 the top one; a pressed key reads as a zero in its column:
     * PC3..PC0 the left four columns, PA7..PA0 the right eight. */
    SP_PPI_B = (unsigned char)~(0x80u >> row);
    unsigned left = (unsigned)(~SP_PPI_C & 0x0Fu);
    unsigned right = (unsigned)(unsigned char)~SP_PPI_A;
    return left << 8 | right;
}

/* НР, the key that gives a key its second character, is not in the matrix: it is PB1, which
 * reads only with port B an input -- mode 1000 0010, A and C out, B in, the way the ROM scans.
 * The mode is set back after, and the colour with it. */
int sp_nr(void) {
    SP_PPI_CTL = 0x82;
    SP_PPI_A = 0xFF; /* no column driven: the rows read nothing, PB1 only itself */
    int down = !(SP_PPI_B & 0x02u);
    SP_PPI_CTL = 0x91;
    SP_PPI_C = sp_colour;
    return down;
}

/* What each key types, alone and with НР: six rows of twelve, top row first, leftmost column
 * first. The letters are the Latin ones of the keycaps, capital alone and small with НР;
 * the top row is F1..F12, 0x81..0x8C; the bottom row the cursor keys, as the ROM codes them
 * (home 0x0C, up 0x19, down 0x1A, left 0x08, right 0x18), tab, escape, space and enter.
 * ЗБ, the rubout, is 0x7F. Zero is a key that types nothing. */
static const unsigned char sp_keymap[2][6][12] = {
    {
        {0x81, 0x82, 0x83, 0x84, 0x85, 0x86, 0x87, 0x88, 0x89, 0x8A, 0x8B, 0x8C},
        {';', '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-'},
        {'J', 'C', 'U', 'K', 'E', 'N', 'G', '[', ']', 'Z', 'H', ':'},
        {'F', 'Y', 'W', 'A', 'P', 'R', 'O', 'L', 'D', 'V', '\\', '.'},
        {'Q', '^', 'S', 'M', 'I', 'T', 'X', 'B', '@', ',', '/', 0x7F},
        {0, 0x0C, 0x19, 0x1A, '\t', 0x1B, ' ', 0x08, 0, 0x18, 0, '\n'},
    },
    {
        {0x81, 0x82, 0x83, 0x84, 0x85, 0x86, 0x87, 0x88, 0x89, 0x8A, 0x8B, 0x8C},
        {'+', '!', '"', '#', '$', '%', '&', '\'', '(', ')', '0', '='},
        {'j', 'c', 'u', 'k', 'e', 'n', 'g', '{', '}', 'z', 'h', '*'},
        {'f', 'y', 'w', 'a', 'p', 'r', 'o', 'l', 'd', 'v', '|', '>'},
        {'q', '~', 's', 'm', 'i', 't', 'x', 'b', '`', '<', '?', 0x7F},
        {0, 0x0C, 0x19, 0x1A, '\t', 0x1B, ' ', 0x08, 0, 0x18, 0, '\n'},
    },
};

/* The character of the key held down, or -1: the first one found, top row and left first. */
int sp_scan_key(void) {
    for (int row = 0; row < 6; row++) {
        unsigned bits = sp_kbd_row(row);
        for (int col = 0; bits && col < 12; col++) {
            if (!(bits & (0x800u >> col))) continue;
            unsigned char k = sp_keymap[sp_nr()][row][col];
            if (k) return k;
        }
    }
    return -1;
}

/* The next key pressed, as its character: the one held before is let go first, so that one
 * press is one character, and a key is believed only when it still reads so a moment later --
 * a contact bounces. */
int sp_getkey(void) {
    while (sp_scan_key() >= 0) {
    }
    for (;;) {
        int k = sp_scan_key();
        if (k < 0) continue;
        for (volatile int d = 0; d < 64; d++) {
        }
        if (sp_scan_key() == k) return k;
    }
}

void sp_beep(unsigned period, unsigned cycles) {
    /* PC5 through the bit set/reset mode, which touches no other bit of port C -- the colour
     * among them. */
    for (unsigned i = 0; i < cycles; i++) {
        SP_PPI_CTL = (unsigned char)(0x0A | (i & 1u));
        for (volatile unsigned d = 0; d < period; d++) {
        }
    }
    SP_PPI_CTL = 0x0A;
}

/* The frame interrupt (specialist.h): RST 7, a jump at 0x0038 to the handler. */
volatile unsigned int sp_frames;

[[x80::interrupt]] void sp_isr(void) { sp_frames++; }

void sp_frames_start(void) {
    volatile unsigned char *v = (volatile unsigned char *)0x0038u;
    void (*isr)(void) = sp_isr;
    v[1] = (unsigned char)(unsigned)isr;
    v[2] = (unsigned char)((unsigned)isr >> 8);
    v[0] = 0xC3; /* JP sp_isr */
    __asm__ volatile("EI");
}

void sp_wait_until(unsigned int until) {
    while ((int)(sp_frames - until) < 0) __asm__ volatile("HALT");
}

void sp_wait(unsigned int frames) { sp_wait_until(sp_frames + frames); }

/* The clock (specialist.h). Counter 1 in mode 2, its output falling once every 40 000 counts;
 * counter 2 in mode 0, down by one at each fall from sp_clock_top -- the time is how far it has
 * gone, from sp_clock_base. A count written is loaded at the next fall, not counted, and until
 * then what the counter reads is anything: the top is what it does not read. In mode 0 counter
 * 2's output is low until the count runs out, and on the SP580 that is what lets counter 0's tone
 * through: before it does, 255 frames short of 21 minutes, sp_clock starts it again. */
#define SP_PIT_FRAME 40000u /* 2 MHz / 50 */
static unsigned int sp_clock_base, sp_clock_top;
static bool sp_clock_on;

static unsigned int sp_pit_count2(void) {
    sp_pit[3] = 0x80; /* counter 2 latched */
    unsigned char lo = sp_pit[2];
    return (unsigned int)sp_pit[2] << 8 | lo;
}

/* Counter 2 from a top other than `now`, what it reads, and the fall that loads it waited for, up
 * to some 50 ms: not loaded by then, there is no timer. */
static bool sp_clock_load(unsigned int now) {
    unsigned int top = now ? 0u : 0xFFFFu;
    sp_clock_top = top;
    sp_pit[3] = 0xB0; /* counter 2: both bytes, mode 0 */
    sp_pit[2] = (unsigned char)top;
    sp_pit[2] = (unsigned char)(top >> 8);
    for (unsigned i = 0; i < 1000; i++)
        if (sp_pit_count2() == top) return true;
    return false;
}

static unsigned int sp_pit_count1(void) {
    sp_pit[3] = 0x40; /* counter 1 latched */
    unsigned char lo = sp_pit[1];
    return (unsigned int)sp_pit[1] << 8 | lo;
}

/* Counter 1 in mode 2 falling once a frame, and whether it counts: two readings some fifty clocks
 * apart differ. RAM where the timer would be -- the MX2's at E000h, outside its own modes -- or
 * nothing there reads the same: the check of counter 2 in sp_clock_load alone took RAM for a
 * timer, which then never ticked (speCialist's headless MX2, 2026-12-02). */
static bool sp_pit_counts(void) {
    sp_pit[3] = 0x74; /* counter 1: both bytes, mode 2 */
    sp_pit[1] = (unsigned char)SP_PIT_FRAME;
    sp_pit[1] = (unsigned char)(SP_PIT_FRAME >> 8);
    unsigned int first = sp_pit_count1();
    __builtin_x80_delay(50);
    return sp_pit_count1() != first;
}

bool sp_clock_start(void) {
    if (!sp_pit_counts()) return sp_clock_on = false;
    sp_clock_base = 1; /* the load is a fall, a frame after counter 1 started */
    return sp_clock_on = sp_clock_load(sp_pit_count2());
}

unsigned int sp_clock(void) {
    unsigned int c = sp_pit_count2();
    unsigned int t = sp_clock_base + (sp_clock_top - c);
    if (c - 1u < 0xFFu) {
        /* Started again: the fall it loads at is the next frame. */
        sp_clock_base = ++t;
        sp_clock_load(c);
    }
    return t;
}

void sp_clock_wait(unsigned int frames) {
    if (!sp_clock_on) return; /* no timer: nothing to wait by */
    unsigned int until = sp_clock() + frames;
    while ((int)(sp_clock() - until) < 0) {
    }
}

void sp_tone(unsigned int divisor) {
    /* Without the clock, counter 2 in mode 0 and no count: its output low, the tone let through. */
    if (!sp_clock_on) sp_pit[3] = 0x90;
    sp_pit[3] = 0x36; /* counter 0: both bytes, mode 3, a square wave */
    sp_pit[0] = (unsigned char)divisor;
    sp_pit[0] = (unsigned char)(divisor >> 8);
}

void sp_quiet(void) {
    sp_pit[3] = 0x30; /* counter 0 in mode 0: its output high once the count of 1 is out */
    sp_pit[0] = 1;
    sp_pit[0] = 0;
}

/* The second voice (specialist.h): counter 1 halves the 2 MHz in mode 2, counter 2 -- which its
 * output clocks -- divides that in mode 3, a square wave of 1 MHz / (divisor / 2). Not once the
 * clock runs: the two want counters 1 and 2. A program that calls sp_tone2 has sp_tone and
 * sp_quiet in the two voices' versions below instead of those above (spec_start.asm): a program
 * that does not, not a byte more. */
static bool sp_two_voices; /* counters 1 and 2 the second voice, as sp_tone2 set them */
static bool sp_voice1_on;  /* counter 0 playing, by the two voices' sp_tone below */
static bool sp_no_timer;   /* sp_tone2 found none */

bool sp_tone2(unsigned int divisor) {
    if (sp_clock_on) return false;
    unsigned int half = divisor >> 1;
    if (half < 2) half = 2;
    if (!sp_two_voices) {
        /* No timer, no voice: false, as sp_clock_start says (sp_pit_counts), once. */
        if (sp_no_timer || !sp_pit_counts()) {
            sp_no_timer = true;
            return false;
        }
        sp_two_voices = true;
        /* Counter 0's output low if the first voice is not playing: after power-on, or after the
         * plain sp_quiet's high, it would silence this voice through the NOR. */
        if (!sp_voice1_on) sp_pit[3] = 0x30;
        sp_pit[3] = 0x74; /* counter 1: both bytes, mode 2: a pulse every 2 clocks */
        sp_pit[1] = 2;
        sp_pit[1] = 0;
    }
    sp_pit[3] = 0xB6; /* counter 2: both bytes, mode 3, a square wave */
    sp_pit[2] = (unsigned char)half;
    sp_pit[2] = (unsigned char)(half >> 8);
    return true;
}

void sp_quiet2(void) {
    if (sp_two_voices && !sp_clock_on) sp_pit[3] = 0x90; /* counter 2 in mode 0, no count: low */
}

/* sp_tone with the second voice playing: counter 2 left alone. */
void __x80_sp_tone_two(unsigned int divisor) {
    if (!sp_clock_on && !sp_two_voices) sp_pit[3] = 0x90;
    sp_voice1_on = true;
    sp_pit[3] = 0x36;
    sp_pit[0] = (unsigned char)divisor;
    sp_pit[0] = (unsigned char)(divisor >> 8);
}

/* sp_quiet in a program with the second voice: the MX2 hears not(OUT0 or OUT2), so counter 0
 * silent is its output low -- mode 0 with no count -- or the second voice would be silenced with
 * it, the one playing and the one sp_tone2 starts later (the emulator's WAV of a quiet before the
 * first sp_tone2, 2026-12-02). With the clock, the plain sp_quiet's high, as before. */
void __x80_sp_quiet_two(void) {
    sp_voice1_on = false;
    sp_pit[3] = 0x30;
    if (!sp_clock_on) return;
    sp_pit[0] = 1;
    sp_pit[0] = 0;
}

/* The AY (specialist.h). A frame interrupt between the register's number and its value can lose
 * the value on the real board: with interrupts in the program, none comes between. */
#define SP_OUT(port, v) __asm__ volatile("OUT (%1),A" : : "a"((unsigned char)(v)), "n"(port) : "cc")
#define SP_IN(port, v) __asm__ volatile("IN A,(%1)" : "=a"(v) : "n"(port) : "cc")
#define SP_IRQ_OFF() __asm__ volatile("\tIFUSED _sp_isr\n\tDI\n\tENDIF")
#define SP_IRQ_ON() __asm__ volatile("\tIFUSED _sp_isr\n\tEI\n\tENDIF")

void sp_ay(unsigned char reg, unsigned char value) {
    SP_IRQ_OFF();
    SP_OUT(0x15, reg);
    SP_OUT(0x14, value);
    SP_IRQ_ON();
}

unsigned char sp_ay_read(unsigned char reg) {
    unsigned char v;
    SP_IRQ_OFF();
    SP_OUT(0x15, reg);
    SP_IN(0x14, v);
    SP_IRQ_ON();
    return v;
}

/* 0xFE the first chip, 0xFF the second: numbers no register has, which one chip ignores. */
void sp_ay_chip(unsigned char chip) { SP_OUT(0x15, 0xFE | chip); }

void sp_ay_quiet(void) {
    sp_ay(7, 0x3F);
    for (unsigned char r = 8; r <= 10; r++) sp_ay(r, 0);
}

/* The address of the top-left byte of a character cell. */
static unsigned char *sp_cell(int cx, int cy) {
    return (unsigned char *)(SP_VIDEO + (unsigned)cx * SP_COLUMN_STRIDE + (unsigned)cy * 8u);
}

/* The whole screen, twelve kilobytes of it. A column at a time, because that is how the
 * memory runs. */
static bool sp_up; /* sp_cls has been: the console need not clear the screen itself */

void sp_cls(void) {
    sp_up = true;
    for (int cx = 0; cx < SP_COLS; cx++) {
        unsigned char *col = (unsigned char *)(SP_VIDEO + (unsigned)cx * SP_COLUMN_STRIDE);
        for (int i = 0; i < SP_COLUMN_HEIGHT; i++) col[i] = 0;
    }
}

/* The eight bytes of a character's shape, or the space if there is none. Lowercase is drawn
 * as uppercase, as the machine's own ROM font does. */
static const unsigned char *sp_glyph(char ch) {
    int c = (unsigned char)ch;
    if (c >= 'a' && c <= 'z') c -= 0x20;
    if (c < SP_FONT_FIRST || c > SP_FONT_LAST) c = ' ';
    return &sp_font8x8[(c - SP_FONT_FIRST) * 8];
}

/* One character at a cell. Eight stores to eight consecutive addresses. */
void sp_draw_char(int cx, int cy, char ch) {
    if (cx < 0 || cx >= SP_COLS || cy < 0 || cy >= SP_ROWS) return;
    const unsigned char *g = sp_glyph(ch);
    unsigned char *p = sp_cell(cx, cy);
    for (int i = 0; i < 8; i++) p[i] = g[i];
}

void sp_draw_text(int cx, int cy, const char *s) {
    while (*s && cx < SP_COLS) {
        sp_draw_char(cx, cy, *s);
        cx++;
        s++;
    }
}

/* One text line up. Forty-eight moves of 248 bytes, one per column: the transposed layout
 * makes a full-screen scroll into a great many small ones, which is the reason a program
 * for this machine draws in place instead. */
void sp_scroll(void) {
    for (int cx = 0; cx < SP_COLS; cx++) {
        unsigned char *col = (unsigned char *)(SP_VIDEO + (unsigned)cx * SP_COLUMN_STRIDE);
        int limit = SP_COLUMN_HEIGHT - 8;
        for (int i = 0; i < limit; i++) col[i] = col[i + 8];
        for (int i = limit; i < SP_COLUMN_HEIGHT; i++) col[i] = 0;
    }
}

/* A cursor, so that a program can just print. */
static int sp_cx, sp_cy;

void sp_locate(int cx, int cy) {
    sp_cx = cx;
    sp_cy = cy;
}

void sp_newline(void) {
    sp_cx = 0;
    sp_cy++;
    if (sp_cy >= SP_ROWS) {
        sp_scroll();
        sp_cy = SP_ROWS - 1;
    }
}

void sp_putc(char ch) {
    if (ch == '\n') {
        sp_newline();
        return;
    }
    if (ch == '\r') {
        sp_cx = 0;
        return;
    }
    if (sp_cx >= SP_COLS) sp_newline();
    sp_draw_char(sp_cx, sp_cy, ch);
    sp_cx++;
}

void sp_puts(const char *s) {
    while (*s) sp_putc(*s++);
}

/* The character device the C library's <stdio.h> is built on (lib/libc/stdio.c): stdout and
 * stderr are the screen. The first character clears what the monitor left on it, unless the
 * program has cleared the screen itself. */
int putchar(int c) {
    if (!sp_up) sp_cls();
    sp_putc((char)c);
    return (unsigned char)c;
}

/* One character back, rubbed out. */
void sp_backspace(void) {
    if (sp_cx > 0) {
        sp_cx--;
        sp_draw_char(sp_cx, sp_cy, ' ');
    }
}

/* stdin is the keyboard, a line at a time, as a terminal gives it: what is typed is shown, ЗБ
 * or the left arrow rubs the last character out, and the line is handed over, its '\n'
 * included, when enter is pressed. */
static char sp_line[80];
static int sp_line_len, sp_line_pos;

int getchar(void) {
    if (sp_line_pos == sp_line_len) {
        sp_line_len = sp_line_pos = 0;
        for (;;) {
            int k = sp_getkey();
            if (k == '\n') {
                sp_newline();
                sp_line[sp_line_len++] = '\n';
                break;
            }
            if (k == 0x7F || k == 0x08) {
                if (sp_line_len) {
                    sp_line_len--;
                    sp_backspace();
                }
                continue;
            }
            if (k >= ' ' && k < 0x7F && sp_line_len < (int)sizeof sp_line - 1) {
                sp_line[sp_line_len++] = (char)k;
                sp_putc((char)k);
            }
        }
    }
    return (unsigned char)sp_line[sp_line_pos++];
}

/* A signed decimal. No library yet, so the digits are produced here -- and by the division
 * the runtime provides, which is what a program on this machine would use anyway. */
void sp_putint(int v) {
    char buf[8];
    int n = 0;
    unsigned u;

    if (v < 0) {
        sp_putc('-');
        /* -32768 has no positive counterpart, so the magnitude is taken as unsigned. */
        u = (unsigned)0 - (unsigned)v;
    } else {
        u = (unsigned)v;
    }

    do {
        buf[n++] = (char)('0' + (u % 10u));
        u /= 10u;
    } while (u);

    while (n > 0) sp_putc(buf[--n]);
}

/* Four hexadecimal digits, for looking at an address. */
void sp_puthex(unsigned v) {
    static const char digits[] = "0123456789ABCDEF";
    for (int shift = 12; shift >= 0; shift -= 4) sp_putc(digits[(v >> shift) & 0xFu]);
}

/* <conio.h>: the keys are the machine's own codes already. */
void clrscr(void) {
    sp_cls();
    sp_locate(0, 0);
}

void gotoxy(unsigned char x, unsigned char y) { sp_locate(x, y); }

/* The key cgetc gave last, while it is still held; -1 once it is let go. kbhit does not count it
 * again, and cgetc gives the key kbhit saw, without waiting for it to be let go and pressed again. */
static int con_taken = -1;

/* The key held now that cgetc has not given yet, or -1. */
static int con_new(void) {
    int k = sp_scan_key();
    if (k < 0) con_taken = -1;
    return k == con_taken ? -1 : k;
}

unsigned char kbhit(void) { return con_new() >= 0; }

int con_inkey(void) { return sp_scan_key(); }

char cgetc(void) {
    for (;;) {
        int k = con_new();
        if (k < 0) continue;
        for (volatile int d = 0; d < 64; d++) {
        }
        if (sp_scan_key() == k) {
            con_taken = k;
            return (char)k;
        }
    }
}

void screensize(unsigned char *x, unsigned char *y) {
    *x = SP_COLS;
    *y = SP_ROWS;
}

void beep(void) { sp_beep(17, 196); }

#endif /* X80_BSP_SPECIALIST_INCLUDED */
