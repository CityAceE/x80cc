/* tetris.c -- a colour Tetris in C, for every machine x80cc builds for.
 *
 *     x80cc --target=specialist -O2 tetris.c    tetris.rks, for the eight-colour module with
 *                                               the memory switch moved off PC4; with
 *                                               -DTETRIS_SP_5COLOURS for the magazine's machine,
 *                                               its five-colour module (or none) and PC4 as НП
 *     x80cc --target=vector -O2 tetris.c        tetris.rom
 *     x80cc --target=lviv -O2 tetris.c          tetris.lvt
 *     x80cc --target=zx -O2 tetris.c            tetris.tap
 *     x80cc --target=rk86 -O2 tetris.c          tetris.rkr, and the same for rk86-16k, mikrosha,
 *                                               krista, apogey and partner
 *     x80cc --target=pk8000 -O2 tetris.c        tetris.cas, BLOAD"TETRIS",R
 *     x80cc --target=korvet -O2 tetris.c        tetris.kdi, a boot disk: drive A, then reset
 *     x80cc --target=okean -O2 tetris.c         tetris.com, which the Океан's CP/M runs
 *     x80cc --target=msx -O2 tetris.c           tetris.rom, a cartridge for the MSX1 and later
 *     x80cc --target=sms -O2 tetris.c           tetris.sms, a cartridge for the Master System
 *     x80cc --target=cpm -O2 tetris.c           tetris.com, for a VT100 (ANSI) terminal
 *     x80cc --target=test -O2 tetris.c          tetris.bin: `x80run tetris.bin` watches the
 *                                               machine play, and prints the board it ended with
 *
 * The game is the same everywhere. What differs -- the screen, the keys, the clock, the sound --
 * is in one section per machine below, each the same dozen small functions (plat_*); the driver
 * defines X80_TARGET_<MACHINE> for the section to be chosen.
 *
 * Keys: left and right move, up rotates, down drops softly, space drops hard, Enter starts and
 * pauses. After five seconds on the title the machine plays by itself, until a key is pressed.
 *
 * What is drawn is kept, cell by cell, and each tick only the cells that changed are redrawn.
 * A tick is a fiftieth of a second: the frame on the machines that have a frame interrupt (the
 * Вектор, the Spectrum), a calibrated delay on the others.
 */
#define W 10
#define H 20

#define GHOST 0x80 /* a cell of the ghost piece: the colour of the piece, drawn hollow */
#define FLASH 0x40 /* a cell of a line being cleared */

/* The keys, as the machine's section reports them. */
enum { K_LEFT = 1, K_RIGHT = 2, K_UP = 4, K_DOWN = 8, K_SPACE = 16, K_ENTER = 32 };

/* The colours: bit 0 blue, bit 1 green, bit 2 red. */
enum { C_BLACK, C_BLUE, C_GREEN, C_CYAN, C_RED, C_MAGENTA, C_YELLOW, C_WHITE };

/* Board values are 1 + the piece; the colour of each. */
[[maybe_unused]] static const unsigned char piece_color[8] = {
    C_BLACK, C_CYAN, C_YELLOW, C_MAGENTA, C_GREEN, C_RED, C_BLUE, C_WHITE,
};

/* The colour a cell of the field is drawn in, and which of the three pictures. */
[[maybe_unused]] static unsigned char cell_color(unsigned char value) {
    if (value == 0) return C_BLUE; /* the dot of the grid */
    if (value & FLASH) return C_WHITE;
    return piece_color[value & 7];
}

/* ========================================================================= */
/* The machines                                                              */
/* ========================================================================= */
/*
 * Each section gives:
 *
 *   plat_init()                  the machine set up, once
 *   plat_cls()                   the screen cleared
 *   plat_char(cx, cy, colour, ch) a character in the text grid
 *   plat_field_cell(x, y, v)     cell (x, y) of the field showing board value v -- 0 empty,
 *                                or a piece with GHOST or FLASH
 *   plat_next_cell(c, r, v)      cell (c, r) of the next piece's box: a block or nothing
 *   plat_walls()                 the well around the field
 *   plat_tick()                  a fiftieth of a second, less the work already done
 *   plat_keys()                  the keys held now, K_*
 *   plat_beep(period, cycles)    a sound: `cycles` half-waves of `period` steps (the
 *                                Специалист's sp_beep, and its lengths, on all of them)
 *
 * and the places of the text: the title, the help, the box of the next piece, the numbers, the
 * messages over the field.
 */

#if defined(X80_TARGET_SPECIALIST)
/* ------------------------------------------------------------------------- */
/* Специалист: 384 by 256 dots, a colour for every eight dots of a row      */
/* ------------------------------------------------------------------------- */
#include <specialist.h>

/* The screen is 48 byte-columns by 256 rows, and colour is an attribute of a whole byte -- eight
 * pixels of one row -- so a cell of the playfield is two bytes wide (16 pixels) and twelve rows
 * tall, and every cell can have a colour of its own. Twenty rows of twelve fill 240 of the 256. */
#define FIELD_X 14 /* byte column of the field's left edge */
#define FIELD_Y 8  /* pixel row of its top */
#define CELL_ROWS 12

#define TITLE_X 3
#define TITLE_Y 2
#define INFO_X 1
#define INFO_Y 4
#define HELP_X 1
#define HELP_Y 12
#define DEMO_X 2
#define DEMO_Y 26
#define PANEL_X 37
#define NEXT_Y 6
#define SCORE_Y 14
#define LINES_Y 18
#define LEVEL_Y 22
#define NUMBER_DY 2
#define MSG_CX 24
#define MSG_Y 12
#define PAUSE_Y 14

static const char *const help[] = {"<- ->  MOVE", "UP    TURN", "DOWN  SOFT", "SPACE DROP",
                                   "ENTER PAUSE", 0};

#ifdef TETRIS_SP_5COLOURS
/* The five-colour module of the machine as the magazine had it: white, red, green and blue on
 * black, by bits 7 and 6 of port C alone (01 red, 10 green, 11 blue). The eight-colour module's
 * codes have bit 4 too, which on that machine is the signal that switches its memory (НП): the
 * first colour of the game took it to the monitor. The eight colours as four -- cyan as blue,
 * magenta as red, yellow as white -- and black, which has no code of its own, as white: a byte
 * of no dots. */
static const unsigned char sp_colors[8] = {0x00, 0xC0, 0x80, 0xC0, 0x40, 0x40, 0x00, 0x00};
#define SP_WALLS 0x40
#else
static const unsigned char sp_colors[8] = {SP_BLACK, SP_BLUE,    SP_GREEN,  SP_CYAN,
                                           SP_RED,   SP_MAGENTA, SP_YELLOW, SP_WHITE};
#define SP_WALLS SP_MAGENTA
#endif

/* A block, sixteen pixels by twelve: a frame, a square inside it, and a gap on the right and at
 * the bottom so that neighbours stay apart. */
static const unsigned char tile_solid[CELL_ROWS][2] = {
    {0x7F, 0xFC}, {0xFF, 0xFE}, {0xE0, 0x0E}, {0xE7, 0xCE}, {0xE7, 0xCE}, {0xE7, 0xCE},
    {0xE7, 0xCE}, {0xE0, 0x0E}, {0xFF, 0xFE}, {0x7F, 0xFC}, {0x00, 0x00}, {0x00, 0x00},
};

/* Where the piece would land: an outline. */
static const unsigned char tile_ghost[CELL_ROWS][2] = {
    {0x55, 0x54}, {0x00, 0x00}, {0x80, 0x02}, {0x00, 0x00}, {0x80, 0x02}, {0x00, 0x00},
    {0x80, 0x02}, {0x00, 0x00}, {0x80, 0x02}, {0x55, 0x54}, {0x00, 0x00}, {0x00, 0x00},
};

/* A line about to go: solid. */
static const unsigned char tile_flash[CELL_ROWS][2] = {
    {0xFF, 0xFE}, {0xFF, 0xFE}, {0xFF, 0xFE}, {0xFF, 0xFE}, {0xFF, 0xFE}, {0xFF, 0xFE},
    {0xFF, 0xFE}, {0xFF, 0xFE}, {0xFF, 0xFE}, {0xFF, 0xFE}, {0x00, 0x00}, {0x00, 0x00},
};

static unsigned char *video(int column, int row) {
    return (unsigned char *)(SP_VIDEO + (unsigned)column * SP_COLUMN_STRIDE + (unsigned)row);
}

/* One cell at byte column bx, pixel row py. */
static void draw_cell(int bx, int py, unsigned char value) {
    unsigned char *p = video(bx, py);
    unsigned char *q = p + SP_COLUMN_STRIDE;
    const unsigned char(*tile)[2];
    sp_color(sp_colors[cell_color(value)]);
    if (value == 0) {
        /* Empty: a dot in the corner, which makes the grid visible. */
        for (int i = 0; i < CELL_ROWS; i++) {
            p[i] = 0;
            q[i] = 0;
        }
        q[CELL_ROWS - 2] = 0x02;
        return;
    }
    tile = (value & FLASH) ? tile_flash : (value & GHOST) ? tile_ghost : tile_solid;
    for (int i = 0; i < CELL_ROWS; i++) {
        p[i] = tile[i][0];
        q[i] = tile[i][1];
    }
}

