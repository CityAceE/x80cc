/* specialist.h -- the board support package for the "Специалист", as a header.
 *
 * lib/bsp/specialist.c is the implementation, which `x80cc --target=specialist` compiles with
 * the program.
 */
#ifndef X80_BSP_SPECIALIST_H
#define X80_BSP_SPECIALIST_H

/* The screen: 48 columns of eight pixels by 256 rows, addressed by column. */
#define SP_COLS 48
#define SP_ROWS 32
#define SP_VIDEO 0x9000u
#define SP_COLUMN_STRIDE 0x100u
#define SP_COLUMN_HEIGHT 256

/* Colours of the eight-colour module (RG0B, a zero bit switches a channel on). A colour is an
 * attribute of a whole video byte -- eight pixels of one row -- and is the one set when the
 * byte was written; the background is always black. */
#define SP_WHITE 0x00
#define SP_YELLOW 0x10
#define SP_MAGENTA 0x40
#define SP_RED 0x50
#define SP_CYAN 0x80
#define SP_GREEN 0x90
#define SP_BLUE 0xC0
#define SP_BLACK 0xD0

/* Keys of the bottom row of the matrix, as bits of what sp_kbd_row(5) returns. */
#define SP_KEY_UP 0x200u
#define SP_KEY_DOWN 0x100u
#define SP_KEY_ESC 0x040u
#define SP_KEY_SPACE 0x020u
#define SP_KEY_LEFT 0x010u
#define SP_KEY_RIGHT 0x004u
#define SP_KEY_ENTER 0x001u

/* The PPI as the keyboard and the colour module need it: port A and the low half of port C
 * in, port B and the high half of port C out. Programming the PPI clears port C -- the colour
 * -- so it is done once, at the start. */
void sp_init(void);

/* The colour the following writes to video memory take. */
void sp_color(unsigned char color);

/* To the monitor in ROM, its prompt: where exit and main's return go too (lib/crt/spec_start.asm).
 * C800h, the monitor's entry; -DSP_MONITOR=ADDR names another. SP_EXITS_TO_MONITOR says so to a
 * program that would do it itself with an older x80cc, whose exit was a HALT. */
[[noreturn]] void sp_monitor(void);
#define SP_EXITS_TO_MONITOR 1
/* The Specialist-MX2: into mode 0, its own -- RAM from 0x0000 to 0xFFDF, the devices at 0xFFE0 --
 * and the keyboard, the colour port and the speaker looked for there from now on. What only the
 * MX2 has, the sixteen colours of its latch at 0xFFF8 among them, is there in this mode. */
void sp_mx2_enter(void);

/* The keys held down in one row of the matrix, 0 the top one: twelve bits, bit 11 the
 * leftmost column, bit 0 the rightmost. */
unsigned sp_kbd_row(int row);

/* Whether НР, the second-character key, is held (it is not in the matrix). */
int sp_nr(void);

/* The character of the key held down now, or -1 (sp_keymap in specialist.c); and the next key
 * pressed, waited for, one character a press. */
int sp_scan_key(void);
int sp_getkey(void);

/* One character back on the screen, rubbed out. */
void sp_backspace(void);

/* A tone on the speaker: `cycles` half-periods of `period` delay steps each. */
void sp_beep(unsigned period, unsigned cycles);

/* What some machines have added and the plain one has not.
 *
 * The frame interrupt, fifty a second, RST 7, where the frame pulse is wired to the processor's
 * interrupt -- never on a machine whose start-up system is switched by INTE, EI and DI, which
 * this enables. sp_frames_start puts a jump to its handler at 0038h, which a program that calls it
 * keeps free (lib/crt/spec_start.asm), and enables interrupts; from then sp_frames counts the
 * frames. sp_wait_until waits, halted, until it reaches `until`; sp_wait for `frames` more. Exit
 * disables interrupts again, before the monitor. */
extern volatile unsigned int sp_frames;
void sp_frames_start(void);
void sp_wait_until(unsigned int until);
void sp_wait(unsigned int frames);

/* The timer, a КР580ВИ53 at E000h as on the SP580 -- at FFECh on the MX2, in its own modes
 * (sp_mx2_enter) -- its counters clocked at 2 MHz, counter 2 by counter 1's output. On the MX2
 * call sp_mx2_enter first: its timer is at F7ECh in mode 3, the plain Specialist's, which it
 * starts in (mirrored through F000h-F7FFh), and at FFECh alone in its own modes, and E000h is
 * RAM there; these use E000h until
 * sp_mx2_enter, and without it the voices and the clock are silent.
 * sp_clock_start makes the two a clock: counter 1 falls fifty times a second and counter 2 counts
 * the falls, so that sp_clock is the time in fiftieths of a second since, kept by the timer
 * itself -- read it when it suits. It says whether there is a timer: without one, false, and
 * sp_clock means nothing. sp_clock_wait waits for `frames` more. */
bool sp_clock_start(void);
unsigned int sp_clock(void);
void sp_clock_wait(unsigned int frames);
/* A square wave of 2 000 000 / divisor Hz from counter 0 on the speaker -- 2000 is 1 kHz -- or
 * none (sp_quiet), the speaker sp_beep's again. On the SP580 counter 2's output gates the tone:
 * these keep it open, and so does the clock while sp_clock is read.
 *
 * The MX2 hears counter 2 too -- the speaker is PC5 xor not(OUT0 or OUT2) -- and counter 1 clocks
 * counter 2: so either two voices and no clock, or one voice and the clock, the program's choice.
 *   two voices    sp_tone and sp_tone2 (2 000 000 / divisor Hz from counter 2, counter 1 halving
 *                 the clock for it; to an even divisor), sp_quiet and sp_quiet2. sp_tone2 is
 *                 false and does nothing once sp_clock_start has made counters 1 and 2 a clock,
 *                 and where there is no timer.
 *   one voice     sp_clock_start, then sp_tone and sp_quiet; sp_clock_start stops a second
 *   and a clock   voice that was playing.
 * The two voices are mixed by gates, not added: a louder one masks the other, and a note
 * against itself in opposite phase is silence. On the SP580 counter 2 gates counter 0 instead,
 * and sp_tone2 chops the first voice rather than sounding a second. */
void sp_tone(unsigned int divisor);
void sp_quiet(void);
bool sp_tone2(unsigned int divisor);
void sp_quiet2(void);

/* The AY-3-8910 at ports 14h (data) and 15h (the register), where one is fitted -- without it
 * the ports are memory, 1414h and 1515h, and these write there. sp_ay sets register `reg`,
 * sp_ay_read reads it; its clock is 1.7734 MHz, a tone of f Hz a period of 110 837 / f. With two,
 * TurboSound, sp_ay_chip chooses which the others go to, 0 or 1. sp_ay_quiet silences the chip:
 * tone and noise off, volume 0. */
void sp_ay(unsigned char reg, unsigned char value);
unsigned char sp_ay_read(unsigned char reg);
void sp_ay_chip(unsigned char chip);
void sp_ay_quiet(void);

void sp_cls(void);
void sp_draw_char(int cx, int cy, char ch);
void sp_draw_text(int cx, int cy, const char *s);
void sp_scroll(void);
void sp_locate(int cx, int cy);
void sp_newline(void);
void sp_putc(char ch);
void sp_puts(const char *s);
void sp_putint(int v);
void sp_puthex(unsigned v);

#endif
