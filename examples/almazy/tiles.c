/* tiles.c -- what the cave looks like, and the text.
 *
 * A cell of the cave is a character cell of the screen, eight pixels by eight -- eight
 * consecutive bytes of video memory, since the Specialist addresses its screen by columns -- and
 * each of its eight rows has a colour of its own, because colour belongs to a byte. So a tile is
 * sixteen bytes: the pixels and the colours, drawn row by row, the colour first.
 *
 * What is on the screen is remembered, cell by cell, as the tile drawn there, and a refresh draws
 * only the cells whose tile has changed: a cave of 880 cells is compared every tick and a few
 * dozen are drawn.
 */
#include "boulder.h"

#if defined(VECTOR06C) || defined(LVIV) || defined(ZX_SPECTRUM) || defined(PK8000) || \
    defined(PARTNER) || defined(APOGEY) || defined(RK86) || defined(MIKROSHA) || defined(KRISTA) || \
    defined(CPM_TERM) || defined(KORVET) || defined(OKEAN) || defined(MSX) || \
    defined(MASTER_SYSTEM)
#define TILE_ART_CONST const
#else
#define TILE_ART_CONST
#endif
#include "tiles_art.inc"

#ifdef VECTOR06C

/* On the Vector a cell is 32 bytes -- eight of each of four planes -- and colour is a matter of
 * which planes a row's pixels go to. The pictures above are kept as they are drawn, a colour to a
 * row, and made into planes once, when the game starts. */
static uint8_t planar[TL_NUM][32];

uint8_t colour_scheme = SCHEME_8;

/* In sixteen colours the pictures are the sixteen-colour ones, the palette RGBI; in eight, the
 * palette's first eight are the eight of the Specialist's module. */
static void make_planar(void) {
    for (uint8_t t = 0; t < TL_NUM; t++)
        for (uint8_t r = 0; r < 8; r++) {
            uint8_t color = colour_scheme == SCHEME_16 ? (uint8_t)(tile_col16[t][r] >> 4) : tile_art[t][2 * r];
            uint8_t bits = tile_art[t][2 * r + 1];
            for (uint8_t plane = 0; plane < 4; plane++)
                planar[t][plane * 8 + (7 - r)] = (color & (8u >> plane)) ? bits : 0;
        }
}

void tile_draw(uint8_t cx, uint8_t cy, uint8_t tile) { vc_tile(cx, cy, planar[tile]); }

#elif defined(ZX_SPECTRUM)

/* On the Spectrum a cell has one colour for its dots: each picture the colour most of its dots
 * have in the sixteen-colour pictures, whose RGBI is the Spectrum's eight and bright -- but for
 * grey, bright black, which the Spectrum shows as black: its grey is white without bright. */
uint8_t tile_attr[TL_NUM];

static void make_attrs(void) {
    for (uint8_t t = 0; t < TL_NUM; t++) {
        uint8_t dots[16] = {0}, best = 0;
        for (uint8_t r = 0; r < 8; r++) {
            uint8_t bits = tile_art[t][2 * r + 1], n = 0;
            for (; bits; bits &= (uint8_t)(bits - 1)) n++;
            uint8_t c = tile_col16[t][r] >> 4;
            dots[c == 8 ? 7 : c] += n; /* bright black, the MX2's grey: the Spectrum's is white */
        }
        for (uint8_t c = 1; c < 16; c++)
            if (dots[c] > dots[best]) best = c;
        tile_attr[t] = (uint8_t)(zx_ink(best & 7) | ((best & 8) ? ZX_BRIGHT : 0));
    }
    /* Where the most dots do not say it: the boulders, whose yellow would be gold, dim; the
     * diamonds, whose sparkle is a colour for each row, cyan and white in turn; the player,
     * whose white would be the steel's, bright. */
    static const uint8_t fixed[][2] = {
        {TL_BOULDER, 6},
        {TL_DIAMOND0, 5 | ZX_BRIGHT}, {TL_DIAMOND1, 7 | ZX_BRIGHT},
        {TL_DIAMOND2, 5 | ZX_BRIGHT}, {TL_DIAMOND3, 5},
        {TL_STAND, 7 | ZX_BRIGHT}, {TL_IDLE, 7 | ZX_BRIGHT}, {TL_RIGHT0, 7 | ZX_BRIGHT},
        {TL_RIGHT1, 7 | ZX_BRIGHT}, {TL_LEFT0, 7 | ZX_BRIGHT}, {TL_LEFT1, 7 | ZX_BRIGHT},
    };
    for (uint8_t k = 0; k < sizeof fixed / sizeof fixed[0]; k++) tile_attr[fixed[k][0]] = fixed[k][1];
}

void tile_draw(uint8_t cx, uint8_t cy, uint8_t tile) { zx_tile(cx, cy, tile_art[tile], tile_attr[tile]); }

#elif defined(PK8000)

/* On the ПК8000 each row of a cell has its own two colours, the dots' and the background's: the
 * sixteen-colour pictures as they are, each row's colour on black. A cell is its eight rows of
 * dots and their eight colour bytes, made once. */
static uint8_t tile_dots[TL_NUM][8], tile_cols[TL_NUM][8];

/* RGBI -- bit 3 bright, then red, green and blue -- in the machine's sixteen: black, then the pairs
 * dark and bright of green 2/3, blue 4/5, cyan 6/7, red 8/9, yellow 10/11, magenta 12/13, and grey
 * and white 14/15. Grey and silver are both its grey. */
static const uint8_t pk_of_rgbi[16] = {0, 4, 2, 6, 8, 12, 10, 14, 14, 5, 3, 7, 9, 13, 11, 15};

static void make_cells(void) {
    for (uint8_t t = 0; t < TL_NUM; t++)
        for (uint8_t r = 0; r < 8; r++) {
            tile_dots[t][r] = tile_art[t][2 * r + 1];
            tile_cols[t][r] = pk_of_rgbi[tile_col16[t][r] >> 4];
        }
}

void tile_draw(uint8_t cx, uint8_t cy, uint8_t tile) { pk_gfx_cell(cx, cy, tile_dots[tile], tile_cols[tile]); }

