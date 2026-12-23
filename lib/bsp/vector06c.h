/* vector06c.h -- the board support package for the Вектор-06Ц.
 *
 * lib/bsp/vector06c.c is the implementation; lib/crt/vector_start.asm the startup, which puts
 * the jump to vc_isr at 0038h. What the machine gives a program:
 *
 *   the screen    256 by 256 dots, sixteen colours out of a palette of 256: four planes of 8 KB at
 *                 8000h, A000h, C000h and E000h, a dot's colour number made of the four planes'
 *                 bits (8, 4, 2, 1). A column of eight dots is one byte of each plane, and the
 *                 planes are addressed by columns, 256 bytes each, the address going UP the screen;
 *   the frame     an interrupt fifty times a second, at the vertical retrace: the machine's clock,
 *                 the keyboard's scan and the palette's writing all happen there;
 *   the timer     three square wave generators, 1.5 MHz divided, on the speaker.
 *
 * main starts with the interrupt disabled and the palette not written: vc_init does both, and from
 * then on vc_frames counts and vc_keys is read. The first character the program prints calls it,
 * with the palette of the colours below, if the program has not.
 */
#ifndef X80_BSP_VECTOR06C_H
#define X80_BSP_VECTOR06C_H

#include <stdbool.h>
#include <stdint.h>

/* The screen in character cells of eight by eight dots. */
#define VC_COLS 32
#define VC_ROWS 32

/* The colours of the palette, as the game's tiles number them. The first eight are the ones the
 * Specialist's colour module has: the bits of the number are the red, green and blue. */
enum {
    VC_BLACK, VC_BLUE, VC_GREEN, VC_CYAN, VC_RED, VC_MAGENTA, VC_YELLOW, VC_WHITE,
    VC_ORANGE, VC_BROWN, VC_GREY, VC_SILVER, VC_NAVY, VC_OLIVE, VC_MAROON, VC_PINK
};

/* Sets everything up, and with the interrupt enabled: the PPI, the screen (cleared), the palette,
 * the timer silent. `palette` is sixteen bytes, BBGGGRRR each. */
void vc_init(const uint8_t *palette);
/* Another palette, sixteen bytes as vc_init's: written at the next frame, and waited for. */
void vc_palette(const uint8_t *palette);
/* The same, not waited for: the program goes on -- drawing, say, into the planes the palette about
 * to be set hides, a triple buffer (ivagor, zx-pk.ru). Its sixteen bytes are read at the frame, and
 * are to stay as they are until then; vc_palette_pending is true until it has been written. A
 * second palette before the frame takes the first one's place. */
void vc_palette_nowait(const uint8_t *palette);
bool vc_palette_pending(void);
/* Where the screen starts, port A: the byte of the planes shown in the bottom line, FFh as it is
 * (ivagor, zx-pk.ru). Written at every frame -- a new value shows from the next one. The BSP's own
 * drawing, vc_tile, vc_glyph and the console, knows nothing of it and keeps to FFh's places. In a
 * program that names it the interrupt is a byte and 6 T-states longer; in any other, as before. */
extern volatile uint8_t vc_scroll;
/* A palette and a scroll together, in the same frame: as vc_palette and vc_palette_nowait, then
 * vc_scroll is `scroll` from that frame on (a triple buffer shown by its palette and its place at
 * once). A second palette before the frame takes the first one's place, scroll and all -- one
 * from vc_palette_nowait too, which then brings the waiting scroll with it. */
void vc_palette_scroll(const uint8_t *palette, uint8_t scroll);
void vc_palette_scroll_nowait(const uint8_t *palette, uint8_t scroll);
/* The screen 512 dots across from the next frame, or 256. At 512 a dot of the 256 is two: the left
 * one's colour is the number the planes of C000h and E000h make (palette entries 0 to 3), the
 * right one's that of 8000h and A000h (entries 0, 4, 8 and 12) -- four colours for any dot when
 * entries 1, 2, 3 are the same as 4, 8, 12. */
void vc_mode512(bool on);

/* Frames since vc_init, fifty a second: a word, read in one instruction, so the interrupt cannot
 * come between its bytes. It wraps after 21 minutes. */
extern volatile uint16_t vc_frames;
/* Its high word, one more each time vc_frames comes round to zero: with it the count goes on for
 * almost three years. Counted only in a program that names it, or vc_frames32. The two words read
 * one after the other may be of different frames; vc_frames32 reads them as one number. */
extern volatile uint16_t vc_frames_hi;
uint32_t vc_frames32(void);
/* Waits until `vc_frames` reaches `until` (a count that is already past counts as reached, up to
 * 32767 frames ago), or for `frames` more. */
void vc_wait_until(uint16_t until);
void vc_wait(uint16_t frames);

/* Called from the frame interrupt, after the keyboard has been scanned: the program's own. */
void vc_on_frame(void);

/* The keyboard as of the last frame: one byte for each of the eight rows of the matrix, a bit
 * set for a key held down; and the three keys that are not in it, VC_SS, VC_US and VC_RUS. */
