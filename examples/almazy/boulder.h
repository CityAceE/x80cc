/* boulder.h -- «Алмазы», a game after Boulder Dash for the "Специалист", the "Вектор-06Ц", the
 * ПК-01 «Львов», the ZX Spectrum 48, the ПК8000, the Корвет and others, in C.
 *
 * What the files share: the cave and its cells, the tiles, the sound, and the budget of a tick.
 * The machines differ in the size of the screen, its colours, and what keeps time: the Specialist
 * and the Lviv have no timer, and the game counts the T-states of its work (main.c, sound.c,
 * beeper.asm, beeper_lviv.asm); the Vector has a frame interrupt, and the game waits for it
 * (vector.c), and so have the Spectrum and the ПК8000 (frames.c). Built for the Vector with
 * VECTOR06C defined, for the Lviv with LVIV, for the Spectrum with ZX_SPECTRUM, for the ПК8000 with
 * PK8000; SPECIALIST is defined here for the rest. NARROW_SCREEN is the screen of 32 cells across
 * the Vector, the Lviv, the Spectrum and the ПК8000 share, and the caves made for it; ROWS_24 the
 * Spectrum's and the ПК8000's 24 rows of them; FRAME_CLOCK the way of keeping time of the Vector,
 * the Spectrum and the ПК8000; CAVE_PALETTES the Lviv's and the Океан's four colours chosen for
 * each cave.
 *
 *   caves.c   the caves: each a seed for a random fill and a few drawing commands, as the
 *             original stores them, so that a cave is tens of bytes rather than 880
 *   game.c    what happens in a cave: falling, rolling, the player, fireflies and butterflies,
 *             the amoeba, the magic wall, explosions
 *   tiles.c   the 8x8 pictures, with a colour for each of their eight rows, and drawing
 *   sound.c   the effects, played in what is left of each tick
 *   main.c    the title, the status line, the loop and its pacing
 *   beeper.asm  the three routines whose length in T-states is what they are for
 */
#ifndef BOULDER_H
#define BOULDER_H

#include <stdbool.h>
#include <stdint.h>

/* ------------------------------------------------------------------------- */
/* The machine                                                               */
/* ------------------------------------------------------------------------- */

/* CP/M is a terminal's. */
#if defined(X80_TARGET_CPM) && !defined(CPM_TERM)
#define CPM_TERM
#endif

#if defined(VECTOR06C)
#define NARROW_SCREEN
#define FRAME_CLOCK
#include "../../lib/bsp/vector06c.h"

/* The screen, in cells of 8 by 8 dots, and the colours: sixteen, of which the tiles use these. */
#define SCREEN_COLS VC_COLS
#define COL_BLACK VC_BLACK
#define COL_BLUE VC_BLUE
#define COL_GREEN VC_GREEN
#define COL_CYAN VC_CYAN
#define COL_RED VC_RED
#define COL_MAGENTA VC_MAGENTA
#define COL_YELLOW VC_YELLOW
#define COL_WHITE VC_WHITE
#define COL_ORANGE VC_ORANGE
#define COL_BROWN VC_BROWN
#define COL_GREY VC_GREY
#define COL_SILVER VC_SILVER
#define COL_NAVY VC_NAVY
#define COL_OLIVE VC_OLIVE
#define COL_MAROON VC_MAROON
#define COL_PINK VC_PINK
#elif defined(ZX_SPECTRUM)
#define NARROW_SCREEN
#define ROWS_24
#define FRAME_CLOCK
#include "../../lib/bsp/zx.h"

/* Eight colours and bright: an attribute for each character cell, so a picture has one colour
 * (tiles.c) -- the text its own, bright. */
#define SCREEN_COLS ZX_COLS
#define COL_BLACK ZX_BLACK
#define COL_BLUE ZX_BLUE
#define COL_GREEN ZX_GREEN
#define COL_CYAN ZX_CYAN
#define COL_RED ZX_RED
#define COL_MAGENTA ZX_MAGENTA
#define COL_YELLOW ZX_YELLOW
#define COL_WHITE ZX_WHITE
#define COL_ORANGE ZX_YELLOW
#define COL_BROWN ZX_RED
#define COL_GREY ZX_CYAN
#define COL_SILVER ZX_WHITE
#define COL_NAVY ZX_BLUE
#define COL_OLIVE ZX_GREEN
#define COL_MAROON ZX_RED
#define COL_PINK ZX_MAGENTA
#elif defined(PK8000)
#define NARROW_SCREEN
#define ROWS_24
#define FRAME_CLOCK
#include "../../lib/bsp/pk8000.h"

