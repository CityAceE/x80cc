/* rk86.h -- the board support package for the "Радио-86РК" and its kin -- the "Микроша", the
 * "Апогей БК-01", the "Партнёр-01.01" -- as a header.
 *
 * lib/bsp/rk86.c is the implementation, which `x80cc --target=rk86` (mikrosha, apogey, partner)
 * compiles with the program; lib/crt/<machine>_start.asm the startup. Everything goes through the
 * monitor in the ROM, whose entry points at F800h the four share, as the machines' own programs
 * do. What the machine gives a program:
 *
 *   the screen    64 characters by 25 lines of the monitor's console, shown by the display
 *                 controller from video memory: a frame of 78 by 30 bytes, a line every 78 bytes,
 *                 the visible part at RK_SCREEN -- 77C2h, on the Апогей E2C2h, on the Партнёр
 *                 77BDh;
 *   the keyboard  the monitor's: a key waited for (F803h), whether one is held (F812h), which
 *                 one is held now (F81Bh; the Микроша's monitor has no such entry, and rk_inkey
 *                 asks whether one is held and then waits for it);
 *   the RAM       below 7600h, on the Апогей below E100h; above it the monitor's variables and
 *                 video memory.
 *
 * putchar is the monitor's output of a character (F809h): its control codes work -- 1Fh clears
 * the screen, 0Ch homes the cursor, 08h, 18h, 19h and 1Ah move it, 07h beeps, ESC Y with a line
 * and a column plus 20h each puts it anywhere -- and '\n' is a carriage return and a line feed.
 * getchar reads a line, shown as it is typed, with ЗБ or the left arrow to rub out.
 */
#ifndef X80_BSP_RK86_H
#define X80_BSP_RK86_H

#define RK_COLS 64
#define RK_ROWS 25
/* What differs from one machine of the family to the next, each with -D to give it for another
 * clone -- `--target=rk86 -DRK_SCREEN=0x37C2 -DRK_MONITOR=0xF86C --stack-top=0x3600` -- the
 * program and this package compiled with the same:
 *
 *   RK_SCREEN         the first visible character in video memory, a pointer (a number given
 *                     with -D will do: RK_AT takes either);
 *   RK_STRIDE         the bytes from one line to the next;
 *   RK_MONITOR        the monitor's warm start, where rk_monitor and exit go (0: the Партнёр's,
 *                     told by its ROM's version);
 *   RK_INKEY          the monitor's entry of the key held now (0: there is none, as on the
 *                     Микроша, and rk_inkey asks F812h and waits with F803h);
 *   RK_KEY_BACKSPACE  the code of ЗБ. */
#ifndef RK_SCREEN
#if defined(APOGEY)
#define RK_SCREEN ((unsigned char *)0xE2C2u)
#elif defined(PARTNER)
#define RK_SCREEN ((unsigned char *)0x77BDu)
#elif defined(RK86_16K)
#define RK_SCREEN ((unsigned char *)0x37C2u)
#elif defined(KRISTA)
#define RK_SCREEN ((unsigned char *)0x77C7u)
#else
#define RK_SCREEN ((unsigned char *)0x77C2u)
#endif
#endif
#ifndef RK_STRIDE
#define RK_STRIDE 78
#endif
#ifndef RK_MONITOR
#if defined(MIKROSHA) || defined(KRISTA)
#define RK_MONITOR 0xF89Du
#elif defined(APOGEY)
#define RK_MONITOR 0xF875u
#elif defined(PARTNER)
#define RK_MONITOR 0
#else
#define RK_MONITOR 0xF86Cu
#endif
#endif
#ifndef RK_INKEY
#if defined(MIKROSHA) || defined(KRISTA)
#define RK_INKEY 0
#else
#define RK_INKEY 0xF81Bu
#endif
#endif
/* The character at column x, line y. */
#define RK_AT(x, y) (((unsigned char *)(RK_SCREEN))[(unsigned)(y) * RK_STRIDE + (unsigned)(x)])

/* Keys as the monitor gives them. */
#define RK_KEY_ENTER 0x0D
#define RK_KEY_LEFT 0x08
#define RK_KEY_RIGHT 0x18
#define RK_KEY_UP 0x19
#define RK_KEY_DOWN 0x1A
/* ЗБ, the rubout: 5Fh on the Микроша and the Криста, 7Fh on the others. */
#ifndef RK_KEY_BACKSPACE
#if defined(MIKROSHA) || defined(KRISTA)
#define RK_KEY_BACKSPACE 0x5F
#else
#define RK_KEY_BACKSPACE 0x7F
#endif
#endif

