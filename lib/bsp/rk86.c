/* rk86.c -- the board support package for the "Радио-86РК" (rk86.h): the console through the
 * monitor's entry points at F800h. A library module: what the program does not use is not in its
 * image, and a putchar or getchar of the program's own takes the place of these. */
#include "rk86.h"
#include "conio.h"

/* F809h: the character in C, to the console. The monitor keeps the registers, but the block says
 * nothing of them: the compiler takes them all for written, as for any call it cannot see. */
void rk_out(unsigned char c) { __asm__ volatile("CALL 0F809H" : : "c"(c)); }

void rk_puts(const char *s) { __asm__ volatile("CALL 0F818H" : : "H"(s)); }

void rk_cls(void) { rk_out(0x1F); }

void rk_beep(void) { rk_out(0x07); }

void rk_locate(int x, int y) {
    rk_out(0x1B);
    rk_out('Y');
    rk_out((unsigned char)(y + 0x20));
    rk_out((unsigned char)(x + 0x20));
}

int rk_getkey(void) {
    unsigned char k;
    __asm__ volatile("CALL 0F803H" : "=a"(k));
    return k;
}

int rk_kbhit(void) {
    unsigned char k;
    __asm__ volatile("CALL 0F812H" : "=a"(k));
    return k != 0;
}

int rk_inkey(void) {
#if RK_INKEY
    unsigned char k;
    __asm__ volatile("CALL %1" : "=a"(k) : "i"(RK_INKEY));
    return k == 0xFF ? -1 : k;
#else
    return rk_kbhit() ? rk_getkey() : -1;
#endif
}

/* To the monitor's prompt: its warm start (rk86.h). The Партнёр's is where each version of its ROM
 * has it, F8C9h for 2 and 3, F8B1h for 1.03, F89Bh for 1, told by where F800h and F803h lead: a
 * return to the monitor's stack would do after G, which calls the program, but not after an
 * emulator's loader, which jumps. Where exit and main's return go too (lib/crt/rk86_start.asm). */
void rk_monitor(void) {
#if RK_MONITOR
    __asm__ volatile("JP %0" : : "i"(RK_MONITOR));
#else
    if (*(volatile unsigned char *)0xF801u == 0x60) __asm__ volatile("JP 0F8C9H");
    if (*(volatile unsigned char *)0xF804u == 0x34) __asm__ volatile("JP 0F8B1H");
    __asm__ volatile("JP 0F89BH");
#endif
}

/* putchar for printf and puts: '\n' a carriage return and a line feed, the rest as the monitor
 * shows it. */
int putchar(int c) {
    if (c == '\n') rk_out(0x0D);
    rk_out((unsigned char)c);
    return (unsigned char)c;
}

/* stdin is the keyboard, a line at a time, as a terminal gives it: what is typed is shown, ЗБ or
 * the left arrow rubs the last character out, and the line is handed over, its '\n' included, when
 * ВК is pressed. */
static char rk_line[80];
static unsigned char rk_line_len, rk_line_pos;

int getchar(void) {
    if (rk_line_pos == rk_line_len) {
        rk_line_len = rk_line_pos = 0;
        for (;;) {
            int k = rk_getkey();
            if (k == RK_KEY_ENTER) {
                putchar('\n');
                rk_line[rk_line_len++] = '\n';
                break;
            }
            if (k == RK_KEY_BACKSPACE || k == RK_KEY_LEFT) {
                if (rk_line_len) {
                    rk_line_len--;
                    rk_out(0x08);
                    rk_out(' ');
                    rk_out(0x08);
                }
                continue;
            }
            if (k >= ' ' && k < 0x7F && rk_line_len < sizeof rk_line - 1) {
                rk_line[rk_line_len++] = (char)k;
                rk_out((unsigned char)k);
            }
        }
    }
    return (unsigned char)rk_line[rk_line_pos++];
}

/* <conio.h>: the monitor's codes are the common ones but for ВК, which is '\n' here, ЗБ where it is
 * not 7Fh, and F1 to F5, 00h to 04h, which are 81h to 85h. */
void clrscr(void) { rk_cls(); }

void gotoxy(unsigned char x, unsigned char y) { rk_locate(x, y); }