#elif defined(MSX)

/* On the MSX as on the ПК8000: each row its two colours, the dots' in the high four bits, black in
 * the low; the sixteen-colour pictures' RGBI as the video chip's colours. */
static uint8_t tile_dots[TL_NUM][8], tile_cols[TL_NUM][8];

static const uint8_t msx_of_rgbi[16] = {
    MSX_BLACK, MSX_DARK_BLUE, MSX_DARK_GREEN, MSX_CYAN, MSX_DARK_RED, MSX_MAGENTA, MSX_DARK_YELLOW, MSX_GREY,
    MSX_GREY, MSX_LIGHT_BLUE, MSX_LIGHT_GREEN, MSX_CYAN, MSX_LIGHT_RED, MSX_MAGENTA, MSX_LIGHT_YELLOW, MSX_WHITE,
};

static void make_cells(void) {
    for (uint8_t t = 0; t < TL_NUM; t++)
        for (uint8_t r = 0; r < 8; r++) {
            tile_dots[t][r] = tile_art[t][2 * r + 1];
            tile_cols[t][r] = MSX_INK(msx_of_rgbi[tile_col16[t][r] >> 4], MSX_BLACK);
        }
}

void tile_draw(uint8_t cx, uint8_t cy, uint8_t tile) { msx_gfx_cell(cx, cy, tile_dots[tile], tile_cols[tile]); }

#elif defined(MASTER_SYSTEM)

/* On the Master System each picture is a tile, TILE_BASE + its number, made once: a row's dots in
 * the colour of the row of the sixteen-colour pictures -- the palette is their RGBI (frames.c) --
 * on black. */
static void make_tiles(void) {
    for (uint8_t t = 0; t < TL_NUM; t++) {
        uint8_t tile[32], *p = tile;
        for (uint8_t r = 0; r < 8; r++) {
            uint8_t dots = tile_art[t][2 * r + 1], c = (uint8_t)(tile_col16[t][r] >> 4);
            for (uint8_t plane = 1; plane < 16; plane <<= 1) *p++ = c & plane ? dots : 0;
        }
        sms_tile(TILE_BASE + t, tile);
    }
}

void tile_draw(uint8_t cx, uint8_t cy, uint8_t tile) { sms_cell(cx, cy, TILE_BASE + tile); }

#elif defined(KORVET)

/* On the Корвет a picture is drawn as it is, a colour and eight dots a row, each dot two wide
 * (korvet.h, kv_tile). */
void tile_draw(uint8_t cx, uint8_t cy, uint8_t tile) { kv_tile(cx, cy, tile_art[tile]); }

#elif defined(PARTNER)

/* On the Партнёр the МЦПГ draws the cave (rk86.h): a cell is two of its characters, the left four
 * dots and the right four, each dot the colour of its row in the eight-colour pictures and the
 * attribute's black where the picture has none. Tile t is characters 2t+1 and 2t+2, made once; 0
 * is all black, for the bytes of video memory nobody wrote. A line of the screen is the module's,
 * an attribute of black before it, or the display controller's text (text_draw): the line's kind
 * is remembered, and a picture drawn on a line of text is a character standing for it. */
static void make_glyphs(void) {
    uint8_t dots[16];
    for (uint8_t i = 0; i < 16; i++) dots[i] = 0x3F;
    pt_mcpg_glyph(0, dots);
    for (uint8_t t = 0; t < TL_NUM; t++)
        for (uint8_t half = 0; half < 2; half++) {
            for (uint8_t r = 0; r < 8; r++) {
                uint8_t bits = (uint8_t)(tile_art[t][2 * r + 1] << (half * 4)), c = tile_art[t][2 * r];
                uint8_t p0 = bits & 0x80 ? c : 7, p1 = bits & 0x40 ? c : 7;
                uint8_t p2 = bits & 0x20 ? c : 7, p3 = bits & 0x10 ? c : 7;
                dots[2 * r] = (uint8_t)(p0 << 3 | p1);
                dots[2 * r + 1] = (uint8_t)(p2 << 3 | p3);
            }
            pt_mcpg_glyph((uint8_t)(2 * t + 1 + half), dots);
        }
}

static bool text_line[RK_ROWS];

/* What a picture is on a line of text: the diamond a star, the player a man of the font. */
static uint8_t text_icon(uint8_t tile) {
    if (tile >= TL_DIAMOND0 && tile <= TL_DIAMOND3) return '*';
    if (tile >= TL_STAND && tile <= TL_LEFT1) return 0x09;
    return 0;
}

void tile_draw(uint8_t cx, uint8_t cy, uint8_t tile) {
    uint8_t *p = &RK_AT(2 * cx, cy);
    if (text_line[cy]) {
        p[0] = text_icon(tile);
        p[1] = 0;
    } else {
        p[0] = (uint8_t)(2 * tile + 1);
        p[1] = (uint8_t)(2 * tile + 2);
    }
}

/* Line `cy` made text, or pictures again: its attribute, and what it shows already as the other
 * kind -- a picture's characters as the character standing for it, text as nothing. */
static void line_kind(uint8_t cy, bool text) {
    if (text_line[cy] == text) return;
    text_line[cy] = text;
    uint8_t *p = &RK_AT(0, cy);
    p[-1] = text ? PT_ATTR_TEXT : PT_ATTR_BLACK;
    for (uint8_t x = 0; x < RK_COLS; x += 2) {
        uint8_t c = p[x];
        p[x] = text && c && (c & 1) ? text_icon((uint8_t)(c >> 1)) : 0;
        p[x + 1] = 0;
    }
}

void screen_clear(void) {
    for (uint8_t y = 0; y < RK_ROWS; y++) {
        uint8_t *p = &RK_AT(0, y);
        p[-1] = PT_ATTR_BLACK;
        for (uint8_t x = 0; x < RK_COLS; x++) p[x] = 0;
        text_line[y] = false;
    }
}

#elif defined(APOGEY)

/* On the Апогей a cell is two characters of the screen: an attribute, its colour, shown as a
 * blank, and a character of the machine's font -- the pictures are those of the font, in the eight
 * colours. */