/* One character to the console as the monitor shows it, control codes included ('\n' is a line
 * feed alone here; putchar makes it a carriage return as well). */
void rk_out(unsigned char c);
/* A string through the monitor (F818h), as it is. */
void rk_puts(const char *s);
/* The screen cleared and the cursor home. */
void rk_cls(void);
/* The cursor to column x (0..63), line y (0..24). */
void rk_locate(int x, int y);
/* The beep. */
void rk_beep(void);

/* A key waited for and returned, not shown (F803h). */
int rk_getkey(void);
/* Whether a key is held down now (F812h). */
int rk_kbhit(void);
/* The key held down now, or -1 (F81Bh). */
int rk_inkey(void);

/* Back to the monitor's prompt, as exit does. */
void rk_monitor(void);

/* The keyboard's matrix, read past the monitor: the keys of column `col`, 0..7, a bit set for each
 * held. The column is chosen by its bit clear in one port of the 8255 at RK_PPI, the keys read from
 * another, 0 for held: port A chooses and port B reads at 8000h on the Радио-86РК, ED00h on the
 * Апогей, D900h on the Партнёр, whose columns are
 *
 *   0  HOME СТР АР2 F1 F2 F3 F4 F5      4  @ A B C D E F G
 *   1  ТАБ ПС ВК ЗБ ← ↑ → ↓              5  H I J K L M N O
 *   2  0 1 2 3 4 5 6 7                  6  P Q R S T U V W
 *   3  8 9 : ; , - . /                  7  X Y Z [ \ ] ^ пробел
 *
 * bit 0 the first; port B chooses and port A reads at C000h on the Микроша and the Криста, whose
 * matrix is the other way round -- bit `b` of column `c` is the key at row `b`, place `c` of
 *
 *   0  пробел АР2 ТАБ ПС ВК СТР ← →     4  @ A B C D E F G
 *   1  ↑ ↓ HOME F1 F2 F3 F4 F5          5  H I J K L M N O
 *   2  0 1 2 3 4 5 6 7                  6  P Q R S T U V W
 *   3  8 9 : ; , - . /                  7  X Y Z [ \ ] ^ ЗБ
 *
 * The monitor's keyboard entries choose columns of their own: a program that reads the matrix
 * itself does not call them meanwhile. */
#ifndef RK_PPI
#if defined(APOGEY)
#define RK_PPI 0xED00u
#elif defined(PARTNER)
#define RK_PPI 0xD900u
#elif defined(MIKROSHA) || defined(KRISTA)
#define RK_PPI 0xC000u
#elif !defined(RK86_16K)
#define RK_PPI 0x8000u
#endif
#endif
#ifdef RK_PPI
unsigned char rk_kbd_col(unsigned char col);
#endif

/* The display controller, an 8275: its data register at RK_CRT, its command and status the next.
 * rk_cursor_off moves its cursor off the screen. */
#ifndef RK_CRT
#if defined(APOGEY)
#define RK_CRT 0xEF00u
#elif defined(PARTNER)
#define RK_CRT 0xD800u
#elif defined(MIKROSHA) || defined(KRISTA)
#define RK_CRT 0xD000u
#elif !defined(RK86_16K)
#define RK_CRT 0xC000u
#endif
#endif
#ifdef RK_CRT
void rk_cursor_off(void);
#endif

#ifdef PARTNER
/* The Партнёр's frame interrupt: RST 6, at the end of each frame of the display controller.
 * pt_frames_start puts a jump to its handler at 0030h -- RAM, so the program must not be there:
 * built with --org=100h or above -- and enables interrupts; from then pt_frames counts the frames.
 * pt_wait_until waits, halted, until it reaches `until`; pt_wait for `frames` more. */
extern volatile unsigned int pt_frames;
void pt_frames_start(void);
void pt_wait_until(unsigned int until);
void pt_wait(unsigned int frames);