static void plat_field_cell(int x, int y, unsigned char value) {
    draw_cell(FIELD_X + 2 * x, FIELD_Y + CELL_ROWS * y, value);
}

static void plat_next_cell(int c, int r, unsigned char value) {
    if (value) {
        draw_cell(PANEL_X + 2 * c, 64 + CELL_ROWS * r, value);
        return;
    }
    /* Plain black here, not the grid. */
    unsigned char *p = video(PANEL_X + 2 * c, 64 + CELL_ROWS * r);
    for (int k = 0; k < CELL_ROWS; k++) {
        p[k] = 0;
        p[k + SP_COLUMN_STRIDE] = 0;
    }
}

/* A filled bar of video bytes. */
static void bar(int column, int row, int rows, unsigned char pattern) {
    unsigned char *p = video(column, row);
    for (int i = 0; i < rows; i++) p[i] = pattern;
}

static void plat_walls(void) {
    sp_color(SP_WALLS);
    bar(FIELD_X - 1, FIELD_Y - 4, H * CELL_ROWS + 8, 0x1B);
    bar(FIELD_X + 2 * W, FIELD_Y - 4, H * CELL_ROWS + 8, 0xD8);
    for (int c = FIELD_X; c < FIELD_X + 2 * W; c++) {
        bar(c, FIELD_Y + H * CELL_ROWS + 1, 3, 0xFF);
        bar(c, FIELD_Y - 4, 2, 0xFF);
    }
}

static void plat_init(void) { sp_init(); }
static void plat_cls(void) { sp_cls(); }

static void plat_char(int cx, int cy, unsigned char color, char ch) {
    sp_color(sp_colors[color]);
    sp_draw_char(cx, cy, ch);
}

/* There is no timer on a plain Специалист, so a tick is the work plus a delay calibrated in the
 * emulator: about fifty ticks a second. The empty asm volatile is what keeps the loop a loop -- the
 * optimiser would take an empty one away -- and the counter stays in a register, counted down as
 * two bytes, fifteen T-states a trip: 21 000 T-states. */
static void plat_tick(void) {
    for (unsigned i = 0; i < 1390; i++) __asm__ volatile("");
}

static unsigned plat_keys(void) {
    unsigned k = sp_kbd_row(5), m = 0;
    if (k & SP_KEY_LEFT) m |= K_LEFT;
    if (k & SP_KEY_RIGHT) m |= K_RIGHT;
    if (k & SP_KEY_UP) m |= K_UP;
    if (k & SP_KEY_DOWN) m |= K_DOWN;
    if (k & SP_KEY_SPACE) m |= K_SPACE;
    if (k & SP_KEY_ENTER) m |= K_ENTER;
    return m;
}

static void plat_beep(unsigned period, unsigned cycles) { sp_beep(period, cycles); }

#elif defined(X80_TARGET_VECTOR) || defined(X80_TARGET_LVIV) || defined(X80_TARGET_ZX) || \
    defined(X80_TARGET_PK8000) || defined(X80_TARGET_KORVET) || defined(X80_TARGET_OKEAN) || \
    defined(X80_TARGET_MSX) || defined(X80_TARGET_SMS)
/* ------------------------------------------------------------------------- */
/* Вектор-06Ц, Львов, ZX Spectrum, ПК8000, Корвет, Океан, MSX, Master System: */
/* 32 cells across                                                           */
/* ------------------------------------------------------------------------- */
/* A cell of the field is a character cell: the field is ten columns by twenty rows of the 32 by
 * 24 (the Spectrum, the ПК8000) or 32 by 32 (the others), the well around it, the help on the left,
 * the next piece and the numbers on the right. A cell is 8 by 8 dots, or on the Корвет, whose dots
 * are narrow, 16 by 8: the same pictures twice as wide. */
#define FX 12 /* the field's left column */
#define FY 2  /* its top row */

#define TITLE_X 2
#define TITLE_Y 2
#define INFO_X 0
#define INFO_Y 4
#define HELP_X 0
#define HELP_Y 8
#define DEMO_X 0
#define DEMO_Y 21
#define PANEL_X 24
#define NEXT_Y 2
#define SCORE_Y 8
#define LINES_Y 11
#define LEVEL_Y 14
#define NUMBER_DY 1
#define MSG_CX 17
#define MSG_Y 10
#define PAUSE_Y 12
#define MSG_TWO_LINES /* the field is ten across: "PRESS ENTER" is two lines */

/* The pictures, top row first, high bit left. A block leaves a gap on its right and at its
 * bottom, so that neighbours stay apart; the empty cell is a dot in that gap. */
static const unsigned char g_solid[8] = {0xFE, 0x82, 0xBA, 0xBA, 0xBA, 0x82, 0xFE, 0x00};
static const unsigned char g_ghost[8] = {0xAA, 0x00, 0x82, 0x00, 0x82, 0x00, 0xAA, 0x00};
static const unsigned char g_flash[8] = {0xFE, 0xFE, 0xFE, 0xFE, 0xFE, 0xFE, 0xFE, 0x00};
static const unsigned char g_empty[8] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x02};
static const unsigned char g_blank[8] = {0};
static const unsigned char g_wall_l[8] = {0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B, 0x1B};
static const unsigned char g_wall_r[8] = {0xD8, 0xD8, 0xD8, 0xD8, 0xD8, 0xD8, 0xD8, 0xD8};
static const unsigned char g_top_l[8] = {0x00, 0x00, 0x00, 0x00, 0x1B, 0x1B, 0x1B, 0x1B};
static const unsigned char g_top_r[8] = {0x00, 0x00, 0x00, 0x00, 0xD8, 0xD8, 0xD8, 0xD8};
static const unsigned char g_cap[8] = {0x00, 0x00, 0x00, 0x00, 0xFF, 0xFF, 0x00, 0x00};
static const unsigned char g_end_l[8] = {0x1B, 0x1B, 0x1B, 0x1B, 0x00, 0x00, 0x00, 0x00};
static const unsigned char g_end_r[8] = {0xD8, 0xD8, 0xD8, 0xD8, 0x00, 0x00, 0x00, 0x00};
static const unsigned char g_floor[8] = {0x00, 0xFF, 0xFF, 0xFF, 0x00, 0x00, 0x00, 0x00};

static void glyph(int cx, int cy, unsigned char color, const unsigned char *shape);

static void plat_field_cell(int x, int y, unsigned char value) {
    const unsigned char *shape = value == 0       ? g_empty
                                 : value & FLASH ? g_flash
                                 : value & GHOST ? g_ghost
                                                 : g_solid;
    glyph(FX + x, FY + y, cell_color(value), shape);
}

static void plat_next_cell(int c, int r, unsigned char value) {
    glyph(PANEL_X + c, NEXT_Y + 2 + r, piece_color[value & 7], value ? g_solid : g_blank);
}

static void plat_walls(void) {
    glyph(FX - 1, FY - 1, C_MAGENTA, g_top_l);
    glyph(FX + W, FY - 1, C_MAGENTA, g_top_r);
    for (int y = FY; y < FY + H; y++) {
        glyph(FX - 1, y, C_MAGENTA, g_wall_l);
        glyph(FX + W, y, C_MAGENTA, g_wall_r);
    }
    glyph(FX - 1, FY + H, C_MAGENTA, g_end_l);
    glyph(FX + W, FY + H, C_MAGENTA, g_end_r);
    for (int x = FX; x < FX + W; x++) {
        glyph(x, FY - 1, C_MAGENTA, g_cap);
        glyph(x, FY + H, C_MAGENTA, g_floor);
    }
}

#if defined(X80_TARGET_VECTOR)
/* Вектор-06Ц: sixteen colours, the frame interrupt the clock, the keyboard read in it. */
#include <vector06c.h>

static const char *const help[] = {"<- ->  MOVE", "UP    TURN", "DOWN  SOFT", "SPACE DROP",
                                   "ENTER PAUSE", 0};

/* The colours of the enum, BBGGGRRR: the eight of C_*, then eight more the game does not use. */
static const uint8_t palette[16] = {0x00, 0xC0, 0x38, 0xF8, 0x07, 0xC7, 0x3F, 0xFF,
                                    0x1F, 0x14, 0x52, 0xAD, 0x80, 0x1D, 0x03, 0x8F};

static void glyph(int cx, int cy, unsigned char color, const unsigned char *shape) {
    vc_glyph((uint8_t)cx, (uint8_t)cy, color, shape);
}

