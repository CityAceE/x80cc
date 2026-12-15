/* vector06c.c -- the board support package for the Вектор-06Ц: see vector06c.h. */
#include "vector06c.h"
#include "conio.h"

#include "font8x8.c"

/* IN and OUT, which C has no way to say. */
#define OUT(port, v) __asm__ volatile("OUT (%1),A" : : "a"((uint8_t)(v)), "n"(port) : "cc")
#define IN(port, v) __asm__ volatile("IN A,(%1)" : "=a"(v) : "n"(port) : "cc")

/* The ports. */
enum {
    P_PPI_CTL = 0x00, /* the first PPI's control word */
    P_PPI_C = 0x01,   /* keys: SS, US and RUS/LAT on bits 5 to 7, 0 for pressed */
    P_PPI_B = 0x02,   /* out: the border's colour number and the screen's width; in: the keys of a row */
    P_PPI_A = 0x03,   /* out: which row of the matrix is read, and where the screen starts */
    P_TIMER_CTL = 0x08,
    P_TIMER_0 = 0x0B,
    P_PALETTE = 0x0C, /* the colour of the number in port B, while the beam is in the border */
};

volatile uint16_t vc_frames;
volatile uint16_t vc_frames_hi;
volatile uint8_t vc_port_b; /* what port B holds outside the scan: the border's colour, the width */
volatile uint8_t vc_keys[9];
volatile uint8_t vc_mods;
volatile uint8_t vc_scroll = 0xFF;
/* The scroll vc_palette_scroll gives, for the frame that writes its palette: the scroll in the low
 * byte, 1 in the high one while it waits there. Not in the header -- the interrupt's only. */
volatile uint16_t vc_scroll_pal;

/* The frame interrupt, RST 7, at the vertical retrace. The keyboard is read here because reading
 * it changes the PPI's mode, which clears the ports -- the screen's position and the border's
 * colour among them -- and the retrace is the one time nobody sees the screen jump. */
static const uint8_t *volatile pending_palette;

/* The count as one number: the high word read before and after the low one, and again should a
 * frame have come between. */
uint32_t vc_frames32(void) {
    uint16_t hi, lo;
    do {
        hi = vc_frames_hi;
        lo = vc_frames;
    } while (hi != vc_frames_hi);
    return (uint32_t)hi << 16 | lo;
}