/* The МЦПГ, the module of colour pseudographics (module 2 of the Партнёр's slots): over the display
 * controller's picture, each character position 4 dots by 8 of its own, a colour for each dot from
 * the module's RAM -- 256 characters, codes 0..127 and, where the attribute has its reverse bit,
 * the second 128. A character's colour 7 is the attribute's -- GPA0 red, GPA1 green, HGLT blue --
 * and where an attribute has GPA0 and GPA1 and not HGLT, PT_ATTR_TEXT, the module shows nothing and
 * the controller's text is seen. An attribute is a byte of video memory, 80h..BFh: shown as a
 * blank, it holds from there to the next one, from line to line; the bytes before the visible part
 * of each line (RK_AT(-3..-1, y)) are a place for it.
 *
 * pt_mcpg_on selects the module and shows it, pt_mcpg_off hides it; pt_mcpg_glyph writes the dots
 * of character `code` (128..255 the second set): 16 bytes, two to a line from the top, each two dots
 * of the line, the left in bits 5-3 and the right in 2-0, a colour each -- bit 0 clear red, bit 1
 * clear green, bit 2 clear blue, so 0 white and 7 the attribute's. The RAM is reached by changing
 * the memory map for a moment: the program and what it passes must be below 8000h. */
void pt_mcpg_on(void);
void pt_mcpg_off(void);
void pt_mcpg_glyph(unsigned char code, const unsigned char *dots);
#define PT_ATTR_TEXT 0x8C
#define PT_ATTR_BLACK 0x80
#define PT_ATTR_BLACK2 0x90 /* the second 128 characters */

/* The module's timer, an 8253 clocked at 2 MHz: a square wave on the speaker of 2 000 000 / divisor
 * Hz from counter 0 (pt_tone), or none (pt_quiet). */
void pt_tone(unsigned int divisor);
void pt_quiet(void);
#endif

#if defined(APOGEY) || defined(MIKROSHA) || defined(KRISTA) || defined(RK86)
/* Time without an interrupt. The Апогей, the Микроша and the Криста have a timer, an 8253 clocked
 * at 1 777 777 Hz like the processor -- at EC00h, at D800h -- one of whose counters rk_clock_start
 * sets counting down, silent (counter 2 on the Апогей, 0 on the others), and rk_frames reads how
 * far it went: the time in fiftieths of a second since. The Радио-86РК has no timer, but its
 * display controller says when a frame has ended (bit 5 of its status, its interrupt request, which
 * rk_clock_start enables and reading clears), and rk_frames counts those. Either way rk_frames must
 * be called often enough -- every 37 ms on a timer, every 20 on the Радио-86РК -- or time is lost.
 * rk_wait_until waits for a time, rk_wait for `frames` more. */
void rk_clock_start(void);
unsigned int rk_frames(void);
void rk_wait_until(unsigned int until);
void rk_wait(unsigned int frames);
#endif

#if defined(APOGEY) || defined(MIKROSHA) || defined(KRISTA)
/* A square wave of 1 777 777 / divisor Hz from the timer's counter that has the speaker -- 0 on
 * the Апогей; 2 on the Микроша and the Криста, let through by bits 1 and 2 of port C of the
 * keyboard's 8255 -- or none (rk_quiet). */
void rk_tone(unsigned int divisor);
void rk_quiet(void);
#endif

#ifdef RK86
/* The Радио-86РК's speaker is the processor's INTE, which EI and DI set and clear: rk_buzz plays
 * a square wave by them, each half 81 + 24 * loops T-states (loops 1 or more), until the low byte
 * of rk_frames is `until`, counting the frames as rk_frames does (lib/crt/rk86_start.asm). */
void rk_buzz(unsigned char until, unsigned int loops);
#endif

#ifdef APOGEY
/* Colour, on the Апогей БК-01Ц: an attribute byte of video memory, 80h..BFh, shown as a blank,
 * colours the characters after it until the next -- GPA0 (bit 2) takes away blue, GPA1 (bit 3)
 * green, HGLT (bit 0) red. The background is black. Interrupts must stay off: the processor's
 * INTE chooses the second half of the font, lines to draw with. */
#define AP_WHITE 0x80
#define AP_YELLOW 0x84
#define AP_CYAN 0x81
#define AP_GREEN 0x85
#define AP_MAGENTA 0x88
#define AP_RED 0x8C
#define AP_BLUE 0x89
#define AP_BLACK 0x8D
#endif

#endif