static void plat_init(void) { vc_init(palette); }
static void plat_cls(void) { vc_cls(); }
static void plat_char(int cx, int cy, unsigned char color, char ch) {
    vc_char((uint8_t)cx, (uint8_t)cy, color, ch);
}
static void plat_tick(void) { vc_wait(1); }

static unsigned plat_keys(void) {
    uint8_t a = vc_keys[VC_ROW_ARROWS];
    unsigned m = 0;
    if (a & VC_KEY_LEFT) m |= K_LEFT;
    if (a & VC_KEY_RIGHT) m |= K_RIGHT;
    if (a & VC_KEY_UP) m |= K_UP;
    if (a & VC_KEY_DOWN) m |= K_DOWN;
    if (a & VC_KEY_ENTER) m |= K_ENTER;
    if (vc_keys[VC_ROW_SPACE] & VC_KEY_SPACE) m |= K_SPACE;
    return m;
}

/* The timer's square wave: a step of sp_beep is about 60 T-states of the Специалист's 2 MHz, and
 * the timer counts 1.5 MHz. */
static void plat_beep(unsigned period, unsigned cycles) {
    unsigned frames = (unsigned)((unsigned long)period * cycles * 3 / 2000);
    vc_tone((uint16_t)(period * 90u));
    vc_wait((uint8_t)(frames ? frames : 1));
    vc_silence();
}

#elif defined(X80_TARGET_LVIV)
/* Львов: four colours out of eight -- black, red, cyan and white here -- and no clock. */
#include <lviv.h>

static const char *const help[] = {"<- ->  MOVE", "UP    TURN", "DOWN  SOFT", "SPACE DROP",
                                   "ENTER PAUSE", 0};

static void glyph(int cx, int cy, unsigned char color, const unsigned char *shape) {
    lv_glyph((uint8_t)cx, (uint8_t)cy, lv_code[color], shape);
}

static void plat_init(void) { lv_init(LV_PAL_RCW); }
static void plat_cls(void) { lv_cls(); }
static void plat_char(int cx, int cy, unsigned char color, char ch) {
    lv_char((uint8_t)cx, (uint8_t)cy, lv_code[color], ch);
}

/* No timer: the work plus a delay, as on the Специалист, for a processor that does about three
 * quarters of the Специалист's work in the same time. */
static void plat_tick(void) {
    for (unsigned i = 0; i < 871; i++) __asm__ volatile("");
}

static unsigned plat_keys(void) {
    uint8_t a = lv_kbd_func(LV_FUNC_ARROWS);
    unsigned m = 0;
    if (a & 0x04) m |= K_LEFT;
    if (a & 0x01) m |= K_RIGHT;
    if (a & 0x02) m |= K_UP;
    if (a & 0x08) m |= K_DOWN;
    if (lv_kbd_row(LV_ROW_SPACE) & LV_KEY_SPACE) m |= K_SPACE;
    if (lv_kbd_row(LV_ROW_ENTER) & LV_KEY_ENTER) m |= K_ENTER;
    return m;
}

/* The speaker is bit 0 of port C2h, set and cleared through the control word at C3h. */
static void plat_beep(unsigned period, unsigned cycles) {
    for (unsigned i = 0; i < cycles; i++) {
        __asm__ volatile("OUT (0C3H),A" : : "a"((unsigned char)(i & 1u)));
        for (volatile unsigned d = 0; d < period * 3u / 4u; d++) {
        }
    }
    __asm__ volatile("OUT (0C3H),A" : : "a"((unsigned char)0));
}

#elif defined(X80_TARGET_KORVET)
/* Корвет: eight colours, the cells of its board support package (kv_glyph, kv_char), the frame
 * interrupt the clock, the timer the sound. */
#include <korvet.h>

static const char *const help[] = {"<- ->  MOVE", "UP    TURN", "DOWN  SOFT", "SPACE DROP",
                                   "ENTER PAUSE", 0};

/* The enum's colours are the Корвет's own, bit 0 blue, 1 green, 2 red, as its palette starts. */
static void glyph(int cx, int cy, unsigned char color, const unsigned char *shape) {
    kv_glyph((uint8_t)cx, (uint8_t)cy, color, shape);
}

static void plat_init(void) { kv_frames_start(); }
static void plat_cls(void) { kv_gfx_cls(KV_BLACK); }
static void plat_char(int cx, int cy, unsigned char color, char ch) {
    kv_char((uint8_t)cx, (uint8_t)cy, color, ch);
}
static void plat_tick(void) { kv_wait(1); }

/* The keypad's arrows in rows 8 and 9 of the matrix, the space bar and ВК in row 6. */
static unsigned plat_keys(void) {
    uint8_t a = kv_kbd_row(8), b = kv_kbd_row(6);
    unsigned m = 0;
    if (a & 0x10) m |= K_LEFT;
    if (a & 0x40) m |= K_RIGHT;
    if (kv_kbd_row(9) & 0x01) m |= K_UP;
    if (a & 0x04) m |= K_DOWN;
    if (b & 0x80) m |= K_SPACE;
    if (b & 0x01) m |= K_ENTER;
    return m;
}

/* The timer's square wave, as on the Вектор: a step of sp_beep is about 60 T-states of the
 * Специалист's 2 MHz, and the timer counts 2 MHz. */
static void plat_beep(unsigned period, unsigned cycles) {
    unsigned frames = (unsigned)((unsigned long)period * cycles * 3 / 2000);
    kv_sound((uint16_t)(period * 120u));
    kv_wait((uint16_t)(frames ? frames : 1));
    kv_quiet();
}

#elif defined(X80_TARGET_OKEAN)
/* Океан-240: four colours of one of the machine's palettes -- black, green, cyan and red here, each
 * of the eight shown as the nearest (ok_code) -- the timer's interrupt the clock; the keyboard
 * types, as CP/M's terminal does. */
#include <okean.h>
#include <stdlib.h>

static const char *const help[] = {"<- ->  MOVE", "UP    TURN", "DOWN  SOFT", "SPACE DROP",
                                   "ENTER PAUSE", "Q     QUIT", 0};

static void glyph(int cx, int cy, unsigned char color, const unsigned char *shape) {
    ok_glyph((uint8_t)cx, (uint8_t)cy, ok_code[color], shape);
}

static void plat_init(void) { ok_palette(OK_PAL_GCR); }
static void plat_cls(void) { ok_cls(); }
static void plat_char(int cx, int cy, unsigned char color, char ch) {
    ok_char((uint8_t)cx, (uint8_t)cy, ok_code[color], ch);
}
static void plat_tick(void) { ok_wait(1); }

/* What was typed since the last tick: the keyboard sends a key when it is pressed, and again as it
 * repeats, not while it is held (okean.h). The arrows, or A D W S; Q back to CP/M. */
static unsigned plat_keys(void) {
    unsigned m = 0;
    for (uint8_t c; (c = ok_key()) != 0;) {
        if (c >= 'a' && c <= 'z') c = (uint8_t)(c - 32);
        switch (c) {
            case OK_KEY_LEFT: case 'A': m |= K_LEFT; break;
            case OK_KEY_RIGHT: case 'D': m |= K_RIGHT; break;
            case OK_KEY_UP: case 'W': m |= K_UP; break;
            case OK_KEY_DOWN: case 'S': m |= K_DOWN; break;
            case ' ': m |= K_SPACE; break;
            case OK_KEY_ENTER: m |= K_ENTER; break;
            case 'Q': exit(0); /* CP/M from the start */
        }
    }
    return m;
}

/* The beeper, for as many frames as the Специалист's sound would last: a step of sp_beep is about
 * 60 T-states of its 2 MHz, 72 of the Океан's 2.4, and ok_beep's half-wave 64 + 24 * loops. */
static void plat_beep(unsigned period, unsigned cycles) {
    unsigned frames = (unsigned)((unsigned long)period * cycles * 3 / 2000);
    unsigned loops = period * 3u;
    ok_beep((uint8_t)(ok_frames + (frames ? frames : 1)), (uint16_t)(loops > 3 ? loops - 3 : 1));
}

#elif defined(X80_TARGET_PK8000)
/* ПК8000: the text of 32 by 24, eight points square, its colours by groups of eight character
 * codes. A picture in a colour is a character code of a group of that colour, its shape written
 * into the character generator, which is RAM (pk_code); white text is the machine's own font, as
 * it is. No clock: a tick is a delay for the 2.5 MHz. */
#include <pk8000.h>

/* As long as the five seconds of the title last five in Emu80, its 2.5 MHz less what the screen
 * takes. */
#define TICK_LOOPS 1760

static const char *const help[] = {"<- ->  MOVE", "UP    TURN", "DOWN  SOFT", "SPACE DROP",
                                   "ENTER PAUSE", "Q     QUIT", 0};

/* The machine's colours for the enum's: black, then the bright blue, green, cyan, red, magenta,
 * yellow and white. */
static const unsigned char pk_ink[8] = {0, 5, 3, 7, 9, 13, 11, 15};