/* Graphics of 256 by 192, two colours for each row of a cell's eight dots (tiles.c): the pictures
 * in their sixteen colours, the text in these -- the bright of the machine's pairs. */
#define SCREEN_COLS 32
#define COL_BLACK PK_BLACK
#define COL_BLUE PK_BLUE
#define COL_GREEN PK_GREEN
#define COL_CYAN PK_CYAN
#define COL_RED PK_RED
#define COL_MAGENTA PK_MAGENTA
#define COL_YELLOW PK_YELLOW
#define COL_WHITE PK_WHITE
#define COL_ORANGE 10
#define COL_BROWN 8
#define COL_GREY PK_GREY
#define COL_SILVER PK_GREY
#define COL_NAVY 4
#define COL_OLIVE 2
#define COL_MAROON 8
#define COL_PINK PK_MAGENTA
#elif defined(KORVET)
#define NARROW_SCREEN
#define FRAME_CLOCK
#include "../../lib/bsp/korvet.h"

/* The Корвет: 512 dots by 256 in eight colours, its dots narrow -- a cell of the cave is 16 dots
 * by 8 (korvet.h, kv_tile), 32 of them across and 32 down, as on the Vector; each row of a picture
 * in its colour of the eight. The colours the eight do not have, the nearest of them. */
#define SCREEN_COLS KV_CELL_COLS
#define COL_BLACK KV_BLACK
#define COL_BLUE KV_BLUE
#define COL_GREEN KV_GREEN
#define COL_CYAN KV_CYAN
#define COL_RED KV_RED
#define COL_MAGENTA KV_MAGENTA
#define COL_YELLOW KV_YELLOW
#define COL_WHITE KV_WHITE
#define COL_ORANGE KV_YELLOW
#define COL_BROWN KV_RED
#define COL_GREY KV_CYAN
#define COL_SILVER KV_WHITE
#define COL_NAVY KV_BLUE
#define COL_OLIVE KV_GREEN
#define COL_MAROON KV_RED
#define COL_PINK KV_MAGENTA
#elif defined(OKEAN)
#define NARROW_SCREEN
#define FRAME_CLOCK
#define CAVE_PALETTES
#include "../../lib/bsp/okean.h"
#include <stdlib.h>

/* The Океан-240: 256 dots by 256 in four colours at once, as on the Lviv -- black and three, one
 * of the machine's palettes, chosen for each cave (frames.c): the pictures are drawn in the eight,
 * and each shows as the nearest of the three. */
#define SCREEN_COLS OK_COLS
#define COL_BLACK OK_BLACK
#define COL_BLUE OK_BLUE
#define COL_GREEN OK_GREEN
#define COL_CYAN OK_CYAN
#define COL_RED OK_RED
#define COL_MAGENTA OK_MAGENTA
#define COL_YELLOW OK_YELLOW
#define COL_WHITE OK_WHITE
#define COL_ORANGE OK_YELLOW
#define COL_BROWN OK_RED
#define COL_GREY OK_CYAN
#define COL_SILVER OK_WHITE
#define COL_NAVY OK_BLUE
#define COL_OLIVE OK_GREEN
#define COL_MAROON OK_RED
#define COL_PINK OK_MAGENTA
#elif defined(MSX)
#define NARROW_SCREEN
#define ROWS_24
#define FRAME_CLOCK
#include "../../lib/bsp/msx.h"

/* The MSX: SCREEN 2, 256 by 192, two colours for each row of a cell's eight dots, as on the ПК8000
 * (tiles.c) -- the video chip's fifteen. The text in these, the bright ones. */