static const uint8_t ap_tile[TL_NUM][2] = {
    [TL_SPACE] = {AP_WHITE, 0x00},
    [TL_DIRT] = {AP_RED, 0x7F},
    [TL_BRICK] = {AP_WHITE, '#'},
    [TL_STEEL] = {AP_CYAN, 0x17},
    [TL_MAGIC0] = {AP_WHITE, '#'},
    [TL_MAGIC1] = {AP_YELLOW, '#'},
    [TL_MAGIC2] = {AP_CYAN, '#'},
    [TL_MAGIC3] = {AP_MAGENTA, '#'},
    [TL_BOULDER] = {AP_YELLOW, 0x0C},
    [TL_DIAMOND0] = {AP_CYAN, '*'},
    [TL_DIAMOND1] = {AP_WHITE, '*'},
    [TL_DIAMOND2] = {AP_CYAN, '*'},
    [TL_DIAMOND3] = {AP_WHITE, '+'},
    [TL_STAND] = {AP_WHITE, 0x09},
    [TL_IDLE] = {AP_YELLOW, 0x09},
    [TL_RIGHT0] = {AP_WHITE, 0x09},
    [TL_RIGHT1] = {AP_WHITE, 0x09},
    [TL_LEFT0] = {AP_WHITE, 0x09},
    [TL_LEFT1] = {AP_WHITE, 0x09},
    [TL_EXITBOX] = {AP_WHITE, 0x70},
    [TL_AMOEBA0] = {AP_GREEN, '%'},
    [TL_AMOEBA1] = {AP_GREEN, '&'},
    [TL_AMOEBA2] = {AP_GREEN, '%'},
    [TL_AMOEBA3] = {AP_GREEN, '#'},
    [TL_FIREFLY0] = {AP_YELLOW, 0x0A},
    [TL_FIREFLY1] = {AP_RED, 0x0A},
    [TL_FIREFLY2] = {AP_YELLOW, 0x0A},
    [TL_FIREFLY3] = {AP_WHITE, 0x0A},
    [TL_BUTTERFLY0] = {AP_MAGENTA, 'X'},
    [TL_BUTTERFLY1] = {AP_MAGENTA, 0x1A},
    [TL_BUTTERFLY2] = {AP_BLUE, 'X'},
    [TL_BUTTERFLY3] = {AP_MAGENTA, 0x1A},
    [TL_EXPLODE0] = {AP_WHITE, '*'},
    [TL_EXPLODE1] = {AP_YELLOW, '+'},
    [TL_EXPLODE2] = {AP_RED, '*'},
    [TL_EXPLODE3] = {AP_YELLOW, '.'},
    [TL_EXPLODE4] = {AP_RED, '.'},
    [TL_EXPLODED0] = {AP_WHITE, '*'},
    [TL_EXPLODED1] = {AP_CYAN, '+'},
    [TL_EXPLODED2] = {AP_WHITE, '*'},
    [TL_EXPLODED3] = {AP_CYAN, '+'},
    [TL_EXPLODED4] = {AP_CYAN, '*'},
    [TL_BIRTH0] = {AP_WHITE, 0x17},
    [TL_BIRTH1] = {AP_YELLOW, '*'},
    [TL_BIRTH2] = {AP_WHITE, '+'},
};

void tile_draw(uint8_t cx, uint8_t cy, uint8_t tile) {
    uint8_t *p = &RK_AT(2 * cx, cy);
    p[0] = ap_tile[tile][0];
    p[1] = ap_tile[tile][1];
}

void screen_clear(void) {
    for (uint8_t y = 0; y < RK_ROWS; y++) {
        uint8_t *p = &RK_AT(0, y);
        for (uint8_t x = 0; x < RK_COLS; x += 2) {
            p[x] = AP_WHITE;
            p[x + 1] = 0;
        }
    }
}

#elif defined(RK86) || defined(MIKROSHA) || defined(KRISTA) || defined(CPM_TERM)

/* On the Радио-86РК, the Микроша and the Криста a cell is two characters of the font, side by side,
 * in its one colour: the pictures made of what the three fonts share -- Latin, punctuation, the
 * quarters of a cell (01h..17h) and the man (09h). With no machine, the same in memory, 64 by 24,
 * shown at the end as text. */
static const char rk_tile[TL_NUM][2] = {
    [TL_SPACE] = {0, 0},
    [TL_DIRT] = {0x01, 0x10},
    [TL_BRICK] = {'=', '='},
    [TL_STEEL] = {0x17, 0x17},
    [TL_MAGIC0] = {'=', '='},
    [TL_MAGIC1] = {'#', '='},
    [TL_MAGIC2] = {'=', '#'},
    [TL_MAGIC3] = {'#', '#'},
    [TL_BOULDER] = {'(', ')'},
    [TL_DIAMOND0] = {'<', '>'},
    [TL_DIAMOND1] = {'*', '>'},
    [TL_DIAMOND2] = {'<', '>'},
    [TL_DIAMOND3] = {'<', '*'},
    [TL_STAND] = {0x09, 0},
    [TL_IDLE] = {0, 0x09},
    [TL_RIGHT0] = {0, 0x09},
    [TL_RIGHT1] = {0x09, 0},
    [TL_LEFT0] = {0x09, 0},
    [TL_LEFT1] = {0, 0x09},
    [TL_EXITBOX] = {'[', ']'},
    [TL_AMOEBA0] = {'%', '%'},
    [TL_AMOEBA1] = {'&', '%'},
    [TL_AMOEBA2] = {'%', '&'},
    [TL_AMOEBA3] = {'&', '&'},
    [TL_FIREFLY0] = {'+', '+'},
    [TL_FIREFLY1] = {'X', 'X'},
    [TL_FIREFLY2] = {'+', '+'},
    [TL_FIREFLY3] = {'X', 'X'},
    [TL_BUTTERFLY0] = {'\\', '/'},
    [TL_BUTTERFLY1] = {'/', '\\'},
    [TL_BUTTERFLY2] = {'\\', '/'},
    [TL_BUTTERFLY3] = {'/', '\\'},
    [TL_EXPLODE0] = {'*', '*'},
    [TL_EXPLODE1] = {'+', '+'},
    [TL_EXPLODE2] = {'*', '*'},
    [TL_EXPLODE3] = {'.', '.'},
    [TL_EXPLODE4] = {'.', 0},
    [TL_EXPLODED0] = {'*', '*'},
    [TL_EXPLODED1] = {'+', '+'},
    [TL_EXPLODED2] = {'*', '*'},
    [TL_EXPLODED3] = {'<', '>'},
    [TL_EXPLODED4] = {'<', '>'},
    [TL_BIRTH0] = {0x17, 0x17},
    [TL_BIRTH1] = {'*', '*'},
    [TL_BIRTH2] = {'+', '+'},
};

