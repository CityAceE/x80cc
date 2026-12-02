/* sms.h -- the board support package for the Sega Master System, as a header.
 *
 * lib/bsp/sms.c is the implementation, which `x80cc --target=sms` compiles with the program;
 * lib/crt/sms_start.asm the startup. The program is a cartridge, .sms: its code in the
 * cartridge's ROM from 0000h, 32 K with no mapper, which the console starts. There is no ROM of
 * routines: the program drives the chips, through these functions or their ports. What the
 * console gives it:
 *
 *   the memory    the cartridge at 0000h-7FFFh, the RAM at C000h-DFFFh: the variables at its top
 *                 (below DFF0h), those with initial values copied there by the startup, the stack
 *                 below them, the heap from C000h.
 *   the screen    the video chip in mode 4, with 16 K of its own memory: 32 by 24 cells of 8 by 8
 *                 dots on the screen (28 rows in memory, the screen scrolls through them), each
 *                 naming one of 448 tiles; a tile is 8 by 8 dots of four bits, a dot's value one
 *                 of sixteen colours of the palette. 64 sprites of a tile each, from the second
 *                 palette. The startup sets the palette to the colours below.
 *   the joypads   two of a direction and two buttons each, and the Pause button on the console.
 *   the sound     the SN76489: three tones and a noise, each its own volume.
 *   the time      the video chip's interrupt at the end of each picture, 60 a second (50 on a
 *                 European console): sms_frames, and the program's own sms_on_frame.
 *
 * putchar writes at a cursor of its own in the 8x8 font of lib/bsp/font8x8.c, white: '\n' a new
 * line, '\r' its start, '\b' a column back, the screen scrolled up past the last line. Its
 * characters are tiles 20h-5Fh, made when the first is printed (or the screen cleared): a program
 * that prints keeps its own tiles out of those. There is no keyboard: <conio.h>'s keys are the
 * first joypad's (con_inkey, cgetc), and getchar gives them one press at a time, not shown.
 */
#ifndef X80_BSP_SMS_H
#define X80_BSP_SMS_H

#include <stdbool.h>
#include <stdint.h>

/* The screen in cells; the rows the cells' table has. */
#define SMS_COLS 32
#define SMS_ROWS 24
#define SMS_ROWS_ALL 28

/* The palette the startup sets, for the background and again for the sprites: the eight colours by
 * their blue, green and red bits; then grey and the same darker, and light grey. */
enum {
    SMS_BLACK, SMS_BLUE, SMS_GREEN, SMS_CYAN, SMS_RED, SMS_MAGENTA, SMS_YELLOW, SMS_WHITE,
    SMS_GREY, SMS_DARK_BLUE, SMS_DARK_GREEN, SMS_DARK_CYAN, SMS_DARK_RED, SMS_DARK_MAGENTA,
    SMS_DARK_YELLOW, SMS_LIGHT_GREY
};
/* A colour of the chip: each of red, green and blue 0..3. */
#define SMS_RGB(r, g, b) ((uint8_t)((r) | (g) << 2 | (b) << 4))
/* Colour `index` of the palette, 0..15 the background's, 16..31 the sprites'. */
void sms_color(uint8_t index, uint8_t rgb);

/* ------------------------------------------------------------------------- */
/* The video chip                                                            */
/* ------------------------------------------------------------------------- */

/* Its registers. */
void sms_vdp_reg(uint8_t reg, uint8_t v);
/* Its memory: the address for writing, then a byte each sms_vram_put. The address is two writes to
 * the control port, which the frame interrupt must not come between: made with the interrupts off.
 * While the picture is drawn, the chip takes a byte of data only every 29 T-states or so and drops
 * what comes sooner: sms_vram_put is a call apart from the next, as are the loops here. */
void sms_vram_at(uint16_t vram);
void sms_vram_put(uint8_t v);
void sms_vram_write(uint16_t vram, const void *src, uint16_t n);
void sms_vram_fill(uint16_t vram, uint8_t v, uint16_t n);

/* Tile `n` (0..447): 32 bytes, each row's four bit planes in turn, bit 7 the left dot. Or a shape
 * of 8 bytes, top row first, bit 7 the left dot, in colour `ink` on `paper`. */