#define SCREEN_COLS 32
#define COL_BLACK MSX_BLACK
#define COL_BLUE MSX_LIGHT_BLUE
#define COL_GREEN MSX_LIGHT_GREEN
#define COL_CYAN MSX_CYAN
#define COL_RED MSX_LIGHT_RED
#define COL_MAGENTA MSX_MAGENTA
#define COL_YELLOW MSX_LIGHT_YELLOW
#define COL_WHITE MSX_WHITE
#define COL_ORANGE MSX_DARK_YELLOW
#define COL_BROWN MSX_DARK_RED
#define COL_GREY MSX_GREY
#define COL_SILVER MSX_GREY
#define COL_NAVY MSX_DARK_BLUE
#define COL_OLIVE MSX_DARK_GREEN
#define COL_MAROON MSX_DARK_RED
#define COL_PINK MSX_MAGENTA
#elif defined(MASTER_SYSTEM)
#define NARROW_SCREEN
#define ROWS_24
#define FRAME_CLOCK
#include "../../lib/bsp/sms.h"

/* The Master System: 32 by 24 cells, each a tile of 8 by 8 dots in sixteen colours -- each picture
 * a tile of its own, from TILE_BASE, each row its colour (tiles.c); the palette the RGBI of the
 * sixteen-colour pictures (frames.c, sms_palette_rgbi), so the colours are those numbers, and the
 * text is drawn in them by sms_draw. */
#define SCREEN_COLS 32
#define TILE_BASE 0x60u
#define COL_BLACK 0
#define COL_BLUE 9
#define COL_GREEN 10
#define COL_CYAN 11
#define COL_RED 12
#define COL_MAGENTA 13
#define COL_YELLOW 14
#define COL_WHITE 15
#define COL_ORANGE 14
#define COL_BROWN 6
#define COL_GREY 8
#define COL_SILVER 7
#define COL_NAVY 1
#define COL_OLIVE 2
#define COL_MAROON 4
#define COL_PINK 13
#elif defined(PARTNER)
#define NARROW_SCREEN
#define ROWS_24
#define FRAME_CLOCK
#include "../../lib/bsp/rk86.h"

/* The Партнёр with its МЦПГ: a cell of the cave is two of the module's characters, 4 dots by 8, a
 * colour for each dot -- the eight of the module, which these are the codes of (a bit clear for each
 * of red, green and blue; 7 is the attribute's black). The text is the display controller's own,
 * in its one colour (tiles.c). */
#define SCREEN_COLS 32
#define COL_BLACK 7
#define COL_BLUE 3
#define COL_GREEN 5
#define COL_CYAN 1
#define COL_RED 6
#define COL_MAGENTA 2
#define COL_YELLOW 4
#define COL_WHITE 0
#define COL_ORANGE COL_YELLOW
#define COL_BROWN COL_RED
#define COL_GREY COL_WHITE
#define COL_SILVER COL_WHITE
#define COL_NAVY COL_BLUE
#define COL_OLIVE COL_GREEN
#define COL_MAROON COL_RED
#define COL_PINK COL_MAGENTA
#elif defined(APOGEY)
#define NARROW_SCREEN
#define ROWS_24
#define FRAME_CLOCK
#include "../../lib/bsp/rk86.h"

/* The Апогей БК-01Ц: its own font, in ROM, and eight colours for the characters on black, each
 * chosen by an attribute before it -- a cell of the cave is the attribute and a character of the
 * font (tiles.c). These are the attributes. */
#define SCREEN_COLS 32
#define COL_BLACK AP_BLACK
#define COL_BLUE AP_BLUE
#define COL_GREEN AP_GREEN
#define COL_CYAN AP_CYAN
#define COL_RED AP_RED
#define COL_MAGENTA AP_MAGENTA
#define COL_YELLOW AP_YELLOW
#define COL_WHITE AP_WHITE
#define COL_ORANGE AP_YELLOW
#define COL_BROWN AP_RED
#define COL_GREY AP_WHITE
#define COL_SILVER AP_WHITE
#define COL_NAVY AP_BLUE
#define COL_OLIVE AP_GREEN
#define COL_MAROON AP_RED
#define COL_PINK AP_MAGENTA
#elif defined(RK86) || defined(MIKROSHA) || defined(KRISTA)
#define NARROW_SCREEN
#define ROWS_24
#define FRAME_CLOCK
#include "../../lib/bsp/rk86.h"

/* The Радио-86РК, the Микроша, the Криста: their own font, in ROM, in one colour -- a cell of the
 * cave is two characters of it (tiles.c). The colours are only names. */