#ifdef CPM_TERM
/* CP/M's terminal: the pictures' characters in a colour each, the quarters and the man, which a
 * terminal has not, as ASCII. Everything through BDOS function 6, direct console input and output,
 * which neither echoes nor stops at ^S; where the cursor is and what colour it writes are kept, so
 * that neither is sent again when it has not changed. */
static const uint8_t tile_ink[TL_NUM] = {
    [TL_DIRT] = COL_RED,          [TL_BRICK] = COL_RED,         [TL_STEEL] = COL_CYAN,
    [TL_MAGIC0] = COL_WHITE,      [TL_MAGIC1] = COL_YELLOW,     [TL_MAGIC2] = COL_CYAN,
    [TL_MAGIC3] = COL_MAGENTA,    [TL_BOULDER] = COL_YELLOW,    [TL_DIAMOND0] = COL_CYAN,
    [TL_DIAMOND1] = COL_WHITE,    [TL_DIAMOND2] = COL_CYAN,     [TL_DIAMOND3] = COL_WHITE,
    [TL_STAND] = COL_WHITE,       [TL_IDLE] = COL_WHITE,        [TL_RIGHT0] = COL_WHITE,
    [TL_RIGHT1] = COL_WHITE,      [TL_LEFT0] = COL_WHITE,       [TL_LEFT1] = COL_WHITE,
    [TL_EXITBOX] = COL_WHITE,     [TL_AMOEBA0] = COL_GREEN,     [TL_AMOEBA1] = COL_GREEN,
    [TL_AMOEBA2] = COL_GREEN,     [TL_AMOEBA3] = COL_GREEN,     [TL_FIREFLY0] = COL_YELLOW,
    [TL_FIREFLY1] = COL_RED,      [TL_FIREFLY2] = COL_YELLOW,   [TL_FIREFLY3] = COL_RED,
    [TL_BUTTERFLY0] = COL_MAGENTA, [TL_BUTTERFLY1] = COL_BLUE,  [TL_BUTTERFLY2] = COL_MAGENTA,
    [TL_BUTTERFLY3] = COL_BLUE,   [TL_EXPLODE0] = COL_WHITE,    [TL_EXPLODE1] = COL_YELLOW,
    [TL_EXPLODE2] = COL_RED,      [TL_EXPLODE3] = COL_YELLOW,   [TL_EXPLODE4] = COL_RED,
    [TL_EXPLODED0] = COL_WHITE,   [TL_EXPLODED1] = COL_CYAN,    [TL_EXPLODED2] = COL_WHITE,
    [TL_EXPLODED3] = COL_CYAN,    [TL_EXPLODED4] = COL_CYAN,    [TL_BIRTH0] = COL_WHITE,
    [TL_BIRTH1] = COL_YELLOW,     [TL_BIRTH2] = COL_WHITE,
};

static void con_out(uint8_t c) { __asm__ volatile("LD E,A\n\tLD C,6\n\tCALL 5" : : "a"(c)); }

uint8_t con_key(void) {
    uint8_t c;
    __asm__ volatile("LD C,6\n\tLD E,0FFH\n\tCALL 5" : "=a"(c));
    return c;
}

static int8_t term_x = -1, term_y = -1, term_ink_now = -1;

static void term_str(const char *s) {
    while (*s) con_out((uint8_t)*s++);
}

static void term_num(uint8_t n) {
    if (n >= 10) con_out((uint8_t)('0' + n / 10));
    con_out((uint8_t)('0' + n % 10));
}

/* Two characters at column x, line y, in colour `ink`. */
static void term_put2(uint8_t x, uint8_t y, uint8_t ink, uint8_t a, uint8_t b) {
    if ((int8_t)x != term_x || (int8_t)y != term_y) {
        con_out(27);
        con_out('[');
        term_num((uint8_t)(y + 1));
        con_out(';');
        term_num((uint8_t)(x + 1));
        con_out('H');
    }
    if ((int8_t)ink != term_ink_now) {
        term_str("\x1b[1;3");
        con_out((uint8_t)('0' + ink));
        con_out('m');
        term_ink_now = (int8_t)ink;
    }
    /* What the terminal has not: the quarters as dots, the man as @. */
    con_out(a == 0 ? ' ' : a == 0x09 ? '@' : a == 0x17 ? '#' : a < 0x20 ? '.' : a);
    con_out(b == 0 ? ' ' : b == 0x09 ? '@' : b == 0x17 ? '#' : b < 0x20 ? '.' : b);
    term_x = (int8_t)(x + 2);
    term_y = (int8_t)y;
}

void cpm_quit(void) {
    term_str("\x1b[0m\x1b[2J\x1b[H\x1b[?25h");
    exit(0);
}

void tile_draw(uint8_t cx, uint8_t cy, uint8_t tile) {
    term_put2((uint8_t)(2 * cx), cy, tile_ink[tile], (uint8_t)rk_tile[tile][0], (uint8_t)rk_tile[tile][1]);
}

void screen_clear(void) {
    term_str("\x1b[0m\x1b[2J\x1b[?25l");
    term_x = term_y = term_ink_now = -1;
}
#else
void tile_draw(uint8_t cx, uint8_t cy, uint8_t tile) {
    uint8_t *p = &RK_AT(2 * cx, cy);
    p[0] = (uint8_t)rk_tile[tile][0];
    p[1] = (uint8_t)rk_tile[tile][1];
}