/* The groups a colour can have: all but 4..11, codes 20h..5Fh, the white font of the text. Each
 * colour fills one group at a time; a picture once given a code keeps it. */
static const unsigned char pk_free[24] = {0,  1,  2,  3,  12, 13, 14, 15, 16, 17, 18, 19,
                                          20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31};
static unsigned char pk_group[8], pk_fill[8], pk_groups_used;
static const unsigned char *pk_key[128];
static unsigned char pk_key_color[128], pk_key_code[128], pk_keys;

static unsigned char pk_code(unsigned char color, const unsigned char *shape) {
    for (unsigned char i = 0; i < pk_keys; i++)
        if (pk_key[i] == shape && pk_key_color[i] == color) return pk_key_code[i];
    if (pk_fill[color] == 8) {
        if (pk_groups_used == sizeof pk_free || pk_keys == sizeof pk_key_code) return ' ';
        pk_group[color] = pk_free[pk_groups_used++];
        pk_fill[color] = 0;
        pk_group_color(pk_group[color], pk_ink[color], PK_BLACK);
    }
    unsigned char code = (unsigned char)(pk_group[color] * 8u + pk_fill[color]++);
    volatile unsigned char *to = PK_GLYPH(code);
    for (unsigned char i = 0; i < 8; i++) to[i] = shape[i];
    pk_key[pk_keys] = shape;
    pk_key_color[pk_keys] = color;
    pk_key_code[pk_keys++] = code;
    return code;
}

static void glyph(int cx, int cy, unsigned char color, const unsigned char *shape) {
    PK_AT32(cx, cy) = pk_code(color, shape);
}

static void plat_init(void) {
    pk_mode32();
    for (unsigned char c = 0; c < 8; c++) pk_fill[c] = 8; /* no group yet */
}

static void plat_cls(void) {
    for (int y = 0; y < PK_ROWS; y++)
        for (int x = 0; x < PK_COLS32; x++) PK_AT32(x, y) = ' ';
}

static void plat_char(int cx, int cy, unsigned char color, char ch) {
    unsigned char c = (unsigned char)ch;
    PK_AT32(cx, cy) = color == C_WHITE && c >= 0x20 && c < 0x60
                          ? c
                          : pk_code(color, (const unsigned char *)PK_GLYPH(c));
}

static void plat_tick(void) {
    for (unsigned i = 0; i < TICK_LOOPS; i++) __asm__ volatile("");
}

/* The rows of the matrix: 8 space and the arrows, 7 ВК, 4 Q. */
static unsigned plat_keys(void) {
    uint8_t r8 = pk_kbd_row(8);
    unsigned m = 0;
    if (r8 & 0x10) m |= K_LEFT;
    if (r8 & 0x80) m |= K_RIGHT;
    if (r8 & 0x20) m |= K_UP;
    if (r8 & 0x40) m |= K_DOWN;
    if (r8 & 0x01) m |= K_SPACE;
    if (pk_kbd_row(7) & 0x80) m |= K_ENTER;
    if (pk_kbd_row(4) & 0x40) pk_basic(); /* Q: back to BASIC */
    return m;
}

/* The Специалист's half-waves of `period` steps, in the speaker's square wave. */
static void plat_beep(unsigned period, unsigned cycles) { pk_tone(period / 4u + 1u, cycles / 2u + 1u); }

#elif defined(X80_TARGET_MSX)
/* MSX: a cartridge, the code in its ROM (lib/bsp/msx.h). The screen is SCREEN 2, 256 by 192 dots:
 * each of the 768 character cells has a picture of its own in the video memory (the BIOS sets the
 * names so), at cy * 256 + cx * 8, and a colour for each of its eight rows 2000h further on, the
 * ink in the high four bits and the paper in the low. The text is the BIOS's font. The clock is
 * JIFFY, which the BIOS's frame interrupt counts. */
#include <msx.h>

static const char *const help[] = {"<- ->  MOVE", "UP    TURN", "DOWN  SOFT", "SPACE DROP",
                                   "ENTER PAUSE", 0};

/* The chip's colours for the enum's: black, then light blue, light green, cyan, light red,
 * magenta, light yellow and white. */
static const unsigned char msx_ink[8] = {MSX_BLACK,     MSX_LIGHT_BLUE, MSX_LIGHT_GREEN,  MSX_CYAN,
                                         MSX_LIGHT_RED, MSX_MAGENTA,    MSX_LIGHT_YELLOW, MSX_WHITE};

static void glyph(int cx, int cy, unsigned char color, const unsigned char *shape) {
    unsigned addr = (unsigned)cy * 256u + (unsigned)cx * 8u;
    msx_vram_at(addr);
    for (unsigned char i = 0; i < 8; i++) msx_vram_put(shape[i]);
    unsigned char c = (unsigned char)(msx_ink[color] << 4 | MSX_BLACK);
    msx_vram_at(0x2000u + addr);
    for (unsigned char i = 0; i < 8; i++) msx_vram_put(c);
}

static void plat_init(void) {
    MSX_FORCLR = MSX_WHITE;
    MSX_BAKCLR = MSX_BLACK;
    MSX_BDRCLR = MSX_BLACK;
    msx_inigrp();
    msx_chgclr();
    msx_psg(8, 0);    /* channel A silent */
    msx_psg(7, 0xBE); /* only its tone; bits 6 and 7 are the joystick ports' directions, as the
                         BIOS keeps them */
}

static void plat_cls(void) {
    msx_filvrm(0, 6144u, 0);
    msx_filvrm(0x2000u, 6144u, MSX_BLACK << 4 | MSX_BLACK);
}

static void plat_char(int cx, int cy, unsigned char color, char ch) {
    glyph(cx, cy, color, MSX_FONT + (unsigned char)ch * 8u);
}

/* To the next frame: a fiftieth of a second on a European MSX, a sixtieth on the others. */
static void plat_tick(void) { msx_wait(1); }

/* Row 8 of the matrix: space and the arrows; row 7: RETURN. A pressed key reads as 0. */
static unsigned plat_keys(void) {
    unsigned char r8 = (unsigned char)~msx_snsmat(8);
    unsigned m = 0;
    if (r8 & 0x10) m |= K_LEFT;
    if (r8 & 0x80) m |= K_RIGHT;
    if (r8 & 0x20) m |= K_UP;
    if (r8 & 0x40) m |= K_DOWN;
    if (r8 & 0x01) m |= K_SPACE;
    if (~msx_snsmat(7) & 0x80) m |= K_ENTER;
    return m;
}

/* The Специалист's half-wave of `period` steps is period * 30 microseconds; the chip's tone of N
 * is 1789773 / (16 * N) Hz, so N = period * 6.7. */
static void plat_beep(unsigned period, unsigned cycles) {
    unsigned frames = (unsigned)((unsigned long)period * cycles * 3 / 2000);
    unsigned n = period * 27u / 4u;
    msx_psg(0, (unsigned char)n);
    msx_psg(1, (unsigned char)(n >> 8));
    msx_psg(8, 12);
    msx_wait((uint16_t)(frames ? frames : 1));
    msx_psg(8, 0);
}

#elif defined(X80_TARGET_SMS)
/* Sega Master System: a cartridge, the code in its ROM, no ROM of routines (lib/bsp/sms.h). The
 * screen is the video chip's mode 4: 32 by 24 cells, each naming one of 448 tiles of 8 by 8 dots,
 * a dot's colour one of the palette's sixteen. A picture in a colour is a tile, made when it is
 * first drawn and found again by a hash of the two; the text is the package's font. The clock is
 * the frame interrupt, sms_frames. */
#include <sms.h>

static const char *const help[] = {"<- ->  MOVE", "UP    TURN", "DOWN  SOFT", "1     DROP",
                                   "2     PAUSE", 0};

/* The tiles made, at most: from 60h, after the console's font, up to the cells' table at 3800h. */
#define TILE_FIRST 0x60u
#define TILE_LAST 0x1BFu

static const unsigned char *tile_shape[256];
static unsigned char tile_color[256];
static uint16_t tile_number[256];
static uint16_t tiles_made = TILE_FIRST;

/* The startup's palette has the enum's colours at their own numbers. */
static uint16_t tile_for(unsigned char color, const unsigned char *shape) {
    unsigned char h = (unsigned char)((unsigned char)((unsigned)shape >> 3) ^ (unsigned char)(color * 37u));
    while (tile_shape[h]) {
        if (tile_shape[h] == shape && tile_color[h] == color) return tile_number[h];
        h++;
    }
    if (tiles_made > TILE_LAST) return 0;
    uint16_t t = tiles_made++;
    tile_shape[h] = shape;
    tile_color[h] = color;
    tile_number[h] = t;
    sms_tile_shape(t, shape, color, SMS_BLACK);
    return t;
}

static void glyph(int cx, int cy, unsigned char color, const unsigned char *shape) {
    sms_cell((uint8_t)cx, (uint8_t)cy, color ? tile_for(color, shape) : 0);
}

