/* pk8000.h -- the board support package for the ПК8000: the "Веста", the "Хобби", the "Сура" --
 * as a header.
 *
 * lib/bsp/pk8000.c is the implementation, which `x80cc --target=pk8000` compiles with the program;
 * lib/crt/pk8000_start.asm the startup. The ROM is not used: the program has the machine to
 * itself, interrupts off and RAM in every window, and BASIC is started afresh when it ends. What
 * the machine gives a program:
 *
 *   the screen    40 characters by 24 lines, as BASIC leaves it: one colour for every character
 *                 and one for the background (pk_color), the characters BASIC's own, KOI-8 --
 *                 Cyrillic from the source shows as it is. Video memory is the RAM under the ROM
 *                 from 0000h: a line every 64 bytes, of which the first 40 are seen (PK_AT); the
 *                 shapes of the characters, 8 bytes each, from 0800h;
 *   the keyboard  a matrix of ten rows, a row chosen by port 82h and read from port 81h, a key
 *                 pressed a 0 (pk_kbd_row);
 *   the sound     the speaker, bit 7 of port 82h;
 *   the RAM       from 4000h, where the program is loaded, to F700h; above it BASIC's variables.
 *
 * putchar writes at a cursor of its own: '\n' a new line, '\r' its start, '\b' a column back, the
 * screen scrolled up past the last line. getchar reads a line, shown as it is typed.
 */
#ifndef X80_BSP_PK8000_H
#define X80_BSP_PK8000_H

#include <stdint.h>

#define PK_COLS 40
#define PK_ROWS 24
#define PK_STRIDE 64 /* the bytes from one line of video memory to the next */
/* The character at column x, line y. */
#define PK_AT(x, y) (((volatile unsigned char *)0)[(unsigned)(y) * PK_STRIDE + (unsigned)(x)])
/* The shape of character c: 8 bytes, the top line first, bit 7 the left (of 40 columns' six
 * points the left six bits: 7 to 2). */
#define PK_GLYPH(c) ((volatile unsigned char *)0x0800 + (unsigned)(unsigned char)(c) * 8u)

/* The colours: 0 and 1 black, then dark and bright pairs -- green 2/3, blue 4/5, cyan 6/7, red
 * 8/9, yellow 10/11, magenta 12/13, grey and white 14/15. */
#define PK_BLACK 0
#define PK_GREEN 3
#define PK_BLUE 5
#define PK_CYAN 7
#define PK_RED 9
#define PK_YELLOW 11
#define PK_MAGENTA 13
#define PK_GREY 14
#define PK_WHITE 15

/* The colour of the characters and of the background, the whole screen's. */
void pk_color(uint8_t ink, uint8_t paper);

/* The other text mode: 32 characters by 24 lines, each 8 points square, a line every 32 bytes from
 * 0000h (PK_AT32), the shapes the same (PK_GLYPH); and colours by groups of eight character codes
 * -- codes 0..7 group 0, 8..15 group 1, and so on to 31 -- each group its own colour of the
 * points and of the background (pk_group_color). putchar does not write it: a program that takes
 * it draws for itself. pk_mode32 sets it up, every group white on black and the screen cleared;
 * pk_mode40 goes back to the 40 columns putchar writes, cleared. */
#define PK_COLS32 32
#define PK_AT32(x, y) (((volatile unsigned char *)0)[(unsigned)(y) * 32u + (unsigned)(x)])
void pk_mode32(void);
void pk_mode40(void);
void pk_group_color(uint8_t group, uint8_t ink, uint8_t paper);
/* The screen cleared, putchar's cursor home. */
void pk_cls(void);
/* putchar's cursor to column x (0..39), line y (0..23). */
void pk_locate(uint8_t x, uint8_t y);

/* Graphics: 256 by 192 dots, cells of 8 by 8 -- 32 by 24 of them -- each of its eight rows of dots
 * two colours of its own, the dots' and the background's. pk_gfx sets it up in the RAM from C000h:
 * every cell its own shape, the dots of cell (x, y) eight bytes at PK_GFX_DOTS(x, y), the top row
 * first, bit 7 the left, and their colours eight bytes at PK_GFX_COLORS(x, y), the dots' colour in
 * bits 3-0 and the background's in 7-4; all black. A program that calls pk_gfx has its zeros and
 * stack below C000h (lib/crt/pk8000_start.asm). putchar does not write it. */
#define PK_GFX_DOTS(x, y) ((volatile unsigned char *)0xC000u + (unsigned)(y) * 256u + (unsigned)(x) * 8u)
#define PK_GFX_COLORS(x, y) ((volatile unsigned char *)0xE000u + (unsigned)(y) * 256u + (unsigned)(x) * 8u)
void pk_gfx(void);
/* Every cell black. */
void pk_gfx_cls(void);
/* A cell: its eight rows of dots and their eight colour bytes. */
void pk_gfx_cell(uint8_t x, uint8_t y, const uint8_t *dots, const uint8_t *colors);
/* A cell in one colour byte for all its rows. */
void pk_gfx_glyph(uint8_t x, uint8_t y, uint8_t color, const uint8_t *dots);
/* Character c, in the machine's font, in colour byte `color`. */
void pk_gfx_char(uint8_t x, uint8_t y, uint8_t color, char c);

/* The frame interrupt, RST 7, fifty times a second: pk_frames_start puts its jump at 0038h -- RAM,
 * as the program has it -- and enables interrupts; from then pk_frames counts the frames. */
extern volatile uint16_t pk_frames;
void pk_frames_start(void);
/* Waits, halted, until pk_frames reaches `until`; and for `frames` frames. */
void pk_wait_until(uint16_t until);
void pk_wait(uint16_t frames);
/* A square wave on the speaker until the low byte of pk_frames is `until`, each half 64 + 24 *
 * loops T-states (lib/crt/pk8000_start.asm); the frames must be counting. */
void pk_beep(uint8_t until, uint16_t loops);

/* The keys of row `row`, 0..9, a bit set for each key held down (the matrix's own 0s inverted):
 *
 *   row 0  0 1 2 3 4 5 6 7         row 5  S T U V W X Y Z
 *   row 1  8 9 , - . : ; /         row 6  РГ (shift), УПР, ГРФ, АЛФ, -, F1, F2, F3
 *   row 2  [ \ ] ~ ^ @ A B         row 7  F4, F5, ESC, ТАБ, СТОП, ВШ, СЕЛ, ВК
 *   row 3  C D E F G H I J         row 8  space, СБР, ВСТ, УДЛ, left, up, down, right
 *   row 4  K L M N O P Q R         row 9  the keypad's arrows and keys
 *
 * bit 0 the first. */
uint8_t pk_kbd_row(uint8_t row);
/* The key held down now as <conio.h>'s cgetc gives it, or -1. */
int pk_inkey(void);

/* The speaker: a square wave of `cycles` periods, each `period` steps of a delay loop long. */
void pk_tone(unsigned period, unsigned cycles);

/* Back to BASIC, started afresh, as exit does. */
void pk_basic(void);

#endif