void screen_clear(void) {
    for (uint8_t y = 0; y < RK_ROWS; y++) {
        uint8_t *p = &RK_AT(0, y);
        for (uint8_t x = 0; x < RK_COLS; x++) p[x] = 0;
    }
}
#endif

#elif defined(LVIV)

/* On the Lviv a cell is 16 bytes, two to a row, a dot's colour a code of the palette, 0 to 3:
 * the pictures in the codes of the palette the cave has (lviv.c), made again when it changes.
 * The objects that start as zeros are above 8000h (lviv_start.asm), where the routine that puts
 * a cell on the screen can read them with the screen open. */
static uint8_t cells[TL_NUM][16];

void tiles_colour(void) {
    for (uint8_t t = 0; t < TL_NUM; t++)
        for (uint8_t r = 0; r < 8; r++) {
            uint16_t w = lv_row(tile_art[t][2 * r + 1], lv_code[tile_art[t][2 * r]]);
            cells[t][2 * r] = (uint8_t)w;
            cells[t][2 * r + 1] = (uint8_t)(w >> 8);
        }
}

void tile_draw(uint8_t cx, uint8_t cy, uint8_t tile) { lv_cell(cx, cy, cells[tile]); }

#elif defined(OKEAN)

/* On the Океан, as on the Lviv, a dot's colour is a code of the palette, 0 to 3, which each cave
 * chooses (frames.c, cave_colours): a cell is 16 bytes, each row's of the two planes, the pictures
 * in the codes of the palette, made again when it changes. */
static uint8_t cells[TL_NUM][16];

void tiles_colour(void) {
    for (uint8_t t = 0; t < TL_NUM; t++)
        for (uint8_t r = 0; r < 8; r++) {
            uint16_t w = ok_row(tile_art[t][2 * r + 1], ok_code[tile_art[t][2 * r]]);
            cells[t][2 * r] = (uint8_t)w;
            cells[t][2 * r + 1] = (uint8_t)(w >> 8);
        }
}

void tile_draw(uint8_t cx, uint8_t cy, uint8_t tile) { ok_cell(cx, cy, cells[tile]); }

#else

#define PPI_C (*(volatile uint8_t *)0xFF02u)

/* The colour schemes (boulder.h). The pictures are drawn in the eight colours of the RG0B module,
 * and their colour bytes are rewritten, once, for the scheme the player chose; the drawing itself
 * does not change, so neither does what it costs.
 *
 * The eight colour codes are spread over the high nibble: 00 10 40 50 80 90 C0 D0. In each table
 * below, the code for each nibble. The five-colour module takes bits 7 and 6 only (white 00, red
 * 40, green 80, blue C0) and leaves bit 4 alone -- which is the point: on a machine whose PC4 is
 * the boot signal, a colour with bit 4 set throws the memory back to the boot mirror, a reset. */
uint8_t colour_scheme = SCHEME_8;

static const uint8_t scheme_5[16] = {
    [0x0] = 0x00, /* white */
    [0x1] = 0x00, /* yellow: white */
    [0x4] = 0x40, /* magenta: red */
    [0x5] = 0x40, /* red */
    [0x8] = 0x80, /* cyan: green */
    [0x9] = 0x80, /* green */
    [0xC] = 0xC0, /* blue */
    [0xD] = 0x00, /* black: nothing is drawn in it */
};

/* For the MX2's latch: the bright ones of its sixteen, over black. */
static const uint8_t scheme_16[16] = {
    [0x0] = 0xF0, [0x1] = 0xE0, [0x4] = 0xD0, [0x5] = 0xC0,
    [0x8] = 0xB0, [0x9] = 0xA0, [0xC] = 0x90, [0xD] = 0x00,
};

static uint8_t colour_code(uint8_t c) {
    switch (colour_scheme) {
        case SCHEME_8: return c;
        case SCHEME_16: return scheme_16[c >> 4];
        case SCHEME_5: return scheme_5[c >> 4];
        default: return 0x00; /* one colour: white, which is PC4 low whatever the module */
    }
}

static void recolour_tiles(void) {
    static bool done; /* the codes are rewritten in place: once only */
    if (done) return;
    done = true;
    for (uint8_t t = 0; t < TL_NUM; t++)
        for (uint8_t r = 0; r < 8; r++)
            tile_art[t][2 * r] =
                colour_scheme == SCHEME_16 ? tile_col16[t][r] : colour_code(tile_art[t][2 * r]);
}

/* The MX2's colour latch, in its own mode: the colour of the next bytes written to the screen. */
#define MX_COLOUR (*(volatile uint8_t *)0xFFF8u)

static void set_colour(uint8_t c) {
    if (colour_scheme == SCHEME_16) MX_COLOUR = c;
    else PPI_C = c;
}

__attribute__((always_inline)) static volatile uint8_t *cell_at(uint8_t cx, uint8_t cy) {
    return (volatile uint8_t *)(SP_VIDEO + (uint16_t)cx * SP_COLUMN_STRIDE + (uint16_t)cy * 8u);
}

static void draw(volatile uint8_t *p, uint8_t t) {
    const uint8_t *src = tile_art[t];
    for (uint8_t r = 8; r; r--) {
        PPI_C = *src++;
        *p++ = *src++;
    }
}

/* The same, with the colours to the MX2's latch. */
static void draw_mx(volatile uint8_t *p, uint8_t t) {
    const uint8_t *src = tile_art[t];
    for (uint8_t r = 8; r; r--) {
        MX_COLOUR = *src++;
        *p++ = *src++;
    }
}

static void draw_any(volatile uint8_t *p, uint8_t t) {
    if (colour_scheme == SCHEME_16) draw_mx(p, t);
    else draw(p, t);
}

void tile_draw(uint8_t cx, uint8_t cy, uint8_t tile) { draw_any(cell_at(cx, cy), tile); }

#endif

/* ------------------------------------------------------------------------- */
/* What a cell shows                                                         */
/* ------------------------------------------------------------------------- */

/* The tile of each kind of cell, and how it moves: A_NONE is the tile itself, the others step
 * through four (or two) tiles from it with the clock. `phase` is the cell's position, so that a
 * field of diamonds does not sparkle in step. */