static void plat_init(void) {}
static void plat_cls(void) { sms_cls(); }

static void plat_char(int cx, int cy, unsigned char color, char ch) {
    glyph(cx, cy, color, sms_glyph(ch));
}

static void plat_tick(void) { sms_wait(1); }

/* The first joypad; Pause, which the console's button gives as an interrupt, as Enter. */
static unsigned plat_keys(void) {
    uint8_t p = sms_joypad();
    unsigned m = 0;
    if (p & SMS_UP) m |= K_UP;
    if (p & SMS_DOWN) m |= K_DOWN;
    if (p & SMS_LEFT) m |= K_LEFT;
    if (p & SMS_RIGHT) m |= K_RIGHT;
    if (p & SMS_BUTTON1) m |= K_SPACE;
    if (p & SMS_BUTTON2) m |= K_ENTER;
    if (sms_paused) {
        sms_paused = 0;
        m |= K_ENTER;
    }
    return m;
}

/* The tone of N is 3579545 / (32 * N) Hz, and the Специалист's half-wave of `period` steps is
 * period * 30 microseconds, so N = period * 6.7, ten bits of it. */
static void plat_beep(unsigned period, unsigned cycles) {
    unsigned frames = (unsigned)((unsigned long)period * cycles * 3 / 2000);
    unsigned n = period * 27u / 4u;
    sms_tone(0, (uint16_t)(n > 1023 ? 1023 : n), 13);
    sms_wait((uint16_t)(frames ? frames : 1));
    sms_tone(0, 1, 0);
}

#else
/* ZX Spectrum: bright colours on black, the ROM's frame counter the clock. */
#include <zx.h>

/* Emulators give the cursor keys as CAPS SHIFT and 5 to 8; the digits alone do as well. */
static const char *const help[] = {"5 8    MOVE", "7     TURN", "6     SOFT", "SPACE DROP",
                                   "ENTER PAUSE", 0};

static uint8_t attr(unsigned char color) { return color ? (uint8_t)(zx_ink(color) | ZX_BRIGHT) : 0; }

static void glyph(int cx, int cy, unsigned char color, const unsigned char *shape) {
    zx_glyph((uint8_t)cx, (uint8_t)cy, attr(color), shape);
}

static void plat_init(void) { zx_cls(); }
static void plat_cls(void) { zx_cls(); }
static void plat_char(int cx, int cy, unsigned char color, char ch) {
    zx_char((uint8_t)cx, (uint8_t)cy, attr(color), ch);
}
static void plat_tick(void) { zx_wait(1); }

static unsigned plat_keys(void) {
    uint8_t d15 = zx_kbd(ZX_HALF_1_5), d60 = zx_kbd(ZX_HALF_0_6);
    unsigned m = 0;
    if (d15 & 0x10) m |= K_LEFT;  /* 5 */
    if (d60 & 0x04) m |= K_RIGHT; /* 8 */
    if (d60 & 0x08) m |= K_UP;    /* 7 */
    if (d60 & 0x10) m |= K_DOWN;  /* 6 */
    if (zx_kbd(ZX_HALF_SPACE_B) & 0x01) m |= K_SPACE;
    if (zx_kbd(ZX_HALF_ENTER_H) & 0x01) m |= K_ENTER;
    return m;
}

/* The beeper, for as many frames as the Специалист's sound would last; zx_beep's half-wave is
 * 61 + 24 * loops T-states of 3.5 MHz. */
static void plat_beep(unsigned period, unsigned cycles) {
    unsigned frames = (unsigned)((unsigned long)period * cycles * 3 / 2000);
    unsigned loops = period * 105u / 24u;
    zx_beep((uint8_t)(zx_frames + (frames ? frames : 1)), (uint16_t)(loops > 3 ? loops - 2 : 1));
}
#endif

#elif defined(X80_TARGET_RK86) || defined(X80_TARGET_RK86_16K) || defined(X80_TARGET_MIKROSHA) || \
    defined(X80_TARGET_KRISTA) || defined(X80_TARGET_APOGEY) || defined(X80_TARGET_PARTNER)
/* ------------------------------------------------------------------------- */
/* Радио-86РК and its kin: the monitor's screen of 64 by 25, written to       */
/* ------------------------------------------------------------------------- */
/* A cell of the field is two characters, as on a terminal, put straight into video memory (RK_AT):
 * no colours, and no clock -- a tick is a delay for the machine's speed. The keys are the
 * monitor's, the one held now (rk_inkey). Strings are in KOI-7, as the screen shows them: the
 * Latin letters capitals. */
#include <rk86.h>

#define FX 22 /* the field's left column */
#define FY 1

#define TITLE_X 6
#define TITLE_Y 1
#define INFO_X 4
#define INFO_Y 3
#define HELP_X 3
#define HELP_Y 6
#define DEMO_X 4
#define DEMO_Y 21
#define PANEL_X 48
#define NEXT_Y 1
#define SCORE_Y 8
#define LINES_Y 11
#define LEVEL_Y 14
#define NUMBER_DY 1
#define MSG_CX (FX + W)
#define MSG_Y 9
#define PAUSE_Y 11

/* A fiftieth of a second, the work aside: steps of the delay loop for the machine's clock, as long
 * as the five seconds of the title last five in Emu80 -- the Радио-86РК's and the Микроша's 1.78
 * MHz, the Партнёр's 2 MHz, the Апогей's 2.5 MHz less what its screen takes. */
#if defined(X80_TARGET_APOGEY)
#define TICK_LOOPS 1515
#elif defined(X80_TARGET_PARTNER)
#define TICK_LOOPS 1430
#else
#define TICK_LOOPS 1400
#endif

static const char *const help[] = {"<- ->  MOVE", "UP    TURN", "DOWN  SOFT", "SPACE DROP",
                                   "ВК    PAUSE", "Q     QUIT", 0};

static void put(int x, int y, const char *s) {
    while (*s) RK_AT(x++, y) = (unsigned char)*s++;
}

/* The cursor out of the way, in the bottom right corner. */
static void plat_cls(void) {
    rk_cls();
    rk_locate(RK_COLS - 1, RK_ROWS - 1);
}

static void plat_init(void) { plat_cls(); }

static void plat_char(int cx, int cy, unsigned char color, char ch) {
    (void)color;
    RK_AT(cx, cy) = (unsigned char)ch;
}

static void plat_field_cell(int x, int y, unsigned char value) {
    put(FX + 2 * x, FY + y, value == 0 ? " ." : value & FLASH ? "##" : value & GHOST ? "::" : "[]");
}

static void plat_next_cell(int c, int r, unsigned char value) {
    put(PANEL_X + 2 * c, NEXT_Y + 2 + r, value ? "[]" : "  ");
}

static void plat_walls(void) {
    for (int y = FY; y < FY + H; y++) {
        put(FX - 2, y, "<!");
        put(FX + 2 * W, y, "!>");
    }
    put(FX - 2, FY + H, "<!====================!>");
    put(FX, FY + H + 1, "\\/\\/\\/\\/\\/\\/\\/\\/\\/\\/");
}

static void plat_tick(void) {
    for (unsigned i = 0; i < TICK_LOOPS; i++) __asm__ volatile("");
}

static unsigned plat_keys(void) {
    switch (rk_inkey()) {
        case RK_KEY_LEFT: return K_LEFT;
        case RK_KEY_RIGHT: return K_RIGHT;
        case RK_KEY_UP: return K_UP;
        case RK_KEY_DOWN: return K_DOWN;
        case ' ': return K_SPACE;
        case RK_KEY_ENTER:
        case 0x0A: return K_ENTER; /* ВК, ПС */
        case 'Q':
            /* Let go first, or the monitor takes it for a command typed at its prompt. */
            while (rk_inkey() >= 0) {
            }
            rk_cls();
            rk_monitor();
            return 0;
        default: return 0;
    }
}

/* The monitor's bell, which takes a while: for the end of a game only. */
static void plat_beep(unsigned period, unsigned cycles) {
    (void)cycles;
    if (period >= 200) rk_beep();
}

#elif defined(X80_TARGET_CPM)
/* ------------------------------------------------------------------------- */
/* CP/M: a VT100 (ANSI) terminal of 80 by 24, through the BDOS               */
/* ------------------------------------------------------------------------- */
/* A cell of the field is two characters of the terminal. Everything goes through BDOS function 6,
 * direct console input and output: it neither echoes nor stops at ^S, which is the left arrow of
 * the WordStar keys that CP/M's terminals and emulators send for the arrows. */
#include <stdlib.h>

#define FX 30 /* the field's left column on the terminal */
#define FY 2

#define TITLE_X 6
#define TITLE_Y 2
#define INFO_X 4
#define INFO_Y 4
#define HELP_X 4
#define HELP_Y 8
#define DEMO_X 4
#define DEMO_Y 22
#define PANEL_X 56
#define NEXT_Y 2
#define SCORE_Y 8
#define LINES_Y 11
#define LEVEL_Y 14
#define NUMBER_DY 1
#define MSG_CX 40
#define MSG_Y 10
#define PAUSE_Y 12

