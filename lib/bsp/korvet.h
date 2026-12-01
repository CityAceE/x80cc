/* korvet.h -- the board support package for the ПК8020 "Корвет", as a header.
 *
 * lib/bsp/korvet.c is the implementation, which `x80cc --target=korvet` compiles with the program;
 * lib/crt/korvet_start.asm the startup. The program is a boot disk, .kdi, which the ROM loads to
 * 2000h and starts; the ROM is not used after that. What the machine gives a program:
 *
 *   the memory    RAM from 0000h to F7FFh; the program from 2000h, its zeros and stack below
 *                 F800h -- below BF00h, with its code, if it draws (see the graphics below).
 *                 0000h-1FFFh, under the ROM while the program was loaded, is free: the frame
 *                 interrupt's table is at 0000h-001Fh (kv_frames_start), the rest the program's.
 *   the text      64 characters by 16 lines, 8 by 16 dots each, over the graphics: a character's
 *                 dots in the colours 8-15, white as the palette starts. The characters the
 *                 machine's own, KOI-8 -- Cyrillic from the source shows as it is; 80h-BFh lines
 *                 and blocks. KV_AT(x, y) is the character at column x, line y.
 *   the graphics  512 by 256 dots in 8 colours, three planes of 16 K, under the text: lib/bsp
 *                 draws on it with kv_gfx_*; a program can write it itself between kv_gfx_on and
 *                 kv_gfx_off, which put it at C000h -- a byte of 8 dots, KV_GFX(x8, y), bit 7 the
 *                 left -- in the colour of the colour register (KV_COLOR_REG).
 *   the keyboard  a matrix of eight rows and three more, a key pressed a 1 (kv_kbd_row).
 *   the sound     the timer's channel 0 on the speaker (kv_sound, kv_quiet).
 *   the frames    the interrupt at the start of each frame, 50 a second (kv_frames_start).
 *
 * putchar writes at a cursor of its own: '\n' a new line, '\r' its start, '\b' a column back, the
 * screen scrolled up past the last line. getchar reads a line, shown as it is typed.
 */
#ifndef X80_BSP_KORVET_H
#define X80_BSP_KORVET_H

#include <stdbool.h>
#include <stdint.h>

#define KV_COLS 64
#define KV_ROWS 16
/* The character at column x, line y. */
#define KV_AT(x, y) (((volatile unsigned char *)0xFC00u)[(unsigned)(y) * 64u + (unsigned)(x)])

/* The colours of the graphics, as the palette starts: black and the bright ones. */
#define KV_BLACK 0
#define KV_BLUE 1
#define KV_GREEN 2
#define KV_CYAN 3
#define KV_RED 4
#define KV_MAGENTA 5
#define KV_YELLOW 6
#define KV_WHITE 7

/* Entry `index` of the palette, 0..15, to colour `color`, 0..15: bit 0 blue, 1 green, 2 red, 3
 * bright (7 light grey, 15 white). A dot's entry is its colour, 0..7, plus 8 where a character of
 * the text has a dot over it; the program starts with 0..7 black, 9, 10, 11, 12, 13, 14, 15
 * (KV_BLACK..KV_WHITE above) and 8..15 white. */
void kv_palette(uint8_t index, uint8_t color);

/* The text screen cleared, its inversions too, putchar's cursor home. */
void kv_cls(void);
/* putchar's cursor to column x (0..63, or 0..31 with kv_text_wide), line y (0..15). */
void kv_locate(uint8_t x, uint8_t y);

/* How the text looks -- the first 8255's port C, which the machine has for it.
 *
 * kv_text_inverse: what is written from now on -- by putchar, printf, KV_AT -- inverted (true) or
 * not; what is on the screen keeps its own. The inversion goes with the character as the console
 * scrolls, and kv_cls clears it.
 *
 * kv_text_wide: 32 characters a line, each twice as wide; the screen shows the characters at the
 * even columns, KV_AT(2 * x, y), and putchar, kv_locate and screensize go by 32 columns.
 *
 * kv_text_font: the ROM's second font of 256 characters (1), or its first, KOI-8 (0, as the
 * program starts). The second is GOST's "main" encoding: the letters where ISO 8859-5 has them
 * (-fexec-charset=ISO-8859-5), lines and blocks at 80h-AFh. */
void kv_text_inverse(bool on);
void kv_text_wide(bool on);
void kv_text_font(uint8_t font);