enum { A_NONE, A_SPARKLE, A_SPIN, A_OOZE, A_FLASH, A_EXIT, A_MAGIC, A_PLAYER };

static const uint8_t base_tile[T_COUNT] = {
    [T_SPACE] = TL_SPACE,
    [T_DIRT] = TL_DIRT,
    [T_BRICK] = TL_BRICK,
    [T_STEEL] = TL_STEEL,
    [T_MAGIC] = TL_BRICK,
    [T_BOULDER] = TL_BOULDER,
    [T_BOULDER_F] = TL_BOULDER,
    [T_DIAMOND] = TL_DIAMOND0,
    [T_DIAMOND_F] = TL_DIAMOND0,
    [T_PLAYER] = TL_STAND,
    [T_EXIT] = TL_STEEL,
    [T_EXIT_OPEN] = TL_EXITBOX,
    [T_AMOEBA] = TL_AMOEBA0,
    [T_INBOX] = TL_EXITBOX,
    [T_FIREFLY] = TL_FIREFLY0, TL_FIREFLY0, TL_FIREFLY0, TL_FIREFLY0,
    [T_BUTTERFLY] = TL_BUTTERFLY0, TL_BUTTERFLY0, TL_BUTTERFLY0, TL_BUTTERFLY0,
    [T_EXPLODE] = TL_EXPLODE0, TL_EXPLODE1, TL_EXPLODE2, TL_EXPLODE3, TL_EXPLODE4,
    [T_EXPLODE_D] = TL_EXPLODED0, TL_EXPLODED1, TL_EXPLODED2, TL_EXPLODED3, TL_EXPLODED4,
    [T_BIRTH] = TL_BIRTH0, TL_BIRTH1, TL_BIRTH2,
};

static const uint8_t anim_of[T_COUNT] = {
    [T_MAGIC] = A_MAGIC,
    [T_DIAMOND] = A_SPARKLE,
    [T_DIAMOND_F] = A_SPARKLE,
    [T_PLAYER] = A_PLAYER,
    [T_EXIT_OPEN] = A_EXIT,
    [T_AMOEBA] = A_OOZE,
    [T_INBOX] = A_FLASH,
    [T_FIREFLY] = A_SPIN, A_SPIN, A_SPIN, A_SPIN,
    [T_BUTTERFLY] = A_SPIN, A_SPIN, A_SPIN, A_SPIN,
};

static uint8_t animate(uint8_t kind, uint8_t tile, uint8_t phase, uint8_t clock) {
    switch (kind) {
        /* A diamond lying still is redrawn only when its row's turn comes, every fourth tick
         * (tiles_refresh), so its sparkle steps once in four ticks, or it would look the same at
         * every visit. */
        case A_SPARKLE: return (uint8_t)(tile + (((clock >> 2) + phase) & 3));
        case A_SPIN: return (uint8_t)(tile + (clock & 3));
        /* The amoeba is redrawn whenever its picture changes -- every cell of it, which may be a
         * hundred -- so it oozes slowly. */
        case A_OOZE: return (uint8_t)(tile + (((clock >> 3) + phase) & 3));
        case A_FLASH: return clock & 2 ? tile : TL_STEEL;
        /* The exit flashes as it opens, and then stays open (game.c, exit_flash). */
        case A_EXIT: return game.exit_flash && !(clock & 2) ? TL_STEEL : tile;
        case A_MAGIC: return game.magic_on ? (uint8_t)(TL_MAGIC0 + (clock & 3)) : TL_BRICK;
        case A_PLAYER:
            if (game.player_dir == K_LEFT) return (uint8_t)(TL_LEFT0 + (clock & 1));
            if (game.player_dir == K_RIGHT) return (uint8_t)(TL_RIGHT0 + (clock & 1));
            return (clock & 31) < 3 ? TL_IDLE : TL_STAND;
        default: return tile;
    }
}

/* ------------------------------------------------------------------------- */
/* The screen as drawn                                                       */
/* ------------------------------------------------------------------------- */

/* The picture drawn at each cell is kept in the second half of `cave`, CAVE_CELLS on. */
void tiles_invalidate(void) {
    for (uint8_t *d = cave + CAVE_CELLS; d != cave + 2 * CAVE_CELLS; d++) *d = 0xFF;
}

/* The picture of a cell from the whole byte, the marks of game.c included, so that finding it is
 * one load: the tile, with bit 7 set for one that moves with the clock. Built from the two
 * tables above. On a page of its own, so that the lookup is `LD L,A / LD H,page / LD A,(HL)`. */
_Alignas(256) static uint8_t pic_of[256];

void tiles_init(void) {
#if defined(VECTOR06C)
    make_planar();
#elif defined(ZX_SPECTRUM)
    make_attrs();
#elif defined(PK8000) || defined(MSX)
    make_cells();
#elif defined(MASTER_SYSTEM)
    make_tiles();
#elif defined(KORVET)
    /* the pictures as they are */
#elif defined(PARTNER)
    make_glyphs();
#elif defined(APOGEY) || defined(RK86) || defined(MIKROSHA) || defined(KRISTA) || \
    defined(CPM_TERM)
    /* the pictures are the font's */
#elif defined(LVIV) || defined(OKEAN)
    tiles_colour();
#else
    recolour_tiles();
#endif
    for (unsigned b = 0; b < 256; b++) {
        uint8_t type = (uint8_t)(b & TYPE_MASK);
        pic_of[b] = type < T_COUNT ? (uint8_t)(base_tile[type] | (anim_of[type] ? 0x80 : 0)) : 0;
    }
}

static uint8_t refresh_clock;
static unsigned refresh_drawn;
uint16_t refresh_dirty, refresh_animated;

/* The picture of a cell that moves with the clock, and the drawing of one: apart from the loops
 * over the cells, and never inlined into them. Those loops look at hundreds of cells and animate
 * or draw a few dozen, and what the few dozen need must not cost the rest their registers. */