[[x80::interrupt]] void vc_isr(void) {
    /* The count, and its high word when the low one has come round to zero -- only in a program
     * that has it (IFUSED): one that does not, and most do not, carries not a byte of it (ivagor,
     * zx-pk.ru). Both here, so that the high word's test has the count in HL still, where after
     * `vc_frames++` in C it read it again (ivagor). */
    __asm__ volatile("\tLD HL,(_vc_frames)\n"
                     "\tINC HL\n"
                     "\tLD (_vc_frames),HL\n"
                     "\tIFUSED _vc_frames_hi\n"
                     "\tLD A,H\n"
                     "\tOR L\n"
                     "\tLD HL,(_vc_frames_hi)\n"
                     "\tJP NZ,$+4\n"
                     "\tINC HL\n"
                     "\tLD (_vc_frames_hi),HL\n"
                     "\tENDIF"
                     :
                     :
                     : "a", "hl", "cc");
    /* In the order the machine wants (zx-pk.ru, ivagor): the keys read and kept first, then the
     * PPI back to the screen, the palette if one is to be set, and at once the screen's width and
     * its position, ports B and A. Whatever is done with the keys is done later, from vc_keys, and
     * the picture no longer waits on it: a scan after the palette ran 8000 T-states into the
     * picture, and the screen jumped.
     *
     * Port B in, port A out for the scan: 8Ah; then back to both out, 88h -- which clears ports A
     * and B, so both are put back after the palette: the border's colour, the screen at its place. */
    OUT(P_PPI_CTL, 0x8A);
    /* The control word has cleared port A, every row asked at once: nothing pressed, and the rows
     * were all clear at the last interrupt too (vc_keys[8], this test's answer then), and there is no
     * scan -- most interrupts of most programs, 560 T-states of each (ivagor, zx-pk.ru). Otherwise the
     * rows from 7 to 0, the one low bit going round through the carry to the end. */
    __asm__ volatile("LD HL,_vc_keys+8\n\t"
                     "IN A,(2)\n\t"
                     "INC A\n\t"
                     "LD B,(HL)\n\t"
                     "LD (HL),A\n\t"
                     "OR B\n\t"
                     "JP Z,$+19\n\t"
                     "LD B,7FH\n\t"
                     "LD A,B\n\t"
                     "OUT (3),A\n\t"
                     "IN A,(2)\n\t"
                     "CPL\n\t"
                     "DEC HL\n\t"
                     "LD (HL),A\n\t"
                     "LD A,B\n\t"
                     "RRCA\n\t"
                     "LD B,A\n\t"
                     "JP C,$-11"
                     : : : "a", "b", "hl", "cc", "memory");
    uint8_t c;
    IN(P_PPI_C, c);
    vc_mods = (uint8_t)((~c >> 5) & 7u);
    OUT(P_PPI_CTL, 0x88);
    const uint8_t *pal = pending_palette;
    if (pal) {
        /* The sixteen, from 15 to 0 as is the custom -- port B is left at 0, the number of the
         * border: for each its number to port B, then its colour to port 0Ch over and over. Only in
         * the border, the retrace, where the address of the palette is port B's; on the screen it
         * is the colour of the dot being drawn. What a machine needs is not a count of writes but
         * the time from the first to the last of them, 96 T-states for any machine with only the
         * two -- less with writes between (zx-pk.ru, ivagor). So eight OUTs, and the loop's own
         * steps, DEC HL and DEC B, among them, not after: 100 T-states from the first to the
         * last, and 152 a colour, where nine in a row and the steps apart were 184. One insertion,
         * so that nothing comes between them; JP P is the sign DEC B left, OUT keeping the flags. */
        __asm__ volatile("LD BC,15\n\t"
                         "ADD HL,BC\n\t"
                         "LD B,C\n\t"
                         "LD A,B\n\t"
                         "OUT (2),A\n\t"
                         "LD A,(HL)\n\t"
                         "OUT (0CH),A\n\t"
                         "OUT (0CH),A\n\t"
                         "OUT (0CH),A\n\t"
                         "OUT (0CH),A\n\t"
                         "DEC HL\n\t"
                         "OUT (0CH),A\n\t"
                         "DEC B\n\t"
                         "OUT (0CH),A\n\t"
                         "OUT (0CH),A\n\t"
                         "OUT (0CH),A\n\t"
                         "JP P,$-22"
                         : : "H"(pal) : "a", "b", "c", "hl", "cc");
        pending_palette = 0;
        /* The scroll that came with the palette, if one did, now: port A is written below, in this
         * frame. Only in a program that has vc_palette_scroll. */
        __asm__ volatile("\tIFUSED _vc_scroll_pal\n"
                         "\tLD HL,(_vc_scroll_pal)\n"
                         "\tLD A,H\n"
                         "\tOR A\n"
                         "\tJP Z,$+11\n"
                         "\tLD A,L\n"
                         "\tLD (_vc_scroll),A\n"
                         "\tXOR A\n"
                         "\tLD (_vc_scroll_pal+1),A\n"
                         "\tENDIF"
                         :
                         :
                         : "a", "hl", "cc", "memory");
    }
    OUT(P_PPI_B, vc_port_b);
    /* Where the screen starts: vc_scroll in a program that names it (ivagor, zx-pk.ru), FFh, the
     * screen's own place, byte for byte as before in any other. */
    __asm__ volatile("\tIFUSED _vc_scroll\n"
                     "\tLD A,(_vc_scroll)\n"
                     "\tELSE\n"
                     "\tLD A,0FFH\n"
                     "\tENDIF\n"
                     "\tOUT (3),A"
                     :
                     :
                     : "a", "cc");
    vc_on_frame();
}

void vc_wait_until(uint16_t until) {
    while ((int16_t)(uint16_t)(vc_frames - until) < 0) __asm__ volatile("HALT");
}

void vc_wait(uint16_t frames) { vc_wait_until((uint16_t)(vc_frames + frames)); }

/* The 32 KB of the four planes, counted down: a count the compiler unrolls eight stores a step,
 * where comparing the pointer with the end took three instructions a byte. */