/* Graphics. kv_gfx_on puts the screen at C000h-FFFFh, with interrupts off, until kv_gfx_off:
 * there a byte is 8 dots of a row, KV_GFX(x8, y), x8 0..63 and y 0..255, bit 7 the left, and
 * what a write does is the colour register's: with KV_COLOR_REG = KV_PAINT(c), the dots of the
 * byte written that are 1 become colour c, the rest are left as they were. In between the
 * keyboard, the text screen and the devices are not where they were, and nothing but RAM below
 * BF00h is: the code, the stack, the data. A program that calls any kv_gfx_* function is built so
 * (lib/crt/korvet_start.asm). */
void kv_gfx_on(void);
void kv_gfx_off(void);
#define KV_GFX(x8, y) (((volatile unsigned char *)0xC000u)[(unsigned)(y) * 64u + (unsigned)(x8)])
#define KV_COLOR_REG (*(volatile unsigned char *)0xBFBFu)
#define KV_PAINT(c) ((uint8_t)(0x80u | ((unsigned)(c) & 7u) << 1))
#define KV_WIDTH 512
#define KV_HEIGHT 256

/* The whole graphics screen in one colour. */
void kv_gfx_cls(uint8_t color);
/* The dot at x (0..511), y (0..255) in colour `color`. */
void kv_gfx_plot(unsigned x, uint8_t y, uint8_t color);
/* A box of whole bytes: columns x8 to x8 + w8 - 1 (each 8 dots), rows y to y + h - 1. */
void kv_gfx_fill(uint8_t x8, uint8_t y, uint8_t w8, uint8_t h, uint8_t color);
/* A picture of w8 bytes a row and h rows at column x8, row y: its 1s in colour `ink`, its 0s in
 * `paper` -- or left as they are, if paper is KV_CLEAR. */
#define KV_CLEAR 0xFF
void kv_gfx_bitmap(uint8_t x8, uint8_t y, uint8_t w8, uint8_t h, const uint8_t *bits, uint8_t ink,
                   uint8_t paper);

/* Cells of 16 by 8 dots, 32 across and 32 down: the 8 by 8 pictures of the machines with square
 * dots, drawn twice as wide -- the Корвет's dots are narrow, and so they keep their shape -- each
 * row's dots in a colour and the rest of the row black. kv_tile: eight rows of two bytes, the
 * colour (0..7) and the dots, bit 7 the left; kv_glyph: eight bytes of dots, all in `color`;
 * kv_char: character c of the board support packages' 8x8 font (lib/bsp/font8x8.c: 20h-5Fh, small
 * Latin letters as capitals, anything else as '?'). kv_tile and kv_glyph are written in assembly
 * (lib/crt/korvet_start.asm), some 1500 T-states a cell. */
#define KV_CELL_COLS 32
#define KV_CELL_ROWS 32
void kv_tile(uint8_t cx, uint8_t cy, const uint8_t *art);
void kv_glyph(uint8_t cx, uint8_t cy, uint8_t color, const uint8_t *dots);
void kv_char(uint8_t cx, uint8_t cy, uint8_t color, char c);

/* The keys of row `row`, a bit set for each key held down:
 *
 *   row 0  @ A B C D E F G          row 5  8 9 : ; , - . /
 *   row 1  H I J K L M N O          row 6  ВК, СТРН, СТОП, ВЗ, ИЗ, ЗБ, ТАБ, space
 *   row 2  P Q R S T U V W          row 7  РГ, АЛФ, ГРФ, ПРФ, СЕЛ, УПР, ФКС, РГ
 *   row 3  X Y Z [ \ ] ^ _          row 8  keypad 0, 1, down, 3, left, 5, right, 7
 *   row 4  0 1 2 3 4 5 6 7          row 9  up, keypad 9, -, -, -, -, keypad ., -
 *                                   row 10 F1, F2, F3, F4, F5
 *
 * bit 0 the first. */
uint8_t kv_kbd_row(uint8_t row);
/* The key held down now as <conio.h>'s cgetc gives it, or -1. */
int kv_inkey(void);

/* The frame interrupt: kv_frames_start sets the interrupt controller to call 0010h at the start of
 * each frame, puts a jump to its handler there and enables interrupts; from then kv_frames counts
 * the frames, 50 a second. kv_irq says whether they are counted: kv_gfx_off enables interrupts
 * again only then. */
extern volatile uint16_t kv_frames;
extern volatile uint8_t kv_irq;
void kv_frames_start(void);
/* Waits, halted, until kv_frames reaches `until`; and for `frames` frames. */
void kv_wait_until(uint16_t until);
void kv_wait(uint16_t frames);
/* Without the interrupt: waits for the next frame to begin, watching the frame's signal. */
void kv_wait_frame(void);

/* The speaker: a square wave from the timer's channel 0, of 2 MHz / divider -- 2000 is 1 kHz --
 * until kv_quiet. */
void kv_sound(uint16_t divider);
void kv_quiet(void);

#endif