#define SMS_TILES 0x0000u
void sms_tile(uint16_t n, const uint8_t *data);
void sms_tile_shape(uint16_t n, const uint8_t *shape, uint8_t ink, uint8_t paper);

/* Cell (cx, cy) of the screen showing `name`: a tile's number and these. The rows as the screen
 * shows them, its scrolling by the console counted. */
#define SMS_NAMES 0x3800u
enum { SMS_FLIP_X = 0x200, SMS_FLIP_Y = 0x400, SMS_SPRITE_PALETTE = 0x800, SMS_IN_FRONT = 0x1000 };
void sms_cell(uint8_t cx, uint8_t cy, uint16_t name);
/* The screen cleared, every cell tile 0 (blank as the startup left it), the scrolling undone. */
void sms_cls(void);

/* Sprite `n` (0..63) at dot (x, y) of the screen, tile `tile` (0..255); the table ends before
 * sprite `n`, which the chip shows none from. */
#define SMS_SPRITES 0x3F00u
void sms_sprite(uint8_t n, uint8_t x, uint8_t y, uint8_t tile);
void sms_sprites_end(uint8_t n);

/* The font's shape of character c (lib/bsp/font8x8.c: 20h-5Fh, the small Latin letters as
 * capitals, anything else as a space), eight bytes, as sms_tile_shape takes it. */
const uint8_t *sms_glyph(char c);

/* Shapes drawn in colours, as on the machines whose screens are bits: cell (cx, cy) showing
 * `shape` -- eight bytes, top row first, bit 7 the left -- in colour `ink` on black, or blank for
 * ink 0. The tile of each shape and ink is made the first time they are drawn, from SMS_DRAW_FIRST
 * up, and found again by a hash of the two (the shape by its address: a shape is drawn from where
 * it lies, not from a copy). They are forgotten when the screen is cleared (sms_cls), or by
 * sms_draw_reset; till then 127 pairs at most, and a new pair past them is drawn blank.
 * sms_draw_char draws a character of the font so. */
#define SMS_DRAW_FIRST 0x60u
#define SMS_DRAW_LAST 0x1BFu
/* The first tile sms_draw makes, SMS_DRAW_FIRST unless the program keeps tiles of its own there:
 * set before the first sms_draw (or with sms_draw_reset after). */
extern uint16_t sms_draw_from;
void sms_draw(uint8_t cx, uint8_t cy, uint8_t ink, const uint8_t *shape);
void sms_draw_char(uint8_t cx, uint8_t cy, uint8_t ink, char c);
void sms_draw_reset(void);

/* ------------------------------------------------------------------------- */
/* The joypads and the time                                                  */
/* ------------------------------------------------------------------------- */

/* What is held now on the first joypad, or the second, a bit for each. */
enum { SMS_UP = 1, SMS_DOWN = 2, SMS_LEFT = 4, SMS_RIGHT = 8, SMS_BUTTON1 = 16, SMS_BUTTON2 = 32 };
uint8_t sms_joypad(void);
uint8_t sms_joypad2(void);
/* Set when the Pause button is pressed: the program clears it once seen. */
extern volatile uint8_t sms_paused;

/* The frames, from the start; and the waits, halted, until sms_frames reaches `until`, and for
 * `frames` frames. */
extern volatile uint16_t sms_frames;
void sms_wait_until(uint16_t until);
void sms_wait(uint16_t frames);
/* Called from the frame interrupt: the program's own, if it defines one -- the music, say. */
void sms_on_frame(void);
/* The interrupt's handler, which the startup jumps to from 0038h. */
void sms_isr(void);

/* ------------------------------------------------------------------------- */
/* The sound                                                                 */
/* ------------------------------------------------------------------------- */

/* Channel `ch` (0..2) a tone of 3579545 / (32 * n) Hz (n 1..1023) at volume `volume` (0 quiet, 15
 * the loudest). The noise, channel 3: `mode` 0..7 (bit 2 white, else periodic; 0..2 the rate,
 * 3 channel 2's). All four quiet. */
void sms_tone(uint8_t ch, uint16_t n, uint8_t volume);
void sms_noise(uint8_t mode, uint8_t volume);
void sms_quiet(void);

#endif