__attribute__((noinline)) static uint8_t animated(const uint8_t *c) {
    uint8_t type = *c & TYPE_MASK;
    refresh_animated++;
    return animate(anim_of[type], base_tile[type], (uint8_t)(c - cave), refresh_clock);
}

__attribute__((noinline)) static void draw_cell(uint8_t *c, uint8_t t) {
    c[CAVE_CELLS] = t;
    /* The row and column of the cell: the index divided by 40, a bit of the quotient at a time --
     * five comparisons, where subtracting 40 at a time was up to twenty-one. */
    uint16_t i = (uint16_t)(c - cave);
    uint8_t y = 0;
    if (i >= 16 * CAVE_W) {
        i -= 16 * CAVE_W;
        y += 16;
    }
    if (i >= 8 * CAVE_W) {
        i -= 8 * CAVE_W;
        y += 8;
    }
    if (i >= 4 * CAVE_W) {
        i -= 4 * CAVE_W;
        y += 4;
    }
    if (i >= 2 * CAVE_W) {
        i -= 2 * CAVE_W;
        y += 2;
    }
    if (i >= CAVE_W) {
        i -= CAVE_W;
        y += 1;
    }
#if defined(VECTOR06C)
    vc_tile((uint8_t)(CAVE_X + i), (uint8_t)(CAVE_Y + y), planar[t]);
#elif defined(ZX_SPECTRUM)
    zx_tile((uint8_t)(CAVE_X + i), (uint8_t)(CAVE_Y + y), tile_art[t], tile_attr[t]);
#elif defined(PK8000)
    pk_gfx_cell((uint8_t)(CAVE_X + i), (uint8_t)(CAVE_Y + y), tile_dots[t], tile_cols[t]);
#elif defined(MSX)
    msx_gfx_cell((uint8_t)(CAVE_X + i), (uint8_t)(CAVE_Y + y), tile_dots[t], tile_cols[t]);
#elif defined(MASTER_SYSTEM)
    sms_cell((uint8_t)(CAVE_X + i), (uint8_t)(CAVE_Y + y), TILE_BASE + t);
#elif defined(KORVET)
    kv_tile((uint8_t)(CAVE_X + i), (uint8_t)(CAVE_Y + y), tile_art[t]);
#elif defined(PARTNER) || defined(APOGEY) || defined(RK86) || defined(MIKROSHA) || defined(KRISTA) || \
    defined(CPM_TERM)
    tile_draw((uint8_t)(CAVE_X + i), (uint8_t)(CAVE_Y + y), t);
#elif defined(LVIV)
    lv_cell((uint8_t)(CAVE_X + i), (uint8_t)(CAVE_Y + y), cells[t]);
#elif defined(OKEAN)
    ok_cell((uint8_t)(CAVE_X + i), (uint8_t)(CAVE_Y + y), cells[t]);
#else
    draw_any(cell_at((uint8_t)(CAVE_X + i), (uint8_t)(CAVE_Y + y)), t);
#endif
    refresh_drawn++;
}

/* One cell: its picture now, drawn if it is not the one on the screen. Inlined into each loop
 * over the cells, so that a cell with nothing to draw costs no call. */
__attribute__((always_inline)) static void look(uint8_t *c) {
    uint8_t t = pic_of[*c];
    if (t & 0x80) t = animated(c);
    if (t != c[CAVE_CELLS]) draw_cell(c, t);
}

unsigned tiles_refresh_all(uint8_t clock) {
    refresh_clock = clock;
    refresh_drawn = 0;
    refresh_dirty = CAVE_CELLS;
    refresh_animated = 0;
    for (uint8_t *c = cave; c != cave + CAVE_CELLS; c++) look(c);
    num_dirty = 0;
    return refresh_drawn;
}

unsigned tiles_refresh(uint8_t clock) {
    if (num_dirty > DIRTY_MAX) return tiles_refresh_all(clock);
    refresh_clock = clock;
    refresh_drawn = 0;
    refresh_dirty = num_dirty;
    refresh_animated = 0;
    for (uint16_t k = 0; k < num_dirty; k++) {
        look(cave + dirty[k]);
#ifdef CLOCK_POLL
        if (!((uint8_t)k & 15)) CLOCK_POLL(); /* a clock read often (boulder.h) */
#endif
    }
    num_dirty = 0;
    /* A quarter of the rows, in turn: what changes with the clock alone -- a diamond's sparkle,
     * the magic wall's shimmer -- changes on the screen twice a second. */
    for (uint8_t y = (uint8_t)(clock & 3); y < CAVE_H; y += 4) {
        uint8_t *c = cave + (uint16_t)y * CAVE_W;
        for (uint8_t x = CAVE_W; x; x--, c++) look(c);
    }
    return refresh_drawn;
}

/* ------------------------------------------------------------------------- */
/* Text                                                                      */
/* ------------------------------------------------------------------------- */

#if defined(PARTNER) || defined(APOGEY) || defined(RK86) || defined(MIKROSHA) || defined(KRISTA) || \
    defined(CPM_TERM)
/* The Партнёр's text is the display controller's: a cell of the cave is two of its characters, and
 * a letter goes in the first, so the lines keep their places. The font is the Радио-86РК's, with
 * Cyrillic where KOI-7 has it, from 60h, in its one colour; Latin in capitals, since small letters
 * there are Cyrillic. The Апогей's is the same font, a letter in the second character of the cell
 * and its colour, an attribute, in the first; the Радио-86РК's, the Микроша's and the Криста's too,
 * a letter in the first and no colour. */
static const uint8_t koi7_of[32] = {
    0x61, 0x62, 0x77, 0x67, 0x64, 0x65, 0x76, 0x7A, 0x69, 0x6A, 0x6B, 0x6C, 0x6D, 0x6E, 0x6F, 0x70, /* А..П */
    0x72, 0x73, 0x74, 0x75, 0x66, 0x68, 0x63, 0x7E, 0x7B, 0x7D, 0x78, 0x79, 0x78, 0x7C, 0x60, 0x71, /* Р..Я */
};