#define SCREEN_COLS 32
#define COL_BLACK 0
#define COL_BLUE 1
#define COL_GREEN 2
#define COL_CYAN 3
#define COL_RED 4
#define COL_MAGENTA 5
#define COL_YELLOW 6
#define COL_WHITE 7
#define COL_ORANGE COL_YELLOW
#define COL_BROWN COL_RED
#define COL_GREY COL_WHITE
#define COL_SILVER COL_WHITE
#define COL_NAVY COL_BLUE
#define COL_OLIVE COL_GREEN
#define COL_MAROON COL_RED
#define COL_PINK COL_MAGENTA
#elif defined(CPM_TERM)
#define NARROW_SCREEN
#define ROWS_24
#define FRAME_CLOCK
#include <stdlib.h>

/* CP/M: a VT100 (ANSI) terminal of at least 64 by 24, through the BDOS -- a cell of the cave two
 * characters of it, as on the Радио-86РК, in the terminal's eight colours, whose numbers these are
 * (tiles.c); the text in KOI-7, which a terminal of Latin shows as Latin of the same sound. No
 * clock: the pace is a delay for an 8080 of 2 MHz, as the Tetris's (frames.c); no sound. */
#define SCREEN_COLS 32
#define COL_BLACK 0
#define COL_RED 1
#define COL_GREEN 2
#define COL_YELLOW 3
#define COL_BLUE 4
#define COL_MAGENTA 5
#define COL_CYAN 6
#define COL_WHITE 7
#define COL_ORANGE COL_YELLOW
#define COL_BROWN COL_RED
#define COL_GREY COL_WHITE
#define COL_SILVER COL_WHITE
#define COL_NAVY COL_BLUE
#define COL_OLIVE COL_GREEN
#define COL_MAROON COL_RED
#define COL_PINK COL_MAGENTA
#elif defined(LVIV)
#define NARROW_SCREEN
#define CAVE_PALETTES
#include "../../lib/bsp/lviv.h"

/* Four colours at once, which the palette of each cave chooses from eight (main.c, lv_palette): the
 * pictures are drawn in the eight, and each shows as the nearest of the four. */
#define SCREEN_COLS LV_COLS
#define COL_BLACK LV_BLACK
#define COL_BLUE LV_BLUE
#define COL_GREEN LV_GREEN
#define COL_CYAN LV_CYAN
#define COL_RED LV_RED
#define COL_MAGENTA LV_MAGENTA
#define COL_YELLOW LV_YELLOW
#define COL_WHITE LV_WHITE
#define COL_ORANGE LV_YELLOW
#define COL_BROWN LV_RED
#define COL_GREY LV_CYAN
#define COL_SILVER LV_WHITE
#define COL_NAVY LV_BLUE
#define COL_OLIVE LV_GREEN
#define COL_MAROON LV_RED
#define COL_PINK LV_MAGENTA
#else
#define SPECIALIST
#include "../../lib/bsp/specialist.h"

#define SCREEN_COLS SP_COLS
#define COL_BLACK SP_BLACK
#define COL_BLUE SP_BLUE
#define COL_GREEN SP_GREEN
#define COL_CYAN SP_CYAN
#define COL_RED SP_RED
#define COL_MAGENTA SP_MAGENTA
#define COL_YELLOW SP_YELLOW
#define COL_WHITE SP_WHITE
/* The colours of the Vector that the Specialist's eight do not have: the nearest of them. */
#define COL_ORANGE SP_YELLOW
#define COL_BROWN SP_RED
#define COL_GREY SP_CYAN
#define COL_SILVER SP_WHITE
#define COL_NAVY SP_BLUE
#define COL_OLIVE SP_GREEN
#define COL_MAROON SP_RED
#define COL_PINK SP_MAGENTA
#endif

/* The colours, as the player chooses them on the menu (main.c). On the Specialist: nothing -- or
 * a five-colour module, whose codes are also safe on a machine that has none -- or the
 * eight-colour RG0B module, whose codes are not: on a machine with the boot signal on PC4 they
 * reset it -- or the sixteen of the MX2's own mode. On the Vector eight or sixteen, the same
 * pictures as the Specialist's in the same number of colours. Set before tiles_init, which
 * colours the pictures for it. */