unsigned char kbhit(void) { return (unsigned char)rk_kbhit(); }

/* The monitor's code of a key as <conio.h> has it: ВК a newline, ЗБ the rubout, F1..F5 81h... */
static char con_code(int k) {
    if (k == RK_KEY_ENTER) return CH_ENTER;
    if (k == RK_KEY_BACKSPACE) return CH_DEL;
    if (k < 5) return (char)(k + 0x81);
    return (char)k;
}

char cgetc(void) { return con_code(rk_getkey()); }

/* The monitor's poll without waiting where the machine has one (RK_INKEY, rk86.h); elsewhere
 * whether a key is down and then its code. */
int con_inkey(void) {
    int k = rk_inkey();
    return k < 0 ? -1 : (unsigned char)con_code(k);
}

void screensize(unsigned char *x, unsigned char *y) {
    *x = RK_COLS;
    *y = RK_ROWS;
}

void beep(void) { rk_beep(); }

#ifdef RK_PPI
unsigned char rk_kbd_col(unsigned char col) {
    volatile unsigned char *ppi = (volatile unsigned char *)RK_PPI;
#if defined(MIKROSHA) || defined(KRISTA)
    ppi[1] = (unsigned char)~(1u << col);
    return (unsigned char)~ppi[0];
#else
    ppi[0] = (unsigned char)~(1u << col);
    return (unsigned char)~ppi[1];
#endif
}
#endif

#ifdef RK_CRT
/* The controller's Load Cursor command, 80h, and the column and line: past the last of both. */
void rk_cursor_off(void) {
    volatile unsigned char *crt = (volatile unsigned char *)RK_CRT;
    crt[1] = 0x80;
    crt[0] = 79;
    crt[0] = 31;
}
#endif

#ifdef PARTNER
/* ------------------------------------------------------------------------- */
/* The Партнёр: the frame interrupt, the МЦПГ and its timer                    */
/* ------------------------------------------------------------------------- */

/* The slots' registers (Emu80's partner.conf): D800h-DFFFh, the display controller at D800h, the
 * memory map's number in the high nibble of DA00h -- 2 the monitor's, 5 with the module's RAM at
 * 8000h-BFFFh -- the module chosen by the lowest clear bit of DE00h (FBh: module 2, the МЦПГ), its
 * registers at DC00h-DDFFh: DC00h, bit 7 clear to show it, the timer from DD00h, a register every
 * 4 bytes. */
#define PT_MAP (*(volatile unsigned char *)0xDA00u)
#define PT_MODULE (*(volatile unsigned char *)0xDE00u)
#define PT_MCPG (*(volatile unsigned char *)0xDC00u)
#define PT_PIT ((volatile unsigned char *)0xDD00u)

volatile unsigned int pt_frames;

[[x80::interrupt]] void pt_isr(void) { pt_frames++; }

void pt_frames_start(void) {
    volatile unsigned char *v = (volatile unsigned char *)0x0030u;
    void (*isr)(void) = pt_isr;
    v[1] = (unsigned char)(unsigned)isr;
    v[2] = (unsigned char)((unsigned)isr >> 8);
    v[0] = 0xC3; /* JP pt_isr */
    __asm__ volatile("EI");
}

void pt_wait_until(unsigned int until) {
    while ((int)(unsigned int)(pt_frames - until) < 0) __asm__ volatile("HALT");
}

void pt_wait(unsigned int frames) { pt_wait_until(pt_frames + frames); }

void pt_mcpg_on(void) {
    PT_MODULE = 0xFB;
    PT_MCPG = 0x00;
}

void pt_mcpg_off(void) {
    PT_MODULE = 0xFB;
    PT_MCPG = 0x80;
    PT_MODULE = 0xFF;
}

void pt_mcpg_glyph(unsigned char code, const unsigned char *dots) {
    volatile unsigned char *p = (volatile unsigned char *)(0x8000u + ((code & 0x80u) ? 0x400u : 0u) +
                                                            (code & 0x7Fu) * 8u);
    PT_MODULE = 0xFB;
    PT_MAP = 0x50;
    for (unsigned char r = 0; r < 8; r++) {
        p[r] = dots[0];
        p[r + 0x800u] = dots[1];
        dots += 2;
    }
    PT_MAP = 0x20;
}