void vc_cls(void) {
    volatile uint8_t *p = (volatile uint8_t *)0x8000u;
    for (uint16_t n = 0x8000u; n; n--) *p++ = 0;
}

void vc_mode512(bool on) { vc_port_b = on ? 0x10 : 0x00; }

void vc_palette_nowait(const uint8_t *palette) { pending_palette = palette; }

bool vc_palette_pending(void) { return pending_palette != 0; }

void vc_palette(const uint8_t *palette) {
    pending_palette = palette;
    while (pending_palette) __asm__ volatile("HALT");
}

/* No palette waiting while the scroll is put beside it: a frame between the two stores sets
 * neither, and the frame after them both. */
void vc_palette_scroll_nowait(const uint8_t *palette, uint8_t scroll) {
    pending_palette = 0;
    vc_scroll_pal = (uint16_t)(0x100u | scroll);
    pending_palette = palette;
}

void vc_palette_scroll(const uint8_t *palette, uint8_t scroll) {
    vc_palette_scroll_nowait(palette, scroll);
    while (pending_palette) __asm__ volatile("HALT");
}

static bool vc_up; /* vc_init has been: the console need not */

void vc_init(const uint8_t *palette) {
    vc_up = true;
    vc_silence();
    vc_cls();
    __asm__ volatile("EI");
    vc_palette(palette);
}

/* Written as pointers that walk, one byte after another, so that the four of them -- the screen,
 * the tile and the two counts -- are the four registers the machine has for them. */
void vc_tile(uint8_t cx, uint8_t cy, const uint8_t *tile) {
    volatile uint8_t *p = (volatile uint8_t *)(0x8000u + ((uint16_t)cx << 8) + 248u - (uint16_t)cy * 8u);
    for (uint8_t plane = 4; plane; plane--) {
        for (uint8_t r = 8; r; r--) *p++ = *tile++;
        p += 0x2000u - 8u;
    }
}

void vc_glyph(uint8_t cx, uint8_t cy, uint8_t color, const uint8_t *shape) {
    volatile uint8_t *p = (volatile uint8_t *)(0x8000u + ((uint16_t)cx << 8) + 248u - (uint16_t)cy * 8u);
    /* The shape's top row is the cell's highest address: the rows are written going down. */
    p += 7;
    for (uint8_t bit = 8; bit; bit >>= 1) {
        uint8_t mask = (color & bit) ? 0xFF : 0x00;
        const uint8_t *s = shape;
        for (uint8_t r = 8; r; r--) *p-- = *s++ & mask;
        p += 0x2000u + 8u;
    }
}

void vc_char(uint8_t cx, uint8_t cy, uint8_t color, char ch) {
    int c = (unsigned char)ch;
    if (c >= 'a' && c <= 'z') c -= 0x20;
    if (c < SP_FONT_FIRST || c > SP_FONT_LAST) c = ' ';
    vc_glyph(cx, cy, color, &sp_font8x8[(c - SP_FONT_FIRST) * 8]);
}

void vc_tone(uint16_t divisor) {
    OUT(P_TIMER_CTL, 0x36); /* the first counter, both bytes, mode 3: a square wave */
    OUT(P_TIMER_0, divisor & 0xFF);
    OUT(P_TIMER_0, divisor >> 8);
}

void vc_silence(void) {
    OUT(P_TIMER_CTL, 0x30); /* mode 0 and no count: the output stays low */
}

/* ------------------------------------------------------------------------- */
/* The console of <stdio.h>                                                  */
/* ------------------------------------------------------------------------- */

/* putchar for printf and puts: a cursor on the character grid, a newline a line down, a carriage
 * return the start of the line, a backspace one cell back. The screen does not scroll: past the
 * last row the cursor goes back to the top, and each new line is cleared as it is entered, so what
 * is on the screen is always the last VC_ROWS lines, the newest where the cleared one is. The machine is
 * set up by the first character, if the program has not done so itself (vc_init, with a palette of the sixteen colours as the enum names them). A program that has its
 * own putchar keeps it: this package is a library module, and its definitions give way. */
static uint8_t con_x, con_y;
static bool con_ready;

/* The sixteen colours of the enum, BBGGGRRR. */
static const uint8_t con_palette[16] = {0x00, 0xC0, 0x38, 0xF8, 0x07, 0xC7, 0x3F, 0xFF,
                                        0x1F, 0x14, 0x52, 0xAD, 0x80, 0x1D, 0x03, 0x8F};