static const char *const help[] = {"<- ->  MOVE", "UP    TURN", "DOWN  SOFT", "SPACE DROP",
                                   "ENTER PAUSE", "Q     QUIT", 0};

static void con_out(char c) { __asm__ volatile("LD E,A\n\tLD C,6\n\tCALL 5" : : "a"(c)); }

static unsigned char con_key(void) {
    unsigned char c;
    __asm__ volatile("LD C,6\n\tLD E,0FFH\n\tCALL 5" : "=a"(c));
    return c;
}

/* Where the terminal's cursor is and what colour it writes, so that neither is sent again when
 * it has not changed: at 9600 baud a byte is a millisecond. */
static int term_x = -1, term_y = -1, term_color = -1;

static void term_str(const char *s) {
    while (*s) con_out(*s++);
}

static void term_num(int n) {
    if (n >= 10) term_num(n / 10);
    con_out((char)('0' + n % 10));
}

static void term_at(int x, int y) {
    if (x == term_x && y == term_y) return;
    con_out(27);
    con_out('[');
    term_num(y + 1);
    con_out(';');
    term_num(x + 1);
    con_out('H');
    term_x = x;
    term_y = y;
}

static void term_ink(unsigned char color) {
    /* ANSI numbers the colours red 1, green 2, blue 4. */
    static const char ansi[8] = {'0', '4', '2', '6', '1', '5', '3', '7'};
    if (color == term_color) return;
    term_str("\x1b[1;3");
    con_out(ansi[color]);
    con_out('m');
    term_color = color;
}

static void term_put(int x, int y, unsigned char color, const char *s) {
    term_at(x, y);
    term_ink(color);
    while (*s) {
        con_out(*s++);
        term_x++;
    }
}

static void plat_cls(void) {
    term_str("\x1b[0m\x1b[2J\x1b[?25l");
    term_x = term_y = term_color = -1;
}

static void plat_init(void) { plat_cls(); }

/* Back to CP/M, the terminal as it was. */
static void quit(void) {
    term_str("\x1b[0m\x1b[2J\x1b[H\x1b[?25h");
    exit(0);
}

static void plat_char(int cx, int cy, unsigned char color, char ch) {
    char s[2] = {ch, 0};
    term_put(cx, cy, color, s);
}

static void plat_field_cell(int x, int y, unsigned char value) {
    const char *s = value == 0 ? " ." : value & FLASH ? "##" : value & GHOST ? "::" : "[]";
    term_put(FX + 2 * x, FY + y, cell_color(value), s);
}

static void plat_next_cell(int c, int r, unsigned char value) {
    term_put(PANEL_X + 2 * c, NEXT_Y + 2 + r, piece_color[value & 7], value ? "[]" : "  ");
}

static void plat_walls(void) {
    for (int y = FY; y < FY + H; y++) {
        term_put(FX - 2, y, C_MAGENTA, "<!");
        term_put(FX + 2 * W, y, C_MAGENTA, "!>");
    }
    term_put(FX - 2, FY + H, C_MAGENTA, "<!====================!>");
    term_put(FX, FY + H + 1, C_MAGENTA, "\\/\\/\\/\\/\\/\\/\\/\\/\\/\\/");
}

/* No clock: the work plus a delay, for a 2 MHz 8080 (NTVCM: -s:2000000). */
static void plat_tick(void) {
    for (unsigned i = 0; i < 1390; i++) __asm__ volatile("");
}

/* What was typed since the last tick: a terminal sends a key when it is pressed, and again as it
 * repeats, not while it is held. The arrows as the WordStar keys (^S ^D ^E ^X) or as VT100's
 * ESC [ A..D; A D W S as well. */
static unsigned plat_keys(void) {
    unsigned m = 0;
    for (unsigned char c; (c = con_key()) != 0;) {
        if (c == 27 && con_key() == '[') {
            c = con_key();
            if (c == 'A') m |= K_UP;
            else if (c == 'B') m |= K_DOWN;
            else if (c == 'C') m |= K_RIGHT;
            else if (c == 'D') m |= K_LEFT;
            continue;
        }
        if (c >= 'a' && c <= 'z') c = (unsigned char)(c - 32);
        switch (c) {
            case 19: case 'A': m |= K_LEFT; break;
            case 4: case 'D': m |= K_RIGHT; break;
            case 5: case 'W': m |= K_UP; break;
            case 24: case 'S': m |= K_DOWN; break;
            case ' ': m |= K_SPACE; break;
            case 13: case 10: m |= K_ENTER; break;
            case 'Q': case 3: quit(); break;
        }
    }
    return m;
}

static void plat_beep(unsigned period, unsigned cycles) {
    (void)period;
    (void)cycles;
}

#elif defined(X80_TARGET_TEST)
/* ------------------------------------------------------------------------- */
/* The test machine of x80run: no screen, no keys -- a demonstration game     */
/* ------------------------------------------------------------------------- */
/* The machine plays DEMO_PIECES pieces by itself, and the board it ends with is printed. Nothing
 * here depends on time or on keys, so the game is the same at every run: a check of the
 * compiler as much as of the game. */
#include <stdio.h>

#define DEMO_PIECES 60

#define TITLE_X 0
#define TITLE_Y 0
#define INFO_X 0
#define INFO_Y 0
#define HELP_X 0
#define HELP_Y 0
#define DEMO_X 0
#define DEMO_Y 0
#define PANEL_X 0
#define NEXT_Y 0
#define SCORE_Y 0
#define LINES_Y 0
#define LEVEL_Y 0
#define NUMBER_DY 0
#define MSG_CX 0
#define MSG_Y 0
#define PAUSE_Y 0

static const char *const help[] = {0};

static void plat_init(void) {}
static void plat_cls(void) {}
static void plat_char(int cx, int cy, unsigned char color, char ch) {
    (void)cx, (void)cy, (void)color, (void)ch;
}
static void plat_field_cell(int x, int y, unsigned char value) { (void)x, (void)y, (void)value; }
static void plat_next_cell(int c, int r, unsigned char value) { (void)c, (void)r, (void)value; }
static void plat_walls(void) {}
static void plat_tick(void) {}
static unsigned plat_keys(void) { return 0; }
static void plat_beep(unsigned period, unsigned cycles) { (void)period, (void)cycles; }

#else
#error "build with x80cc --target=specialist, vector, lviv, zx, rk86 (or its kin), pk8000, korvet, okean, msx, sms, cpm or test"
#endif

/* ========================================================================= */
/* Drawing                                                                   */
/* ========================================================================= */

static void text(int cx, int cy, unsigned char color, const char *s) {
    while (*s) plat_char(cx++, cy, color, *s++);
}

/* A message over the middle of the field. */
static void message(int cy, unsigned char color, const char *s) {
    int n = 0;
    while (s[n]) n++;
    text(MSG_CX - (n + 1) / 2, cy, color, s);
}

/* A number, right-aligned in `width` characters. */
static void number(int cx, int cy, unsigned char color, long v, int width) {
    char buf[12];
    int n = 0;
    do {
        buf[n++] = (char)('0' + (int)(v % 10));
        v /= 10;
    } while (v && n < 11);
    for (int i = 0; i < width - n; i++) plat_char(cx++, cy, color, ' ');
    while (n) plat_char(cx++, cy, color, buf[--n]);
}

/* ========================================================================= */
/* The game                                                                  */
/* ========================================================================= */

/* Each rotation as a 4x4 bitmap, bit 15 the top-left; the four rotations clockwise, the first
 * the flat one a piece appears in. */
static const unsigned shapes[7][4] = {
    {0x0F00, 0x2222, 0x00F0, 0x4444}, /* I */
    {0x6600, 0x6600, 0x6600, 0x6600}, /* O */
    {0x4E00, 0x4640, 0x0E40, 0x4C40}, /* T */
    {0x6C00, 0x4620, 0x06C0, 0x8C40}, /* S */
    {0xC600, 0x2640, 0x0C60, 0x4C80}, /* Z */
    {0x8E00, 0x6440, 0x0E20, 0x44C0}, /* J */
    {0x2E00, 0x4460, 0x0E80, 0xC440}, /* L */
};

static unsigned char board[H][W];
static unsigned char shown[H][W]; /* what is on the screen, 0xFF for unknown */

static int cur, rot, px, py; /* the falling piece */
static int next_piece;
static long score;
static int lines, level, pieces;
static unsigned char bag[7];
static int bag_left;
static unsigned short seed = 0x2C4Du; /* sixteen bits on any machine */
static unsigned char next_shown = 0xFF;

static unsigned rnd(void) {
    /* xorshift, sixteen bits. */
    seed ^= seed << 7;
    seed ^= seed >> 9;
    seed ^= seed << 8;
    return seed;
}