void text_draw(uint8_t cx, uint8_t cy, uint8_t color, const char *s) {
#if !defined(APOGEY) && !defined(CPM_TERM)
    (void)color;
#endif
#ifdef PARTNER
    line_kind(cy, true);
#endif
#ifndef CPM_TERM
    uint8_t *p = &RK_AT(2 * cx, cy);
#endif
    const uint8_t *u = (const uint8_t *)s;
    while (*u && cx < SCREEN_COLS) {
        uint8_t c = *u++;
        if (c >= 0x80) {
            if ((c != 0xD0 && c != 0xD1) || (*u & 0xC0) != 0x80) continue;
            uint16_t code = (uint16_t)(((c & 0x1Fu) << 6) | (*u++ & 0x3Fu));
            if (code == 0x401 || code == 0x451) c = 0x65; /* Ё as Е */
            else if (code >= 0x410 && code < 0x430) c = koi7_of[code - 0x410];
            else if (code >= 0x430 && code < 0x450) c = koi7_of[code - 0x430];
            else c = '?';
        } else if (c >= 'a' && c <= 'z') {
            c = (uint8_t)(c - 0x20);
        } else if (c == ' ') {
            c = 0;
        }
#if defined(APOGEY)
        p[0] = color;
        p[1] = c;
        p += 2;
#elif defined(CPM_TERM)
        term_put2((uint8_t)(2 * cx), cy, color, c, 0);
#else
        p[0] = c;
        p[1] = 0;
        p += 2;
#endif
        cx++;
    }
}
#else
#if defined(VECTOR06C)
#define glyph_at(cx, cy, color, g) vc_glyph(cx, cy, color, g)
#define char_at(cx, cy, color, c) vc_char(cx, cy, color, c)
#elif defined(ZX_SPECTRUM)
#define glyph_at(cx, cy, color, g) zx_glyph(cx, cy, (uint8_t)(zx_ink(color) | ZX_BRIGHT), g)
#define char_at(cx, cy, color, c) zx_char(cx, cy, (uint8_t)(zx_ink(color) | ZX_BRIGHT), c)
#elif defined(PK8000)
#define glyph_at(cx, cy, color, g) pk_gfx_glyph(cx, cy, color, g)
#define char_at(cx, cy, color, c) pk_gfx_char(cx, cy, color, c)
#elif defined(MSX)
#define glyph_at(cx, cy, color, g) msx_gfx_glyph(cx, cy, color, g)
#define char_at(cx, cy, color, c) msx_gfx_char(cx, cy, color, c)
#elif defined(MASTER_SYSTEM)
#define glyph_at(cx, cy, color, g) sms_draw(cx, cy, color, g)
#define char_at(cx, cy, color, c) sms_draw_char(cx, cy, color, c)
#elif defined(KORVET)
#define glyph_at(cx, cy, color, g) kv_glyph(cx, cy, color, g)
#define char_at(cx, cy, color, c) kv_char(cx, cy, color, c)
#elif defined(LVIV)
#define glyph_at(cx, cy, color, g) lv_glyph(cx, cy, lv_code[color], g)
#define char_at(cx, cy, color, c) lv_char(cx, cy, lv_code[color], c)
#elif defined(OKEAN)
#define glyph_at(cx, cy, color, g) ok_glyph(cx, cy, ok_code[color], g)
#define char_at(cx, cy, color, c) ok_char(cx, cy, ok_code[color], c)
#else
static void glyph(uint8_t cx, uint8_t cy, const uint8_t *g) {
    volatile uint8_t *p = cell_at(cx, cy);
    for (uint8_t r = 8; r; r--) *p++ = *g++;
}
#define glyph_at(cx, cy, color, g) glyph(cx, cy, g)
#define char_at(cx, cy, color, c) sp_draw_char(cx, cy, c)
#endif

/* Latin and digits in the board support package's font; Cyrillic, which arrives as UTF-8, in the
 * shapes those do not give (tiles_art.inc), lower case as upper. */
void text_draw(uint8_t cx, uint8_t cy, uint8_t color, const char *s) {
#if defined(SPECIALIST)
    color = colour_code(color);
    set_colour(color);
#elif defined(VECTOR06C)
    /* The text's colours are the eight's numbers: in the RGBI palette, their bright ones. */
    if (colour_scheme == SCHEME_16 && color) color |= 8;
#endif
    const uint8_t *u = (const uint8_t *)s;
    while (*u && cx < SCREEN_COLS) {
        uint8_t c = *u++;
        if (c < 0x80) {
            char_at(cx, cy, color, (char)c);
#ifdef SPECIALIST
            set_colour(color); /* sp_draw_char leaves the colour alone, but say it again anyway */
#endif
        } else if ((c == 0xD0 || c == 0xD1) && (*u & 0xC0) == 0x80) {
            uint8_t d = *u++;
            uint16_t code = (uint16_t)(((c & 0x1Fu) << 6) | (d & 0x3Fu));
            uint8_t m = 0;
            if (code == 0x401 || code == 0x451) m = CYR_YO;
            else if (code >= 0x410 && code < 0x430) m = cyr_map[code - 0x410];
            else if (code >= 0x430 && code < 0x450) m = cyr_map[code - 0x430];
            if (m >= 0x80) glyph_at(cx, cy, color, cyr_glyphs[m - 0x80]);
            else char_at(cx, cy, color, m ? (char)m : '?');
        } else {
            continue; /* something else: nothing drawn, no room taken */
        }
        cx++;
    }
}

#endif

/* The digits by subtracting powers of ten: a few dozen 32-bit subtractions, where dividing by ten
 * was two calls into the runtime's long division for every digit. */
static const uint32_t tens[10] = {1000000000, 100000000, 10000000, 1000000, 100000,
                                  10000,      1000,      100,      10,      1};

void number_draw(uint8_t cx, uint8_t cy, uint8_t color, uint32_t v, uint8_t width) {
    char buf[11];
    uint8_t n = 0;
    for (uint8_t k = (uint8_t)(10 - width); k < 10; k++) {
        char d = '0';
        uint32_t t = tens[k];
        while (v >= t) {
            v -= t;
            d++;
        }
        buf[n++] = d;
    }
    buf[n] = 0;
    text_draw(cx, cy, color, buf);
}