static void con_clear_row(uint8_t cy) {
    for (uint8_t cx = 0; cx < VC_COLS; cx++) vc_char(cx, cy, VC_WHITE, ' ');
}

static void con_newline(void) {
    con_x = 0;
    if (++con_y >= VC_ROWS) con_y = 0;
    con_clear_row(con_y);
}

static void con_start(void) {
    if (!con_ready) {
        con_ready = true;
        if (!vc_up) vc_init(con_palette);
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
        if (con_x >= VC_COLS) con_newline();
        vc_char(con_x, con_y, VC_WHITE, (char)c);
        con_x++;
    }
    return (unsigned char)c;
}

/* ------------------------------------------------------------------------- */
/* <conio.h>                                                                 */
/* ------------------------------------------------------------------------- */

void clrscr(void) {
    bool cleared = !vc_up; /* vc_init clears it */
    con_start();
    if (!cleared) vc_cls();
    con_x = con_y = 0;
}

void gotoxy(unsigned char x, unsigned char y) {
    con_start();
    con_x = x;
    con_y = y;
}

void screensize(unsigned char *x, unsigned char *y) {
    *x = VC_COLS;
    *y = VC_ROWS;
}

/* A key's second character, with СС, as the keycaps have it: a digit's or a sign's 10h away (1 and
 * !, : and *, - and =), a letter's 20h, its small one. */
static unsigned char con_shifted(unsigned char k) {
    if (k >= ',' && k <= '?' && k != '0') return k ^ 0x10u;
    if (k >= '@' && k <= '^') return k ^ 0x20u;
    return k;
}

/* What the keys of the first two rows of the matrix type, bit 0 first: ТАБ, ПС, ВК, ЗБ, the arrows;
 * ↖, СТР (nothing), АР2, F1 to F5. The other six rows are the characters 30h to 5Fh in order, but
 * for , - . / at 3Ch to 3Fh, which are their second characters, and 5Fh, the space. */
static const unsigned char con_keys[16] = {'\t', '\n', '\n', CH_DEL, CH_CURS_LEFT, CH_CURS_UP, CH_CURS_RIGHT,
                                           CH_CURS_DOWN, CH_HOME, 0, CH_ESC, 0x81, 0x82, 0x83, 0x84, 0x85};

/* The key held as of the last frame, or -1: the first one found, row 0 and bit 0 first. */
static int con_scan(void) {
    for (uint8_t row = 0; row < 8; row++) {
        uint8_t bits = vc_keys[row];
        if (!bits) continue;
        uint8_t col = 0;
        while (!(bits & 1u)) {
            bits >>= 1;
            col++;
        }
        unsigned char k = row < 2 ? con_keys[row * 8u + col] : (unsigned char)(0x30u + (row - 2u) * 8u + col);
        if (k >= '<' && k <= '?') k -= 0x10; /* , - . / where 3Ch to 3Fh fall */
        if (k == 0x5F) k = ' ';
        if (!k) continue;
        return (vc_mods & VC_SS) ? con_shifted(k) : k;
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

unsigned char kbhit(void) {
    con_start();
    return con_new() >= 0;
}

/* As of the last frame: the keys are read at the frame's interrupt (vc_keys). */
int con_inkey(void) {
    con_start();
    return con_scan();
}

/* The keys are read fifty times a second: a key is believed when two frames running say so. */
char cgetc(void) {
    con_start();
    for (;;) {
        int k = con_new();
        if (k < 0) {
            vc_wait(1);
            continue;
        }
        vc_wait(1);
        if (con_scan() == k) {
            con_taken = k;
            return (char)k;
        }
    }
}

/* stdin is the keyboard, a line at a time, as a terminal gives it: what is typed is shown,
 * ЗБ rubs the last character out, and the line is handed over, its '\n' included, when ВК or ПС
 * is pressed -- so scanf and fgets read from it. */
static char con_line[VC_COLS];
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

/* The timer's 1 500 000 Hz divided by 1500, for five frames. */
void beep(void) {
    con_start();
    vc_tone(1500);
    vc_wait(5);
    vc_silence();
}