enum { SCHEME_MONO = 1, SCHEME_5 = 2, SCHEME_8 = 3, SCHEME_16 = 4 };
extern uint8_t colour_scheme;

#ifdef SPECIALIST
/* The speaker where the MX2 has it in its own mode (sound.c), and its timer (mx2.c): one voice on
 * counter 0, a clock of 8000 a second on counters 1 and 2, the ticks kept by the clock. */
void sound_on_mx2(void);
void mx2_timer_init(void);
void mx2_tick(uint16_t events);
bool mx2_music_title(void (*between)(void), uint8_t times);
#endif

/* ------------------------------------------------------------------------- */
/* The cave                                                                  */
/* ------------------------------------------------------------------------- */

/* 40 by 22 cells of 8 by 8 pixels -- on the Vector, whose screen is 256 dots across, 32 by 22: the
 * whole cave on the screen at once, no scrolling. The border is steel, which nothing can enter, so
 * the neighbours of any cell that can move are always inside the array. */
#ifdef NARROW_SCREEN
enum { CAVE_W = 32, CAVE_H = 22, CAVE_CELLS = CAVE_W * CAVE_H };
/* Where the cave is on the screen, in character cells; the status line above it, the cave's name
 * below. The Spectrum's screen and the ПК8000's are 24 rows: nothing between them. */
#ifdef ROWS_24
enum { CAVE_X = 0, CAVE_Y = 1, STATUS_Y = 0, NAME_Y = CAVE_Y + CAVE_H };
#else
enum { CAVE_X = 0, CAVE_Y = 3, STATUS_Y = 1, NAME_Y = CAVE_Y + CAVE_H + 1 };
#endif
#else
enum { CAVE_W = 40, CAVE_H = 22, CAVE_CELLS = CAVE_W * CAVE_H };
enum { CAVE_X = 4, CAVE_Y = 3, STATUS_Y = 1, NAME_Y = CAVE_Y + CAVE_H + 1 };
#endif

/* What a cell holds. The low six bits; bit 6 says the scan has something to do with it (a
 * boulder lying on dirt has not, until something near it changes), and bit 7 marks a cell dealt
 * with in the current scan (see game.c). */
enum {
    T_SPACE,
    T_DIRT,
    T_BRICK,
    T_STEEL,
    T_MAGIC,     /* a magic wall: dormant until a boulder or diamond falls on it */
    T_BOULDER,
    T_BOULDER_F, /* falling */
    T_DIAMOND,
    T_DIAMOND_F,
    T_PLAYER,
    T_EXIT,      /* closed: looks like steel */
    T_EXIT_OPEN,
    T_AMOEBA,
    T_INBOX,     /* where the player will appear */
    T_FIREFLY,   /* four of them, one per direction: left, up, right, down */
    T_BUTTERFLY = T_FIREFLY + 4,
    T_EXPLODE = T_BUTTERFLY + 4,   /* five stages, ending in space */
    T_EXPLODE_D = T_EXPLODE + 5,   /* five stages, ending in a diamond */
    T_BIRTH = T_EXPLODE_D + 5,     /* the player appearing: three stages */
    T_COUNT = T_BIRTH + 3
};

#define TYPE_MASK 0x3Fu
#define AWAKE 0x40u
#define SCANNED 0x80u

/* The cells written since the last refresh, for tiles_refresh; a count above DIRTY_MAX means
 * there were too many to list, and everything is looked at. */
enum { DIRTY_MAX = 200 };
extern uint16_t dirty[DIRTY_MAX];
extern uint16_t num_dirty;

/* The cave, and after it, cell for cell, the picture the screen shows of it (tiles.c): one
 * pointer walks both, which on a machine of three register pairs is the difference between a
 * refresh that keeps its pointers in registers and one that keeps them in memory. */
extern uint8_t cave[2 * CAVE_CELLS];

/* A cave's description (caves.c). */
typedef struct CaveDraw {
    uint8_t kind; /* D_POINT, D_LINE, D_RECT, D_FILL */
    uint8_t tile;
    uint8_t x, y;
    uint8_t w, h; /* for a line: its length and direction (0..7, clockwise from up) */
} CaveDraw;