/* Seven pieces in a random order, then seven more: no long droughts. */
static int take_from_bag(void) {
    if (!bag_left) {
        for (int i = 0; i < 7; i++) bag[i] = (unsigned char)i;
        for (int i = 6; i > 0; i--) {
            int j = (int)(rnd() % (unsigned)(i + 1));
            unsigned char t = bag[i];
            bag[i] = bag[j];
            bag[j] = t;
        }
        bag_left = 7;
    }
    return bag[--bag_left];
}

/* The four blocks of every piece in every rotation, as offsets in its 4x4 box: taken out of the
 * bitmaps once at the start, so that testing a position is four lookups rather than sixteen
 * bit tests with a variable shift each. */
static signed char block_x[7][4][4], block_y[7][4][4];

static void make_blocks(void) {
    for (int t = 0; t < 7; t++)
        for (int r = 0; r < 4; r++) {
            unsigned m = shapes[t][r], bit = 0x8000u;
            int k = 0;
            for (int i = 0; i < 16; i++, bit >>= 1)
                if (m & bit) {
                    block_x[t][r][k] = (signed char)(i & 3);
                    block_y[t][r][k] = (signed char)(i >> 2);
                    k++;
                }
        }
}

static int fits(int t, int r, int x, int y) {
    const signed char *bx = block_x[t][r], *by = block_y[t][r];
    for (int k = 0; k < 4; k++) {
        int cx = x + bx[k], cy = y + by[k];
        if (cx < 0 || cx >= W || cy >= H) return 0;
        if (cy >= 0 && board[cy][cx]) return 0;
    }
    return 1;
}

/* The row of the first block of a shape, so that a piece appears with its top on row 0. */
static int top_row(unsigned m) {
    int r = 0;
    while (r < 3 && !(m & (0xF000u >> (4 * r)))) r++;
    return r;
}

static int spawn(void) {
    cur = next_piece;
    next_piece = take_from_bag();
    rot = 0;
    px = 3;
    py = -top_row(shapes[cur][0]);
    pieces++;
    return fits(cur, rot, px, py);
}

static int drop_distance(void) {
    int d = 0;
    while (fits(cur, rot, px, py + d + 1)) d++;
    return d;
}

/* Where the piece and its ghost were last drawn, for redrawing only what they cover. The ghost's
 * row depends on the column, the rotation and the board, not on how far the piece has fallen,
 * so it is worked out again only when one of those changes. */
static int drawn_cur = -1, drawn_rot, drawn_x, drawn_y, drawn_gy;
static int ghost_y, ghost_valid;

/* What a cell should show now: the piece, else the ghost over an empty cell, else the board. */
static unsigned char cell_value(int cx, int cy) {
    const signed char *bx = block_x[cur][rot], *by = block_y[cur][rot];
    for (int k = 0; k < 4; k++)
        if (px + bx[k] == cx && py + by[k] == cy) return (unsigned char)(cur + 1);
    if (!board[cy][cx])
        for (int k = 0; k < 4; k++)
            if (px + bx[k] == cx && ghost_y + by[k] == cy) return (unsigned char)(GHOST | (cur + 1));
    return board[cy][cx];
}

static void refresh(int cx, int cy) {
    if (cy < 0) return;
    unsigned char v = cell_value(cx, cy);
    if (v != shown[cy][cx]) {
        plat_field_cell(cx, cy, v);
        shown[cy][cx] = v;
    }
}

/* The piece has moved: the cells it and its ghost covered before and cover now, sixteen at most. */
static void update_piece(void) {
    if (!ghost_valid) {
        ghost_y = py + drop_distance();
        ghost_valid = 1;
    }
    if (drawn_cur >= 0) {
        const signed char *bx = block_x[drawn_cur][drawn_rot], *by = block_y[drawn_cur][drawn_rot];
        for (int k = 0; k < 4; k++) {
            refresh(drawn_x + bx[k], drawn_y + by[k]);
            refresh(drawn_x + bx[k], drawn_gy + by[k]);
        }
    }
    const signed char *bx = block_x[cur][rot], *by = block_y[cur][rot];
    for (int k = 0; k < 4; k++) {
        refresh(px + bx[k], py + by[k]);
        refresh(px + bx[k], ghost_y + by[k]);
    }
    drawn_cur = cur;
    drawn_rot = rot;
    drawn_x = px;
    drawn_y = py;
    drawn_gy = ghost_y;
}

/* The field as it should look: the board, the ghost, the piece. Cells that differ from what is
 * shown are redrawn. */
static void render_field(int show_piece) {
    static unsigned char want[H][W];
    {
        const unsigned char *b = &board[0][0];
        unsigned char *w = &want[0][0];
        for (int i = 0; i < W * H; i++) *w++ = *b++;
    }
    if (show_piece) {
        const signed char *bx = block_x[cur][rot], *by = block_y[cur][rot];
        int g = drop_distance();
        ghost_y = py + g;
        ghost_valid = 1;
        drawn_cur = cur;
        drawn_rot = rot;
        drawn_x = px;
        drawn_y = py;
        drawn_gy = ghost_y;
        for (int k = 0; k < 4; k++) {
            int cx = px + bx[k], cy = py + g + by[k];
            if (cy >= 0 && !want[cy][cx]) want[cy][cx] = (unsigned char)(GHOST | (cur + 1));
        }
        for (int k = 0; k < 4; k++) {
            int cx = px + bx[k], cy = py + by[k];
            if (cy >= 0) want[cy][cx] = (unsigned char)(cur + 1);
        }
    }
    /* One pass over both, flat; the position is counted along rather than computed. */
    const unsigned char *w = &want[0][0];
    unsigned char *s = &shown[0][0];
    int x = 0, y = 0;
    for (int i = 0; i < W * H; i++, w++, s++) {
        if (*w != *s) {
            plat_field_cell(x, y, *w);
            *s = *w;
        }
        if (++x == W) {
            x = 0;
            y++;
        }
    }
}

/* The next piece, in the panel: four cells by two. */
static void render_next(void) {
    if (next_shown == (unsigned char)next_piece) return;
    next_shown = (unsigned char)next_piece;
    unsigned m = shapes[next_piece][0];
    int top = top_row(m);
    for (int r = 0; r < 2; r++)
        for (int c = 0; c < 4; c++) {
            int i = (top + r) * 4 + c;
            plat_next_cell(c, r, (m & (0x8000u >> i)) ? (unsigned char)(next_piece + 1) : 0);
        }
}

/* The numbers, when they have changed: a long printed is eight divisions by ten. */
static long score_shown = -1;
static int lines_shown = -1, level_shown = -1;

static void render_stats(void) {
    if (score != score_shown) number(PANEL_X, SCORE_Y + NUMBER_DY, C_WHITE, score_shown = score, 8);
    if (lines != lines_shown) number(PANEL_X, LINES_Y + NUMBER_DY, C_WHITE, lines_shown = lines, 8);
    if (level != level_shown) number(PANEL_X, LEVEL_Y + NUMBER_DY, C_WHITE, level_shown = level, 8);
}

static void frame(void) {
    plat_cls();
    plat_walls();

    /* The title, a colour to a letter. */
    static const char title[] = "TETRIS";
    static const unsigned char title_colors[6] = {C_RED, C_YELLOW, C_GREEN, C_CYAN, C_BLUE, C_MAGENTA};
    for (int i = 0; i < 6; i++) plat_char(TITLE_X + i, TITLE_Y, title_colors[i], title[i]);
    text(INFO_X, INFO_Y, C_WHITE, "X80CC  C23");
    if (help[0]) text(HELP_X, HELP_Y, C_CYAN, "KEYS:");
    for (int i = 0; help[i]; i++) text(HELP_X, HELP_Y + 2 + 2 * i, C_WHITE, help[i]);

    text(PANEL_X, NEXT_Y, C_CYAN, "NEXT");
    text(PANEL_X, SCORE_Y, C_CYAN, "SCORE");
    text(PANEL_X, LINES_Y, C_CYAN, "LINES");
    text(PANEL_X, LEVEL_Y, C_CYAN, "LEVEL");

    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) shown[y][x] = 0xFF;
    next_shown = 0xFF;
    score_shown = -1;
    lines_shown = -1;
    level_shown = -1;
}

/* ------------------------------------------------------------------------- */
/* Time and keys                                                             */
/* ------------------------------------------------------------------------- */

static unsigned keys, keys_before;

static void read_keys(void) {
    keys_before = keys;
    keys = plat_keys();
    seed += keys + 1; /* the player's timing stirs the generator */
}

static int pressed(unsigned key) { return (keys & key) && !(keys_before & key); }

/* Ticks per row, by level: from the arcade's, for fifty ticks a second. */
static const unsigned char gravity[16] = {40, 36, 32, 27, 23, 19, 15, 11, 7, 6, 5, 5, 4, 4, 3, 3};