void pt_tone(unsigned int divisor) {
    PT_MODULE = 0xFB;
    PT_PIT[12] = 0x36; /* counter 0, both bytes, mode 3: a square wave */
    PT_PIT[0] = (unsigned char)divisor;
    PT_PIT[0] = (unsigned char)(divisor >> 8);
}

void pt_quiet(void) {
    PT_MODULE = 0xFB;
    PT_PIT[12] = 0x30; /* mode 0: the output high once the count is out, and there it stays */
    PT_PIT[0] = 1;
    PT_PIT[0] = 0;
}
#endif

#if defined(APOGEY) || defined(MIKROSHA) || defined(KRISTA) || defined(RK86)
/* ------------------------------------------------------------------------- */
/* Time without an interrupt, and the sound                                  */
/* ------------------------------------------------------------------------- */

#if defined(RK86)
/* The display controller's interrupt request, set at the end of each frame once its interrupts are
 * enabled (command A0h), cleared by reading its status. rk_buzz (lib/crt/rk86_start.asm) counts
 * them into rk_count_frames too. */
#define RK_STATUS (*(volatile unsigned char *)(RK_CRT + 1u))

unsigned int rk_count_frames;

void rk_clock_start(void) {
    RK_STATUS = 0xA0;
    (void)RK_STATUS;
}

unsigned int rk_frames(void) {
    if (RK_STATUS & 0x20) rk_count_frames++;
    return rk_count_frames;
}
#else
#if defined(APOGEY)
#define RK_PIT ((volatile unsigned char *)0xEC00u)
#define RK_CLOCK 2 /* the counter that keeps time; 0 sounds */
#define RK_VOICE 0
#else
#define RK_PIT ((volatile unsigned char *)0xD800u)
#define RK_CLOCK 0
#define RK_VOICE 2 /* let through to the speaker by port C of the keyboard's 8255 */
#endif
#define RK_FRAME 35556u /* 1 777 777 / 50 */

static unsigned int rk_last, rk_count;
static unsigned long rk_part;

void rk_clock_start(void) {
    /* Mode 0: the output high at the end, and silent after, the count going on round. */
    RK_PIT[3] = (unsigned char)(RK_CLOCK << 6 | 0x30);
    RK_PIT[RK_CLOCK] = 0;
    RK_PIT[RK_CLOCK] = 0;
    rk_last = 0;
    rk_part = 0;
}

unsigned int rk_frames(void) {
    RK_PIT[3] = (unsigned char)(RK_CLOCK << 6); /* the counter latched */
    unsigned char lo = RK_PIT[RK_CLOCK];
    unsigned int now = (unsigned int)RK_PIT[RK_CLOCK] << 8 | lo;
    rk_part += (unsigned int)(rk_last - now);
    rk_last = now;
    while (rk_part >= RK_FRAME) {
        rk_part -= RK_FRAME;
        rk_count++;
    }
    return rk_count;
}

void rk_tone(unsigned int divisor) {
    RK_PIT[3] = (unsigned char)(RK_VOICE << 6 | 0x36); /* both bytes, mode 3: a square wave */
    RK_PIT[RK_VOICE] = (unsigned char)divisor;
    RK_PIT[RK_VOICE] = (unsigned char)(divisor >> 8);
#if RK_VOICE == 2
    ((volatile unsigned char *)RK_PPI)[2] = 0x06; /* the counter's gate and the speaker's */
#endif
}

void rk_quiet(void) {
#if RK_VOICE == 2
    ((volatile unsigned char *)RK_PPI)[2] = 0x00;
#else
    RK_PIT[3] = (unsigned char)(RK_VOICE << 6 | 0x30); /* mode 0: high once the count is out */
    RK_PIT[RK_VOICE] = 1;
    RK_PIT[RK_VOICE] = 0;
#endif
}
#endif

void rk_wait_until(unsigned int until) {
    while ((int)(unsigned int)(rk_frames() - until) < 0) {
    }
}

void rk_wait(unsigned int frames) { rk_wait_until(rk_frames() + frames); }
#endif