enum { D_POINT, D_LINE, D_RECT, D_FILL };

typedef struct CaveDef {
    const char *name;
    uint8_t seed;
    uint8_t fill_tile[4];  /* the random fill: each tile with a probability out of 256 */
    uint8_t fill_prob[4];
    uint8_t needed;        /* diamonds to open the exit */
    uint8_t value, extra;  /* points for a diamond, before and after that */
    uint8_t time;          /* seconds */
    uint8_t magic_time;    /* seconds the magic wall runs */
    uint8_t amoeba_slow;   /* seconds the amoeba grows slowly */
    const CaveDraw *draws;
    uint8_t num_draws;
} CaveDef;

extern const CaveDef caves[];
extern const uint8_t num_caves;

/* Fills `cave` from a description. */
void cave_build(const CaveDef *def);

/* ------------------------------------------------------------------------- */
/* The game (game.c)                                                         */
/* ------------------------------------------------------------------------- */

/* Keys, as the loop reads them each tick. */
enum { K_UP = 1, K_DOWN = 2, K_LEFT = 4, K_RIGHT = 8, K_SNAP = 16, K_GIVEUP = 32 };

typedef enum {
    S_START,   /* the inbox flashing, before the player appears */
    S_PLAY,
    S_DEAD,    /* the player exploded: a moment, then the cave again or the end */
    S_OUT_OF_TIME,
    S_EXITED,  /* in the exit: the time left counts into the score */
} GameState;

enum { MAX_CREATURES = 16 };

typedef struct Game {
    const CaveDef *def;
    GameState state;
    uint8_t collected;
    uint8_t time;        /* seconds left */
    uint8_t ticks;       /* within the second */
    uint8_t lives;
    uint32_t score;
    uint8_t player_dir;  /* for the picture: 0 standing, K_LEFT, K_RIGHT */
    uint8_t state_ticks; /* how long in the present state */
    uint8_t magic_left;  /* seconds of the magic wall, once started */
    bool magic_on, magic_done;
    uint16_t amoeba_count;
    bool amoeba_trapped; /* no amoeba cell could grow last time: they all become diamonds */
    uint8_t push_wait;
    uint8_t exit_flash;  /* ticks the exit, just opened, still flashes */
    uint16_t player_at;
    /* What the tick did, for the budget (main.c) and the sound (sound.c). */
    uint16_t active;     /* objects that moved or were looked at */
    uint8_t creatures;   /* of them fireflies and butterflies, which cost more */
    uint16_t creature_at[MAX_CREATURES]; /* where the first of them were left, for bot.c */
    uint8_t events;      /* EV_ bits */
} Game;

enum {
    EV_BOULDER = 1,  /* a boulder landed */
    EV_DIAMOND = 2,  /* a diamond landed */
    EV_COLLECT = 4,
    EV_EXPLODE = 8,
    EV_MAGIC = 16,
    EV_AMOEBA = 32,
    EV_STEP = 64,
    EV_EXIT_OPEN = 128,
    EV_TIME = 256,   /* a second passed with less than ten left (main.c) */
    EV_BONUS = 512,  /* a second of the time left counted into the score */
};

extern Game game;

/* A cave from the start: built, and the game state set for it. */
void game_start_cave(const CaveDef *def);
/* One tick of the cave, with the keys held. */
void game_tick(uint8_t keys);

/* The demonstration's player (bot.c): the keys for this tick, and what deciding them cost. */
/* What the demonstration's player costs a tick, in T-states (measured): so much at least, so
 * much more for each creature it keeps away from, and for each cell it looks at in a search. */
enum { BOT_TICK_COST = 4500, BOT_MARK_COST = 3000, BOT_CELL_COST = 2600 };
void bot_reset(void);
void bot_forget(void); /* the way found forgotten: the next call searches */
uint8_t bot_keys(uint32_t *cost);

/* ------------------------------------------------------------------------- */
/* Pictures (tiles.c)                                                        */
/* ------------------------------------------------------------------------- */

/* One picture at character cell (cx, cy). */
void tile_draw(uint8_t cx, uint8_t cy, uint8_t tile);
/* The pictures of the cells written since the last refresh, and of a quarter of the rows -- which
 * is what lets a diamond lying still sparkle -- drawn where they changed; returns how many were. */