/* Waits for Enter; gives up after `timeout` ticks, if that is not zero. True if it was pressed. */
static int wait_for_enter(int timeout) {
    for (int t = 0; !timeout || t < timeout; t++) {
        read_keys();
        rnd();
        plat_tick();
        if (pressed(K_ENTER)) return 1;
    }
    return 0;
}

/* Lines that are full flash, then go; returns how many. */
static int clear_lines(void) {
    int full[4], n = 0;
    for (int y = 0; y < H && n < 4; y++) {
        int x = 0;
        while (x < W && board[y][x]) x++;
        if (x == W) full[n++] = y;
    }
    if (!n) return 0;
    for (int blink = 0; blink < 3; blink++) {
        for (int k = 0; k < n; k++)
            for (int x = 0; x < W; x++)
                board[full[k]][x] = (unsigned char)((blink & 1) ? (board[full[k]][x] & 7) : FLASH);
        render_field(0);
        plat_beep(60 + 30 * blink, 40);
        for (int t = 0; t < 4; t++) plat_tick();
    }
    for (int k = 0; k < n; k++) {
        for (int y = full[k]; y > 0; y--)
            for (int x = 0; x < W; x++) board[y][x] = board[y - 1][x];
        for (int x = 0; x < W; x++) board[0][x] = 0;
    }
    return n;
}

/* Writes the piece into the board -- or, with value 0, takes it out again. */
static void place(int t, int r, int x, int y, unsigned char value) {
    for (int k = 0; k < 4; k++) {
        int cy = y + block_y[t][r][k];
        if (cy >= 0) board[cy][x + block_x[t][r][k]] = value;
    }
}

static void lock_piece(void) {
    place(cur, rot, px, py, (unsigned char)(cur + 1));
    ghost_valid = 0; /* the board has changed under it */
    plat_beep(20, 6);
    int n = clear_lines();
    static const int points[5] = {0, 40, 100, 300, 1200};
    score += (long)points[n] * (level + 1);
    lines += n;
    level = lines / 10;
    if (level > 15) level = 15;
}

static int try_rotate(void) {
    int r = (rot + 1) & 3;
    static const int kicks[5] = {0, -1, 1, -2, 2};
    for (int k = 0; k < 5; k++)
        if (fits(cur, r, px + kicks[k], py)) {
            rot = r;
            px += kicks[k];
            return 1;
        }
    return 0;
}

/* ------------------------------------------------------------------------- */
/* The demonstration                                                         */
/* ------------------------------------------------------------------------- */

/* How good the board is, in the terms of El-Tetris (Yiyuan Lee): lines made count for it, and the
 * total height, the holes under the surface and the unevenness of the surface against it. The
 * weights are his, times a hundred, so that sixteen bits are enough. */
static int evaluate(void) {
    int heights = 0, holes = 0, bumps = 0, prev = -1, full = 0;
    for (int x = 0; x < W; x++) {
        int y = 0;
        while (y < H && !board[y][x]) y++;
        int h = H - y;
        heights += h;
        for (; y < H; y++)
            if (!board[y][x]) holes++;
        if (prev >= 0) bumps += h > prev ? h - prev : prev - h;
        prev = h;
    }
    for (int y = 0; y < H; y++) {
        int x = 0;
        while (x < W && board[y][x]) x++;
        if (x == W) full++;
    }
    return 76 * full - 51 * heights - 36 * holes - 18 * bumps;
}

static int ai_rot, ai_x;

/* Every rotation in every column, dropped straight down from where the piece is, and the best. */
static void ai_plan(void) {
    int best = -32767;
    ai_rot = rot;
    ai_x = px;
    int rotations = cur == 1 ? 1 : (cur == 0 || cur == 3 || cur == 4) ? 2 : 4;
    for (int r = 0; r < rotations; r++)
        for (int x = -2; x < W; x++) {
            if (!fits(cur, r, x, py)) continue;
            int y = py;
            while (fits(cur, r, x, y + 1)) y++;
            place(cur, r, x, y, (unsigned char)(cur + 1));
            int s = evaluate();
            place(cur, r, x, y, 0);
            if (s > best) {
                best = s;
                ai_rot = r;
                ai_x = x;
            }
        }
}

/* One step towards the plan, every few ticks, so that it can be watched: turn, then slide, then
 * drop. */
static void ai_step(void) {
    if (rot != ai_rot) {
        if (!try_rotate()) ai_rot = rot;
    } else if (px < ai_x) {
        if (fits(cur, rot, px + 1, py)) px++;
        else ai_x = px;
    } else if (px > ai_x) {
        if (fits(cur, rot, px - 1, py)) px--;
        else ai_x = px;
    } else {
        py += drop_distance();
    }
}

/* ------------------------------------------------------------------------- */
/* A game                                                                    */
/* ------------------------------------------------------------------------- */

/* Plays until the stack reaches the top, or -- in a demonstration -- until a key is pressed.
 * Returns false if it was a key. */
static int game(int demo) {
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) board[y][x] = 0;
    score = 0;
    lines = 0;
    level = 0;
    pieces = 0;
    bag_left = 0;
    frame();
    if (demo) text(DEMO_X, DEMO_Y, C_RED, "DEMO");
    next_piece = take_from_bag();
    spawn();
    if (demo) ai_plan();

    int fall = 0, das = 0, soft = 0, pace = 0;
    /* The whole field is compared only when lines have gone, the game has started or the pause
     * has written over it; otherwise only what the piece covers is redrawn, when it moves. */
    int full = 1, drawn_lines = lines;
    for (;;) {
        if (lines != drawn_lines) {
            full = 1;
            drawn_lines = lines;
        }
        if (cur != drawn_cur || rot != drawn_rot || px != drawn_x) ghost_valid = 0;
        if (full) {
            render_field(1);
            full = 0;
        } else if (!ghost_valid || py != drawn_y) {
            update_piece();
        }
        render_next();
        render_stats();
        plat_tick();
        read_keys();

        if (demo) {
            if (keys) return 0;
            if (++pace >= 4) {
                pace = 0;
                ai_step();
            }
        } else {
            if (pressed(K_ENTER)) {
                message(PAUSE_Y, C_YELLOW, "PAUSE");
                wait_for_enter(0);
                /* The word was written over the field: all of it is redrawn. */
                for (int y = 0; y < H; y++)
                    for (int x = 0; x < W; x++) shown[y][x] = 0xFF;
                full = 1;
                continue;
            }

            /* Sideways: at once, then after a pause, then quickly. */
            int dir = 0;
            if (keys & K_LEFT) dir = -1;
            if (keys & K_RIGHT) dir = 1;
            if (dir) {
                if (pressed(K_LEFT) || pressed(K_RIGHT)) {
                    das = 0;
                    if (fits(cur, rot, px + dir, py)) px += dir;
                } else if (++das >= 10 && (das - 10) % 3 == 0) {
                    if (fits(cur, rot, px + dir, py)) px += dir;
                }
            }

            if (pressed(K_UP)) try_rotate();

            if (pressed(K_SPACE)) {
                int d = drop_distance();
                py += d;
                score += 2 * d;
                fall = 1000;
            }

            if (keys & K_DOWN) {
                if (++soft >= 2) {
                    soft = 0;
                    fall = 1000;
                    score++;
                }
            }
        }

        if (++fall >= gravity[level]) {
            fall = 0;
            if (fits(cur, rot, px, py + 1)) {
                py++;
            } else {
                lock_piece();
#ifdef DEMO_PIECES
                if (pieces >= DEMO_PIECES) return 1;
#endif
                if (!spawn()) return 1;
                if (demo) ai_plan();
            }
        }
    }
}

#ifdef X80_TARGET_TEST
/* The test machine: one demonstration game, and the board it ended with, a letter for each
 * piece's block. */
int main(void) {
    make_blocks();
    game(1);
    printf("TETRIS: the machine played %d pieces: %d lines, score %ld\n\n", pieces, lines, score);
    for (int y = 0; y < H; y++) {
        putchar('|');
        for (int x = 0; x < W; x++) putchar(board[y][x] ? "IOTSZJL"[(board[y][x] & 7) - 1] : '.');
        puts("|");
    }
    puts("+----------+");
    return 0;
}
#else
int main(void) {
    plat_init();
    make_blocks();
    for (;;) {
        frame();
#ifdef MSG_TWO_LINES
        message(MSG_Y, C_YELLOW, "PRESS");
        message(MSG_Y + 2, C_YELLOW, "ENTER");
#else
        message(MSG_Y, C_YELLOW, "PRESS ENTER");
#endif
        render_stats();
        /* Five seconds on the title, then the machine plays by itself. */
        int demo = !wait_for_enter(250);
        if (!game(demo)) continue;
        render_field(0);
        message(MSG_Y, C_RED, "GAME OVER");
        plat_beep(200, 60);
        wait_for_enter(demo ? 150 : 0);
    }
}
#endif