extern volatile uint8_t vc_keys[9]; /* the eight rows; [8] is the interrupt's own */
extern volatile uint8_t vc_mods;
enum { VC_SS = 1, VC_US = 2, VC_RUS = 4 };

/* Where the keys the game uses are: a row and a mask of the byte. */
enum {
    VC_ROW_ARROWS = 0, /* TAB, ПС, ВК, ЗБ, left, up, right, down: bits 0 to 7 */
    VC_ROW_F = 1,      /* СТР, ... AP2 (bit 2, Esc) ... F1 to F5 */
    VC_ROW_0 = 2,      /* 0 to 7: bits 0 to 7 */
    VC_ROW_8 = 3,      /* 8, 9, :, ;, ',', -, '.', '/' */
    VC_ROW_SPACE = 7   /* X, Y, Z, [, \, ], ^, space (bit 7) */
};
enum {
    VC_KEY_LEFT = 0x10, VC_KEY_UP = 0x20, VC_KEY_RIGHT = 0x40, VC_KEY_DOWN = 0x80, VC_KEY_ENTER = 0x04,
    VC_KEY_ESC = 0x04, VC_KEY_SPACE = 0x80
};

/* Drawing. A tile is thirty-two bytes: the four planes' eight rows each, the plane of 8000h first,
 * the bottom row of each first (the addresses go up the screen). */
void vc_cls(void);
/* The planes vc_cls, vc_glyph, vc_char and the console write, a bit each: bit 0 the plane of E000h,
 * 1 of C000h, 2 of A000h, 3 of 8000h -- as in a colour's number, whose bits they are. All of them to
 * begin with; the others keep what they have. vc_tile writes all four whatever it is. */
extern uint8_t vc_planes;
enum { VC_PLANES_ALL = 0x0F };
void vc_tile(uint8_t cx, uint8_t cy, const uint8_t *tile);
/* An 8 by 8 shape, top row first, high bit left, drawn in `color` on black. */
void vc_glyph(uint8_t cx, uint8_t cy, uint8_t color, const uint8_t *shape);
void vc_char(uint8_t cx, uint8_t cy, uint8_t color, char ch);

/* The timer: a square wave of 1 500 000 / divisor Hz on the speaker, or silence. */
void vc_tone(uint16_t divisor);
void vc_silence(void);

/* The quasi-disk (квазидиск), port 10h: 256 KB more, four pages of 64 KB, 0 to 3, beside the
 * machine's own 64 KB. Two ways to them:
 *
 *   the window    vc_kd_window(page): what the program reads and writes at A000h-DFFFh is the
 *                 page's A000h-DFFFh, 16 KB of its 64, not the screen there (the screen still
 *                 shows the planes of the machine's own memory); VC_KD_OFF puts the memory back;
 *   the copies    vc_kd_read and vc_kd_write: any bytes of a page, any address in it, to and from
 *                 the machine's memory, through the stack (port 10h's stack mode, POP and PUSH
 *                 there), about 25 T-states a byte. The interrupt is off while they copy, and on
 *                 again after it if vc_init has turned it on: a long copy, more than 2 KB or so,
 *                 lets a frame go by uncounted. An odd count reads one byte beyond the last from
 *                 the page, which is harmless, and a write keeps the byte before it as it was.
 *
 * With the window on, the copies go to the window's page at A000h-DFFFh of the machine's memory
 * too. With -mcpu=z80 the same: the Вектор's Z80 boards tell the quasi-disk of the stack's accesses
 * themselves (Emu and VV emulate that, Emu80's Вектор with a Z80 does not). Port 10h cannot be read: the BSP keeps what it wrote, and expects it 0, the loader's, at the
 * start. vc_kd_present tells whether there is a quasi-disk at all: it writes a byte of the screen
 * in the window and sees where it went, both bytes as they were afterwards. */
#define VC_KD_PAGES 4
#define VC_KD_OFF 0xFF
bool vc_kd_present(void);
void vc_kd_window(uint8_t page);
void vc_kd_read(void *to, uint8_t page, uint16_t from, uint16_t n);
void vc_kd_write(uint8_t page, uint16_t to, const void *from, uint16_t n);

/* --target=vector-kd: the program's functions and objects in the quasi-disk's pages too,
 * [[x80::bank(n)]] or by the compiler when the program does not fit below 8000h. While a function
 * in a page runs, the window is on onto its page, and A000h-DFFFh -- two of the screen's planes -- is
 * the page's: this package's drawing switches the window off and back, and code of the program's
 * own that writes the screen there from such a function, or from one it calls, does the same:
 *
 *     uint8_t was = vc_kd_screen();     the window off, and what it was
 *     ... the screen ...
 *     vc_kd_back(was);                  as it was
 *
 * Code in a page must not call these with its own page off for long: it is that page's code that
 * runs, so only common memory's code -- the program's below 8000h, the library, this package --
 * may be between the two. vc_kd_window from code in a page switches its own code away: not there.
 * The copies keep the window as it is. */
uint8_t vc_kd_screen(void);
void vc_kd_back(uint8_t was);

#endif