unsigned tiles_refresh(uint8_t clock);
/* What the last refresh did besides drawing, for the budget (main.c): the written cells it looked
 * at, and the pictures that move with the clock it worked out. */
extern uint16_t refresh_dirty, refresh_animated;
/* Every cell looked at and drawn where it changed; with tiles_invalidate first, all of them. */
unsigned tiles_refresh_all(uint8_t clock);
void tiles_invalidate(void);
/* The tables tiles.c builds once. */
void tiles_init(void);
#ifdef CAVE_PALETTES
/* The pictures in the colours of the palette just set (lv_palette, ok_palette). */
void tiles_colour(void);
/* The palette of cave `n`, or of the title (PAL_TITLE), and the pictures coloured for it (lviv.c,
 * frames.c). */
enum { PAL_TITLE = 0xFF };
void cave_colours(uint8_t n);
#endif
#ifdef ZX_SPECTRUM
/* The attribute of each picture: the colour most of its dots have (tiles.c). */
extern uint8_t tile_attr[];
#endif

/* The numbers of the pictures, TL_ (generated by art.py). */
#include "tiles_ids.h"

/* Text in the game's own font: Latin, Cyrillic from UTF-8, digits. */
void text_draw(uint8_t cx, uint8_t cy, uint8_t color, const char *s);
void number_draw(uint8_t cx, uint8_t cy, uint8_t color, uint32_t v, uint8_t width);

/* ------------------------------------------------------------------------- */
/* Sound and time (sound.c, beeper.asm)                                      */
/* ------------------------------------------------------------------------- */

#if defined(ZX_SPECTRUM)
/* The Spectrum waits for its frames as the Vector does (frames.c), and plays the sound meanwhile. */
void tick_wait(uint16_t events);
static inline void pause_tick(void) { tick_wait(0); }
static inline void screen_clear(void) { zx_cls(); }
static inline void platform_init(void) { zx_cls(); }
#elif defined(PK8000)
/* So does the ПК8000, its frames counted by the interrupt the board support package sets up. */
void tick_wait(uint16_t events);
static inline void pause_tick(void) { tick_wait(0); }
static inline void screen_clear(void) { pk_gfx_cls(); }
static inline void platform_init(void) {
    pk_gfx();
    pk_frames_start();
}
#elif defined(MSX)
/* And the MSX, by the BIOS's frame interrupt (JIFFY); the sound is the PSG's, a note set and
 * playing by itself. */
void tick_wait(uint16_t events);
static inline void pause_tick(void) { tick_wait(0); }
static inline void screen_clear(void) { msx_gfx_cls(); }
static inline void platform_init(void) { msx_gfx(); }
#elif defined(MASTER_SYSTEM)
/* And the Master System, by its board support package's frame interrupt (sms_frames); the sound
 * is the SN76489's, as the MSX's. */
void tick_wait(uint16_t events);
static inline void pause_tick(void) { tick_wait(0); }
static inline void screen_clear(void) { sms_cls(); }
void platform_init(void);
#elif defined(KORVET)
/* And the Корвет, by the frame interrupt of its board support package (kv_frames); the sound is
 * its timer's. */
void tick_wait(uint16_t events);
static inline void pause_tick(void) { tick_wait(0); }
static inline void screen_clear(void) { kv_gfx_cls(KV_BLACK); }
static inline void platform_init(void) { kv_frames_start(); }
#elif defined(OKEAN)
/* And the Океан, by its board support package's timer interrupt (ok_frames); its speaker is a bit
 * the processor flips, as the Spectrum's. */
void tick_wait(uint16_t events);
static inline void pause_tick(void) { tick_wait(0); }
static inline void screen_clear(void) { ok_cls(); }
static inline void platform_init(void) {}
#elif defined(PARTNER)
/* And the Партнёр, by its RST 6 at the end of each frame; the sound is the МЦПГ's timer. */
void tick_wait(uint16_t events);
static inline void pause_tick(void) { tick_wait(0); }
void screen_clear(void);
static inline void platform_init(void) {
    rk_cursor_off();
    pt_mcpg_on();
    pt_frames_start();
    screen_clear();
}
#elif defined(APOGEY) || defined(RK86) || defined(MIKROSHA) || defined(KRISTA)
/* And the Апогей, the Микроша and the Криста, by their timer's counter, the Радио-86РК by its
 * display controller's end of frame -- rk_frames, read as the game goes, in its long loops too
 * (CLOCK_POLL: game.c, bot.c, tiles.c, main.c); the sound is the timer's, or on the Радио-86РК
 * the processor's INTE (frames.c). Interrupts stay off: on the Апогей INTE chooses the font. */
void tick_wait(uint16_t events);
static inline void pause_tick(void) { tick_wait(0); }
void screen_clear(void);
static inline void platform_init(void) {
    __asm__ volatile("DI");
    rk_cursor_off();
    rk_clock_start();
    screen_clear();
}
#define CLOCK_POLL() ((void)rk_frames())
#elif defined(CPM_TERM)
void tick_wait(uint16_t events);
static inline void pause_tick(void) { tick_wait(0); }
void screen_clear(void);
static inline void platform_init(void) { screen_clear(); }
/* The console (tiles.c): a key typed, 0 for none, through BDOS 6; back to CP/M, the terminal as it
 * was. */
uint8_t con_key(void);
void cpm_quit(void);
#elif defined(VECTOR06C)
/* The Vector waits for its frames (vector.c): a tick is 25 frames in 4, and the sound is played by
 * the frame interrupt from what the tick's events started. */
void tick_wait(uint16_t events);
static inline void pause_tick(void) { tick_wait(0); }
static inline void screen_clear(void) { vc_cls(); }
void platform_init(void);
/* The palette of sixteen, RGBI, for SCHEME_16 (vector.c). */
void palette_16(void);
#elif defined(LVIV)
/* The Lviv counts T-states as the Specialist does, but its RAM makes the processor wait on every
 * access to it -- the screen is read from the same memory -- so its 2.22 MHz go at about a
 * hundredth of these of the speed the T-states say (measured in Emu80): a tick,
 * LV_SLOW, the tick's work and its silence together; LV_TONE, beeper_lviv.asm's tone; LV_WAIT,
 * its silence alone. So a tick, an eighth of a second, is fewer of the T-states the budget counts,
 * and a tone of a given period lower: the periods are made shorter by as much. */
#define LV_SLOW 147
#define LV_TONE 161
#define LV_WAIT 147
#define TICK_T (2222222u / 8u * 100u / LV_SLOW)
/* 111 / LV_TONE, not 1111 / (10 * LV_TONE): a period of up to 255 times it must fit the
 * sixteen bits of an unsigned int. */
#define PITCH(p) ((uint8_t)((uint16_t)(p) * 111u / LV_TONE))
#define TSCALE(t) ((uint32_t)(t) * 1111u / (10u * LV_WAIT))
#define pause_tick() sound_pad(TICK_T, 0)
static inline void screen_clear(void) { lv_cls(); }
void platform_init(void);
/* What drawing costs on the Lviv, in the budget's T-states. */
enum { LV_COST_DRAW = 1300, LV_COST_CHAR = 6500 };
#else
#define TICK_T 250000u /* an eighth of a second at 2 MHz */
#define PITCH(p) (p)
#define TSCALE(t) (t)
#define pause_tick() (colour_scheme == SCHEME_16 ? mx2_tick(0) : sound_pad(TICK_T, 0))
static inline void screen_clear(void) { sp_cls(); }
static inline void platform_init(void) { sp_init(); }
#endif

void bp_wait(uint16_t n);                      /* 40 * (n + 1) T-states of silence */
void bp_spend(uint16_t t);                     /* t + 57 - t % 20 T-states of silence */
void bp_tone(uint8_t period, uint16_t swings); /* (swings + 1) * 30 * period T-states */
void bp_noise(uint8_t period, uint16_t steps); /* steps * (84 + 15 * period) T-states */

/* Spends `tstates` -- what is left of a tick -- on the effects the tick's events started, and
 * on silence. */
void sound_pad(uint32_t tstates, uint16_t events);
/* The title's tune, one note at a time, `times` times over (0: for ever); returns true when a key
 * is pressed, false when the tune has run out. */
bool music_title(void (*between)(void), uint8_t times);

#endif
