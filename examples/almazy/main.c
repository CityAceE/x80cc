/* main.c -- «Алмазы»: the title, the status line, and the loop that keeps time.
 *
 * Keeping time is the interesting part on the Specialist, because the machine cannot. A plain
 * Specialist has no timer and no interrupt, so nothing can say how long a tick took. What can be
 * known is what it cost: the scan of the cave, each object dealt with, each cell drawn, each
 * character of the status line -- each measured once, in T-states, on the cycle-exact core
 * (an exact emulator). The loop adds up what the tick did, and sound_pad spends the rest of the tick's
 * budget in loops of known length, making the tick's sound on the way. Eight ticks a second, as
 * the original runs.
 *
 * The Vector has the frame interrupt, fifty a second, and keeps time by it: a tick waits until its
 * frames have passed (vector.c, tick_wait), and the sound is played by the interrupt itself. The
 * layout of the screen differs, and so does the keyboard.
 */
#include "boulder.h"

/* ------------------------------------------------------------------------- */
/* The budget                                                                */
/* ------------------------------------------------------------------------- */

#ifndef FRAME_CLOCK
/* What the pieces of a tick cost, in T-states, as measured on an exact emulator -- for the
 * Lviv the drawing and the text are its own, measured in Emu80. A tick is
 * TICK_T of them (boulder.h). */
enum {
    COST_BASE = 83500,    /* the scan, a quarter of the rows looked at, and this loop itself */
    COST_ACTIVE = 1290,   /* each object the scan dealt with */
    COST_CREATURE = 4200, /* each of them a firefly or a butterfly, which looks all round */
#ifdef LVIV
    COST_DRAW = LV_COST_DRAW,
#else
    COST_DRAW = 1401,     /* each cell drawn */
#endif
    COST_LOOK = 375,      /* each written cell looked at, drawn or not */
    COST_ANIM = 215,      /* each picture that moves with the clock worked out */
#ifdef LVIV
    COST_CHAR = LV_COST_CHAR,
#else
    COST_CHAR = 4220,     /* each character of the status line drawn */
#endif
};
#endif

/* ------------------------------------------------------------------------- */
/* Keys                                                                      */
/* ------------------------------------------------------------------------- */

#ifdef VECTOR06C

static uint8_t read_keys(void) {
    uint8_t a = vc_keys[VC_ROW_ARROWS], k = 0;
    if (a & VC_KEY_UP) k |= K_UP;
    if (a & VC_KEY_DOWN) k |= K_DOWN;
    if (a & VC_KEY_LEFT) k |= K_LEFT;
    if (a & VC_KEY_RIGHT) k |= K_RIGHT;
    if (vc_keys[VC_ROW_SPACE] & VC_KEY_SPACE) k |= K_SNAP;
    if (vc_keys[VC_ROW_F] & VC_KEY_ESC) k |= K_GIVEUP;
    return k;
}

/* The digit key held, 1..9, or 0: '0' to '7' are the bits of one row, '8' and '9' the first two of
 * the next. */
static uint8_t read_digit(void) {
    uint8_t lo = vc_keys[VC_ROW_0], hi = vc_keys[VC_ROW_8];
    for (uint8_t d = 1; d <= 7; d++)
        if (lo & (1u << d)) return d;
    if (hi & 1) return 8;
    if (hi & 2) return 9;
    return 0;
}

static bool enter_down(void) {
    return (vc_keys[VC_ROW_ARROWS] & VC_KEY_ENTER) != 0 || (vc_keys[VC_ROW_SPACE] & VC_KEY_SPACE) != 0;
}

static bool any_key(void) {
    for (uint8_t row = 0; row < 8; row++)
        if (vc_keys[row]) return true;
    return false;
}

static void short_pause(void) { vc_wait(4); }

#elif defined(ZX_SPECTRUM)

/* The cursor keys, 5 to 8 (with CAPS SHIFT or without), or Q, A, O, P; the space bar to take.
 * BREAK -- CAPS SHIFT and the space bar -- gives up, when no way is held: with a cursor key held,
 * CAPS SHIFT is that key's. */
static uint8_t read_keys(void) {
    uint8_t n15 = zx_kbd(ZX_HALF_1_5), n06 = zx_kbd(ZX_HALF_0_6), py = zx_kbd(ZX_HALF_P_Y), k = 0;
    if ((n06 & 0x08) || (zx_kbd(ZX_HALF_Q_T) & 0x01)) k |= K_UP;
    if ((n06 & 0x10) || (zx_kbd(ZX_HALF_A_G) & 0x01)) k |= K_DOWN;
    if ((n15 & 0x10) || (py & 0x02)) k |= K_LEFT;
    if ((n06 & 0x04) || (py & 0x01)) k |= K_RIGHT;
    if (zx_kbd(ZX_HALF_SPACE_B) & 0x01) {
        if (!k && (zx_kbd(ZX_HALF_CAPS_V) & 0x01)) k = K_GIVEUP;
        else k |= K_SNAP;
    }
    return k;
}

/* The digit key held, 1..9, or 0: '1' to '5' are bits 0 to 4 of one half row, '6' to '9' bits 4
 * to 1 of the next. */
static uint8_t read_digit(void) {
    uint8_t a = zx_kbd(ZX_HALF_1_5), b = zx_kbd(ZX_HALF_0_6);
    for (uint8_t d = 1; d <= 5; d++)
        if (a & (1u << (d - 1))) return d;
    for (uint8_t d = 6; d <= 9; d++)
        if (b & (0x10u >> (d - 6))) return d;
    return 0;
}

static bool enter_down(void) {
    return (zx_kbd(ZX_HALF_ENTER_H) & 0x01) != 0 || (zx_kbd(ZX_HALF_SPACE_B) & 0x01) != 0;
}

static bool any_key(void) { return zx_kbd(ZX_HALF_ALL) != 0; }

static void short_pause(void) { zx_wait(4); }

#elif defined(PK8000)

/* The keyboard's matrix (lib/bsp/pk8000.h): row 8 the space bar and the arrows, row 7 ESC and ВК,
 * rows 0 and 1 the digits. */
static uint8_t read_keys(void) {
    uint8_t a = pk_kbd_row(8), k = 0;
    if (a & 0x20) k |= K_UP;
    if (a & 0x40) k |= K_DOWN;
    if (a & 0x10) k |= K_LEFT;
    if (a & 0x80) k |= K_RIGHT;
    if (a & 0x01) k |= K_SNAP;
    if (pk_kbd_row(7) & 0x04) k |= K_GIVEUP;
    return k;
}

/* The digit key held, 1..9, or 0: '0' to '7' are the bits of row 0, '8' and '9' the first two of
 * row 1. */
static uint8_t read_digit(void) {
    uint8_t lo = pk_kbd_row(0), hi = pk_kbd_row(1);
    for (uint8_t d = 1; d <= 7; d++)
        if (lo & (1u << d)) return d;
    if (hi & 1) return 8;
    if (hi & 2) return 9;
    return 0;
}

static bool enter_down(void) { return (pk_kbd_row(7) & 0x80) != 0 || (pk_kbd_row(8) & 0x01) != 0; }

static bool any_key(void) {
    for (uint8_t row = 0; row < 10; row++)
        if (pk_kbd_row(row)) return true;
    return false;
}

static void short_pause(void) { pk_wait(4); }

#elif defined(MSX)

/* The keyboard's matrix as the BIOS reads it (lib/bsp/msx.h), a pressed key 1 here: row 8 the space
 * bar and the arrows, row 7 ESC and RETURN, rows 0 and 1 the digits -- the ПК8000's. */
static uint8_t kbd_row(uint8_t row) { return (uint8_t)~msx_snsmat(row); }

static uint8_t read_keys(void) {
    uint8_t a = kbd_row(8), k = 0;
    if (a & 0x20) k |= K_UP;
    if (a & 0x40) k |= K_DOWN;
    if (a & 0x10) k |= K_LEFT;
    if (a & 0x80) k |= K_RIGHT;
    if (a & 0x01) k |= K_SNAP;
    if (kbd_row(7) & 0x04) k |= K_GIVEUP;
    return k;
}

static uint8_t read_digit(void) {
    uint8_t lo = kbd_row(0), hi = kbd_row(1);
    for (uint8_t d = 1; d <= 7; d++)
        if (lo & (1u << d)) return d;
    if (hi & 1) return 8;
    if (hi & 2) return 9;
    return 0;
}

static bool enter_down(void) { return (kbd_row(7) & 0x80) != 0 || (kbd_row(8) & 0x01) != 0; }

static bool any_key(void) {
    for (uint8_t row = 0; row < 9; row++)
        if (kbd_row(row)) return true;
    return false;
}

static void short_pause(void) { msx_wait(4); }

#elif defined(MASTER_SYSTEM)

/* The first joypad (lib/bsp/sms.h): the D-pad walks, button 1 with it takes the cell beside, button
 * 2 starts; Pause gives up. No digits: on the title, left and right choose the first cave. */
static uint8_t read_keys(void) {
    uint8_t p = sms_joypad(), k = 0;
    if (p & SMS_UP) k |= K_UP;
    if (p & SMS_DOWN) k |= K_DOWN;
    if (p & SMS_LEFT) k |= K_LEFT;
    if (p & SMS_RIGHT) k |= K_RIGHT;
    if (p & SMS_BUTTON1) k |= K_SNAP;
    if (sms_paused) {
        sms_paused = 0;
        k |= K_GIVEUP;
    }
    return k;
}

/* Left and right step the cave the title shows, one press one step: the digit is the cave's number
 * as it was, one more or one less (main.c, title). */
static uint8_t title_cave_shown;

static uint8_t read_digit(void) {
    static uint8_t held;
    uint8_t p = sms_joypad() & (SMS_LEFT | SMS_RIGHT), d = 0;
    if (p && !held) {
        uint8_t n = title_cave_shown;
        if (p & SMS_RIGHT) d = n < 9 ? (uint8_t)(n + 1) : 9;
        else d = n > 1 ? (uint8_t)(n - 1) : 1;
    }
    held = p;
    return d;
}

static bool enter_down(void) { return (sms_joypad() & (SMS_BUTTON1 | SMS_BUTTON2)) != 0; }

static bool any_key(void) { return sms_joypad() != 0 || sms_paused; }

static void short_pause(void) { sms_wait(4); }

#elif defined(KORVET)

/* The keyboard's matrix (lib/bsp/korvet.h): the arrows on the keypad's rows 8 and 9, the space bar
 * and ВК in row 6, ПРФ -- the emulators' Esc -- in row 7, the digits in rows 4 and 5. */
static uint8_t read_keys(void) {
    uint8_t a = kv_kbd_row(8), k = 0;
    if (kv_kbd_row(9) & 0x01) k |= K_UP;
    if (a & 0x04) k |= K_DOWN;
    if (a & 0x10) k |= K_LEFT;
    if (a & 0x40) k |= K_RIGHT;
    if (kv_kbd_row(6) & 0x80) k |= K_SNAP;
    if (kv_kbd_row(7) & 0x08) k |= K_GIVEUP;
    return k;
}

/* The digit key held, 1..9, or 0: '0' to '7' are the bits of row 4, '8' and '9' the first two of
 * row 5. */
static uint8_t read_digit(void) {
    uint8_t lo = kv_kbd_row(4), hi = kv_kbd_row(5);
    for (uint8_t d = 1; d <= 7; d++)
        if (lo & (1u << d)) return d;
    if (hi & 1) return 8;
    if (hi & 2) return 9;
    return 0;
}

static bool enter_down(void) { return (kv_kbd_row(6) & 0x81) != 0; }

static bool any_key(void) {
    for (uint8_t row = 0; row < 11; row++)
        if (kv_kbd_row(row)) return true;
    return false;
}

static void short_pause(void) { kv_wait(4); }

#elif defined(OKEAN)

/* The Океан's keyboard types, as a terminal does: a code when a key is pressed, and again as it
 * repeats, not which keys are down (okean.h) -- so a step is what was typed since the last tick.
 * The arrows, or A D W S; the space bar, then an arrow, takes the cell beside without stepping;
 * ESC or Q gives up in a cave, and goes back to CP/M from the title. A key looked at but not taken
 * waits in key_pending (frames.c). */
extern uint8_t key_pending;

static uint8_t next_key(void) {
    uint8_t c = key_pending;
    key_pending = 0;
    return c ? c : ok_key();
}

static uint8_t read_keys(void) {
    static bool snap;
    uint8_t k = 0;
    for (uint8_t c; (c = next_key()) != 0;) {
        uint8_t d;
        switch (c) {
            case OK_KEY_LEFT: case 'a': case 'A': d = K_LEFT; break;
            case OK_KEY_RIGHT: case 'd': case 'D': d = K_RIGHT; break;
            case OK_KEY_UP: case 'w': case 'W': d = K_UP; break;
            case OK_KEY_DOWN: case 's': case 'S': d = K_DOWN; break;
            case ' ': snap = true; continue;
            case OK_KEY_ESC: case 'q': case 'Q': k |= K_GIVEUP; continue;
            default: continue;
        }
        k |= d;
        if (snap) {
            k |= K_SNAP;
            snap = false;
        }
    }
    return k;
}

static uint8_t read_digit(void) {
    uint8_t c = key_pending;
    if (c == 'q' || c == 'Q' || c == OK_KEY_ESC) exit(0); /* CP/M from the start (okean_start.asm) */
    if (c < '1' || c > '9') return 0;
    key_pending = 0;
    return (uint8_t)(c - '0');
}

static bool enter_down(void) {
    uint8_t c = key_pending;
    if (c != OK_KEY_ENTER && c != ' ') return false;
    key_pending = 0;
    return true;
}

static bool any_key(void) {
    bool k = next_key() != 0;
    while (ok_key()) {
    }
    return k;
}

static void short_pause(void) { ok_wait(4); }

#elif defined(CPM_TERM)

/* A terminal sends a key when it is pressed, and again as it repeats, not while it is held: what
 * was typed since the last tick. The arrows as the WordStar keys (^S ^D ^E ^X) or VT100's ESC [ A..D,
 * or A D W S; their capitals take the cell beside without stepping, as the space bar and an arrow
 * do; Q gives up in a cave and goes back to CP/M from the title. A key looked at but not taken
 * waits in cpm_pending (frames.c). */
extern uint8_t cpm_pending;

static uint8_t next_key(void) {
    uint8_t c = cpm_pending;
    cpm_pending = 0;
    return c ? c : con_key();
}

static uint8_t read_keys(void) {
    uint8_t k = 0;
    for (uint8_t c; (c = next_key()) != 0;) {
        if (c == 27 && con_key() == '[') {
            c = con_key();
            if (c == 'A') k |= K_UP;
            else if (c == 'B') k |= K_DOWN;
            else if (c == 'C') k |= K_RIGHT;
            else if (c == 'D') k |= K_LEFT;
            continue;
        }
        switch (c) {
            case 'A': k |= K_SNAP; /* fall through */
            case 19: case 'a': k |= K_LEFT; break;
            case 'D': k |= K_SNAP; /* fall through */
            case 4: case 'd': k |= K_RIGHT; break;
            case 'W': k |= K_SNAP; /* fall through */
            case 5: case 'w': k |= K_UP; break;
            case 'S': k |= K_SNAP; /* fall through */
            case 24: case 's': k |= K_DOWN; break;
            case 'q': case 'Q': k |= K_GIVEUP; break;
        }
    }
    return k;
}

static uint8_t read_digit(void) {
    uint8_t c = cpm_pending;
    if (c == 'q' || c == 'Q' || c == 3) cpm_quit();
    if (c < '1' || c > '9') return 0;
    cpm_pending = 0;
    return (uint8_t)(c - '0');
}

static bool enter_down(void) {
    uint8_t c = cpm_pending;
    if (c != 13 && c != 10 && c != ' ') return false;
    cpm_pending = 0;
    return true;
}

static bool any_key(void) {
    bool k = next_key() != 0;
    while (con_key()) {
    }
    return k;
}

static void short_pause(void) {}

#elif defined(MIKROSHA) || defined(KRISTA)

/* The Микроша's matrix, the other way round (rk86.h): the arrows, the space bar, АР2 and ВК in the
 * first bit of their columns, the digits in the third and fourth. */
static uint8_t read_keys(void) {
    uint8_t k = 0;
    if (rk_kbd_col(0) & 0x02) k |= K_UP;
    if (rk_kbd_col(1) & 0x02) k |= K_DOWN;
    if (rk_kbd_col(6) & 0x01) k |= K_LEFT;
    if (rk_kbd_col(7) & 0x01) k |= K_RIGHT;
    if (rk_kbd_col(0) & 0x01) k |= K_SNAP;
    if (rk_kbd_col(1) & 0x01) k |= K_GIVEUP;
    return k;
}

static uint8_t read_digit(void) {
    for (uint8_t d = 1; d <= 7; d++)
        if (rk_kbd_col(d) & 0x04) return d;
    if (rk_kbd_col(0) & 0x08) return 8;
    if (rk_kbd_col(1) & 0x08) return 9;
    return 0;
}

static bool enter_down(void) { return (rk_kbd_col(4) & 0x01) != 0 || (rk_kbd_col(0) & 0x01) != 0; }

static bool any_key(void) {
    for (uint8_t col = 0; col < 8; col++)
        if (rk_kbd_col(col)) return true;
    return false;
}

static void short_pause(void) { rk_wait(4); }

#elif defined(PARTNER) || defined(APOGEY) || defined(RK86)

/* The keyboard's matrix past the monitor (rk86.h): column 1 ВК and the arrows, column 0 АР2, column
 * 7 the space bar, columns 2 and 3 the digits. */
static uint8_t read_keys(void) {
    uint8_t a = rk_kbd_col(1), k = 0;
    if (a & 0x20) k |= K_UP;
    if (a & 0x80) k |= K_DOWN;
    if (a & 0x10) k |= K_LEFT;
    if (a & 0x40) k |= K_RIGHT;
    if (rk_kbd_col(7) & 0x80) k |= K_SNAP;
    if (rk_kbd_col(0) & 0x04) k |= K_GIVEUP;
    return k;
}

/* The digit key held, 1..9, or 0: '0' to '7' are the bits of column 2, '8' and '9' the first two
 * of column 3. */
static uint8_t read_digit(void) {
    uint8_t lo = rk_kbd_col(2), hi = rk_kbd_col(3);
    for (uint8_t d = 1; d <= 7; d++)
        if (lo & (1u << d)) return d;
    if (hi & 1) return 8;
    if (hi & 2) return 9;
    return 0;
}

static bool enter_down(void) { return (rk_kbd_col(1) & 0x04) != 0 || (rk_kbd_col(7) & 0x80) != 0; }

static bool any_key(void) {
    for (uint8_t col = 0; col < 8; col++)
        if (rk_kbd_col(col)) return true;
    return false;
}

#ifdef PARTNER
static void short_pause(void) { pt_wait(4); }
#else
static void short_pause(void) { rk_wait(4); }
#endif

#elif defined(LVIV)

/* СТР gives up: the Lviv has no Esc. */
static uint8_t read_keys(void) {
    uint8_t a = lv_kbd_func(LV_FUNC_ARROWS), k = 0;
    if (a & 2) k |= K_UP;
    if (a & 8) k |= K_DOWN;
    if (a & 4) k |= K_LEFT;
    if (a & 1) k |= K_RIGHT;
    if (lv_kbd_row(LV_ROW_SPACE) & LV_KEY_SPACE) k |= K_SNAP;
    if (lv_kbd_row(LV_ROW_CLEAR) & LV_KEY_CLEAR) k |= K_GIVEUP;
    return k;
}

/* The digit key held, 1..9, or 0: '1' to '5' are bits 7 to 3 of one half row, '6' to '8' bits 0
 * to 2 of another, and '9' its bit 7. */
static uint8_t read_digit(void) {
    uint8_t a = lv_kbd_row(LV_ROW_DIGITS), b = lv_kbd_row(LV_ROW_DIGITS2);
    for (uint8_t d = 1; d <= 5; d++)
        if (a & (0x100u >> d)) return d;
    for (uint8_t d = 6; d <= 8; d++)
        if (b & (1u << (d - 6))) return d;
    if (b & 0x80) return 9;
    return 0;
}

static bool enter_down(void) {
    return (lv_kbd_row(LV_ROW_ENTER) & LV_KEY_ENTER) != 0 || (lv_kbd_row(LV_ROW_SPACE) & LV_KEY_SPACE) != 0;
}

static bool any_key(void) {
    for (uint8_t row = 0; row < 8; row++)
        if (lv_kbd_row(row)) return true;
    for (uint8_t row = 0; row < 4; row++)
        if (lv_kbd_func(row)) return true;
    return false;
}

static void short_pause(void) { bp_wait(1000); }

#else

static uint8_t read_keys(void) {
    unsigned b = sp_kbd_row(5);
    uint8_t k = 0;
    if (b & SP_KEY_UP) k |= K_UP;
    if (b & SP_KEY_DOWN) k |= K_DOWN;
    if (b & SP_KEY_LEFT) k |= K_LEFT;
    if (b & SP_KEY_RIGHT) k |= K_RIGHT;
    if (b & SP_KEY_SPACE) k |= K_SNAP;
    if (b & SP_KEY_ESC) k |= K_GIVEUP;
    return k;
}

/* The digit key held, 1..9, or 0: the second row of the matrix, '1' in its second column. */
static uint8_t read_digit(void) {
    unsigned b = sp_kbd_row(1);
    for (uint8_t d = 1; d <= 9; d++)
        if (b & (0x800u >> d)) return d;
    return 0;
}

static bool enter_down(void) { return (sp_kbd_row(5) & (SP_KEY_ENTER | SP_KEY_SPACE)) != 0; }

static bool any_key(void) {
    for (int row = 0; row < 6; row++)
        if (sp_kbd_row(row)) return true;
    return false;
}

static void short_pause(void) { bp_wait(1000); }

#endif

static void wait_release(void) {
    while (any_key()) short_pause();
}

/* ------------------------------------------------------------------------- */
/* Text                                                                      */
/* ------------------------------------------------------------------------- */

/* How many characters a UTF-8 string shows. */
static uint8_t text_len(const char *s) {
    uint8_t n = 0;
    for (; *s; s++)
        if (((uint8_t)*s & 0xC0u) != 0x80u) n++;
    return n;
}

static void centred(uint8_t cy, uint8_t color, const char *s) {
    text_draw((uint8_t)((SCREEN_COLS - text_len(s)) / 2), cy, color, s);
}

/* ------------------------------------------------------------------------- */
/* The title                                                                 */
/* ------------------------------------------------------------------------- */

/* «АЛМАЗЫ» in letters five cells by seven, each cell a diamond. */
#ifdef NARROW_SCREEN
/* Thirty-two cells across are too few for six letters of five: the Vector's are four wide, but for
 * М and Ы, which do not read at four, and the word fits on one line. */
static const char *const title_letters[6][7] = {
    {".##.", "#..#", "#..#", "####", "#..#", "#..#", "#..#"},
    {".###", "#..#", "#..#", "#..#", "#..#", "#..#", "#..#"},
    {"#...#", "##.##", "#.#.#", "#.#.#", "#...#", "#...#", "#...#"},
    {".##.", "#..#", "#..#", "####", "#..#", "#..#", "#..#"},
    {"###.", "...#", "...#", ".##.", "...#", "...#", "###."},
    {"#...#", "#...#", "#...#", "##..#", "#.#.#", "#.#.#", "##..#"},
};
#else
static const char *const title_letters[6][7] = {
    {".###.", "#...#", "#...#", "#####", "#...#", "#...#", "#...#"},
    {"..###", ".#..#", ".#..#", ".#..#", ".#..#", ".#..#", "#...#"},
    {"#...#", "##.##", "#.#.#", "#.#.#", "#...#", "#...#", "#...#"},
    {".###.", "#...#", "#...#", "#####", "#...#", "#...#", "#...#"},
    {".###.", "#...#", "....#", "..##.", "....#", "#...#", ".###."},
    {"#...#", "#...#", "#...#", "##..#", "#.#.#", "#.#.#", "##..#"},
};
#endif

/* Where the letters go, and the rest of the title. On the Specialist, 48 cells across, the six
 * letters stand in a row; on the Vector and the Lviv, 32 across, in a row too, of narrower
 * letters. */
#ifdef NARROW_SCREEN
static uint8_t letter_x(uint8_t l) {
    static const uint8_t x[6] = {0, 5, 10, 16, 21, 26}; /* 4 4 5 4 4 5 wide, a cell between */
    return x[l];
}
#ifdef ROWS_24
/* The Spectrum's and the ПК8000's 24 rows: the same, closer together. */
static uint8_t letter_y(uint8_t l) { (void)l; return 2; }
enum {
    TITLE_STEEL_Y = 0, TITLE_BOULDER_Y = 10, TITLE_LINES_Y = 12, TITLE_CAVE_Y = 18, TITLE_KEYS_Y = 19,
    TITLE_START_Y = 21, TITLE_CREDIT_Y = 22
};
#else
static uint8_t letter_y(uint8_t l) { (void)l; return 5; }
enum {
    TITLE_STEEL_Y = 1, TITLE_BOULDER_Y = 14, TITLE_LINES_Y = 16, TITLE_CAVE_Y = 22, TITLE_KEYS_Y = 23,
    TITLE_START_Y = 25, TITLE_CREDIT_Y = 28
};
#endif
#ifdef OKEAN
#define TITLE_HOW "ПРОБЕЛ, СТРЕЛКА - ВЗЯТЬ" /* one after the other: the keys type, not hold */
#else
#define TITLE_HOW "ПРОБЕЛ+СТРЕЛКА - ВЗЯТЬ"
#endif
#else
static uint8_t letter_x(uint8_t l) { return (uint8_t)(6 + l * 6); }
static uint8_t letter_y(uint8_t l) { (void)l; return 3; }
enum {
    TITLE_STEEL_Y = 1, TITLE_BOULDER_Y = 11, TITLE_LINES_Y = 13, TITLE_CAVE_Y = 21, TITLE_KEYS_Y = 22,
    TITLE_START_Y = 25, TITLE_CREDIT_Y = 29
};
#define TITLE_HOW "ПРОБЕЛ И СТРЕЛКА - ВЗЯТЬ, НЕ СХОДЯ С МЕСТА"
#endif

/* Every machine takes ВК or the space bar, and says so alike -- the Spectrum's ВК is ENTER. The
 * key to give up is ESC where there is one; the Lviv has none, and gives up with СТР, the
 * Spectrum with BREAK. */
#ifdef ZX_SPECTRUM
#define TITLE_START "ENTER ИЛИ ПРОБЕЛ - НАЧАТЬ"
#define TITLE_WALK "СТРЕЛКИ ИЛИ QAOP - ХОДИТЬ"
#else
#define TITLE_START "ВК ИЛИ ПРОБЕЛ - НАЧАТЬ"
#define TITLE_WALK "СТРЕЛКИ - ХОДИТЬ"
#endif
#if defined(MASTER_SYSTEM)
#undef TITLE_HOW
#define TITLE_HOW "КНОПКА 1+КРЕСТ - ВЗЯТЬ"
#undef TITLE_START
#undef TITLE_WALK
#define TITLE_START "КНОПКА 2 - НАЧАТЬ"
#define TITLE_WALK "КРЕСТОВИНА - ХОДИТЬ"
#define TITLE_GIVEUP "PAUSE - СДАТЬСЯ"
#elif defined(LVIV)
#define TITLE_GIVEUP "СТР - СДАТЬСЯ"
#elif defined(CPM_TERM)
#define TITLE_GIVEUP "Q - СДАТЬСЯ"
#elif defined(PARTNER) || defined(APOGEY) || defined(RK86) || defined(MIKROSHA) || defined(KRISTA)
#define TITLE_GIVEUP "АР2 - СДАТЬСЯ"
#elif defined(ZX_SPECTRUM)
#define TITLE_GIVEUP "BREAK - СДАТЬСЯ"
#elif defined(KORVET)
#define TITLE_GIVEUP "ПРФ - СДАТЬСЯ"
#else
#define TITLE_GIVEUP "ESC - СДАТЬСЯ"
#endif

static uint8_t title_clock;

/* One frame of the title: every diamond of the letters one step on, each at its own phase. */
static void title_frame(void) {
    title_clock++;
    for (uint8_t l = 0; l < 6; l++) {
        uint8_t lx = letter_x(l), ly = letter_y(l);
        for (uint8_t y = 0; y < 7; y++) {
            const char *row = title_letters[l][y];
            for (uint8_t x = 0; row[x]; x++)
                if (row[x] == '#')
                    tile_draw((uint8_t)(lx + x), (uint8_t)(ly + y),
                              (uint8_t)(TL_DIAMOND0 + ((title_clock + x + y + l) & 3)));
        }
#ifdef CLOCK_POLL
        CLOCK_POLL(); /* a clock to be read often (boulder.h) */
#endif
    }
}

static void title_cave_number(uint8_t n) {
    uint8_t x = (uint8_t)((SCREEN_COLS - 8) / 2);
    text_draw(x, TITLE_CAVE_Y, COL_YELLOW, "ПЕЩЕРА ");
    number_draw((uint8_t)(x + 7), TITLE_CAVE_Y, COL_WHITE, (uint32_t)n + 1, 1);
#ifdef MASTER_SYSTEM
    title_cave_shown = (uint8_t)(n + 1);
#endif
}

enum { TITLE_DEMO = 0xFF };

/* The title, until Enter or the space bar -- the first cave, which the digits choose -- or until
 * the tune has played twice with no key touched: TITLE_DEMO. */
static uint8_t title(uint8_t start) {
    screen_clear();
#ifdef CAVE_PALETTES
    cave_colours(PAL_TITLE);
#endif
    for (uint8_t x = 2 * (SCREEN_COLS > 40); x < SCREEN_COLS - 2 * (SCREEN_COLS > 40); x++) {
        tile_draw(x, TITLE_STEEL_Y, TL_STEEL);
        tile_draw(x, TITLE_BOULDER_Y, TL_BOULDER);
    }
    title_frame();
    centred(TITLE_LINES_Y, COL_WHITE, "СОБЕРИ АЛМАЗЫ И НАЙДИ ВЫХОД");
    centred(TITLE_LINES_Y + 2, COL_CYAN, TITLE_WALK);
    centred(TITLE_LINES_Y + 3, COL_CYAN, TITLE_HOW);
    centred(TITLE_LINES_Y + 4, COL_CYAN, TITLE_GIVEUP);
    title_cave_number(start);
#ifdef MASTER_SYSTEM
    centred(TITLE_KEYS_Y, COL_YELLOW, "(ВЛЕВО, ВПРАВО)");
#else
    centred(TITLE_KEYS_Y, COL_YELLOW, "(КЛАВИШИ 1-6)");
#endif
    centred(TITLE_START_Y, COL_GREEN, TITLE_START);
    centred(TITLE_CREDIT_Y, COL_MAGENTA, "НАПИСАНО НА СИ, КОМПИЛЯТОР X80CC");
    centred(TITLE_CREDIT_Y + 1, COL_BLUE, "ПО МОТИВАМ BOULDER DASH (1984)");
    for (;;) {
        if (!music_title(title_frame, 2)) return TITLE_DEMO;
        uint8_t d = read_digit();
        if (d && d <= num_caves) {
            start = (uint8_t)(d - 1);
            title_cave_number(start);
        }
        if (enter_down()) {
            wait_release();
            return start;
        }
        wait_release();
    }
}

/* ------------------------------------------------------------------------- */
/* The status line                                                           */
/* ------------------------------------------------------------------------- */

/* Where each part of it is, in cells across the screen: the diamonds collected and needed, the
 * time, the score, the lives, and the labels. The Vector's 32 cells take all of it with a cell
 * between each, and none to spare. */
#ifdef NARROW_SCREEN
enum { ST_DIAMOND = 0, ST_COLLECTED = 1, ST_SLASH = 3, ST_NEEDED = 4, ST_TIME_LABEL = 7, ST_TIME = 13,
       ST_SCORE_LABEL = 17, ST_SCORE = 22, ST_LIVES_ICON = 29, ST_X = 30, ST_LIVES = 31 };
#else
enum { ST_DIAMOND = 1, ST_COLLECTED = 2, ST_SLASH = 4, ST_NEEDED = 5, ST_TIME_LABEL = 10, ST_TIME = 16,
       ST_SCORE_LABEL = 21, ST_SCORE = 26, ST_LIVES_ICON = 36, ST_X = 37, ST_LIVES = 38 };
#endif

static struct {
    uint8_t collected, time, lives;
    uint32_t score;
    bool valid;
} shown;

/* The numbers that changed, drawn again; returns what that cost. */
static uint32_t status_update(void) {
    uint32_t chars = 0;
    if (!shown.valid) {
        tile_draw(ST_DIAMOND, STATUS_Y, TL_DIAMOND0);
        text_draw(ST_SLASH, STATUS_Y, COL_WHITE, "/");
        number_draw(ST_NEEDED, STATUS_Y, COL_WHITE, game.def->needed, 2);
        text_draw(ST_TIME_LABEL, STATUS_Y, COL_YELLOW, "ВРЕМЯ");
        text_draw(ST_SCORE_LABEL, STATUS_Y, COL_WHITE, "ОЧКИ");
        tile_draw(ST_LIVES_ICON, STATUS_Y, TL_STAND);
        text_draw(ST_X, STATUS_Y, COL_YELLOW, "x");
        chars += 16;
    }
    if (!shown.valid || shown.collected != game.collected) {
        shown.collected = game.collected;
        number_draw(ST_COLLECTED, STATUS_Y, game.collected >= game.def->needed ? COL_GREEN : COL_CYAN,
                    game.collected, 2);
        chars += 2;
    }
    if (!shown.valid || shown.time != game.time) {
        shown.time = game.time;
        number_draw(ST_TIME, STATUS_Y, game.time < 10 ? COL_RED : COL_YELLOW, game.time, 3);
        chars += 3;
    }
    if (!shown.valid || shown.score != game.score) {
        shown.score = game.score;
        number_draw(ST_SCORE, STATUS_Y, COL_WHITE, game.score, 6);
        chars += 6;
    }
    if (!shown.valid || shown.lives != game.lives) {
        shown.lives = game.lives;
        number_draw(ST_LIVES, STATUS_Y, COL_YELLOW, game.lives, 1);
        chars += 1;
    }
    shown.valid = true;
#ifdef FRAME_CLOCK
    return chars;
#else
    return chars * COST_CHAR;
#endif
}

/* ------------------------------------------------------------------------- */
/* A cave                                                                    */
/* ------------------------------------------------------------------------- */

enum { R_DIED, R_EXITED, R_STOPPED };



/* A cave, played -- or, in the demonstration, played by bot.c until a key is touched. */
static uint8_t run_cave(uint8_t n, bool demo) {
    screen_clear();
#ifdef CAVE_PALETTES
    cave_colours(n); /* each cave its palette; set once the screen is black, not to show the last */
#endif
    game_start_cave(&caves[n]);
    if (demo) bot_reset();
    tiles_invalidate();
    tiles_refresh_all(0);
    shown.valid = false;
    text_draw(CAVE_X, NAME_Y, COL_GREEN, "ПЕЩЕРА ");
    number_draw(CAVE_X + 7, NAME_Y, COL_WHITE, (uint32_t)n + 1, 1);
    text_draw(CAVE_X + 9, NAME_Y, COL_GREEN, caves[n].name);
#if defined(ROWS_24)
    if (demo) text_draw(CAVE_X + 28, NAME_Y, COL_YELLOW, "ДЕМО"); /* one line: the name's */
#elif defined(NARROW_SCREEN)
    if (demo) text_draw(CAVE_X, NAME_Y + 1, COL_YELLOW, "ДЕМОНСТРАЦИЯ");
#else
    if (demo) text_draw(CAVE_X + 30, NAME_Y, COL_YELLOW, "ДЕМОНСТРАЦИЯ");
#endif

    uint8_t clock = 0, hold = 0;
    for (;;) {
        uint8_t keys;
        uint32_t thought = 0;
        if (demo) {
            if (any_key()) {
                wait_release();
                return R_STOPPED;
            }
            keys = bot_keys(&thought);
        } else {
            keys = read_keys();
        }
        uint8_t before = game.time;
        game_tick(keys);
        uint16_t ev = game.events;
        unsigned drawn = tiles_refresh(clock++);

        switch (game.state) {
            case S_PLAY:
                if (game.time != before && game.time < 10) ev |= EV_TIME;
                break;
            case S_DEAD:
            case S_OUT_OF_TIME:
                if (game.state_ticks > 24) return R_DIED;
                break;
            case S_EXITED:
                /* The time left, counted into the score up to eight seconds a tick. */
                if (game.time) {
                    uint8_t k = game.time >= 8 ? 8 : game.time;
                    game.time = (uint8_t)(game.time - k);
                    game.score += k;
                    ev |= EV_BONUS;
                } else if (++hold > 12) {
                    return R_EXITED;
                }
                break;
            default: break;
        }

#ifdef FRAME_CLOCK
        (void)drawn;
        (void)thought;
        status_update();
        tick_wait(ev);
#else
        uint32_t cost = COST_BASE + (uint32_t)game.active * COST_ACTIVE +
                        (uint32_t)game.creatures * (COST_CREATURE - COST_ACTIVE) +
                        (uint32_t)drawn * COST_DRAW + refresh_dirty * COST_LOOK +
                        refresh_animated * COST_ANIM + status_update() + thought;
#ifdef SPECIALIST
        /* The MX2 in its own mode has a clock, and waits for it (mx2.c). */
        if (colour_scheme == SCHEME_16) mx2_tick(ev);
        else
#endif
            sound_pad(cost < TICK_T ? TICK_T - cost : 0, ev);
#endif
    }
}

static void game_over(void) {
    screen_clear();
#ifdef CAVE_PALETTES
    cave_colours(PAL_TITLE);
#endif
    centred(12, COL_RED, "ИГРА ОКОНЧЕНА");
    uint8_t x = (uint8_t)((SCREEN_COLS - 11) / 2);
    text_draw(x, 15, COL_WHITE, "ОЧКИ");
    number_draw((uint8_t)(x + 5), 15, COL_YELLOW, game.score, 6);
    /* Four seconds, or a key. */
    for (uint8_t i = 0; i < 32 && !any_key(); i++) pause_tick();
    wait_release();
}

/* The last cave left through its exit: the score, and the title's tune, over and over, until a
 * key is pressed -- then back to the title. */
static void victory(void) {
    screen_clear();
#ifdef CAVE_PALETTES
    cave_colours(PAL_TITLE);
#endif
    centred(12, COL_GREEN, "ВСЕ ПЕЩЕРЫ ПРОЙДЕНЫ");
    uint8_t x = (uint8_t)((SCREEN_COLS - 11) / 2);
    text_draw(x, 15, COL_WHITE, "ОЧКИ");
    number_draw((uint8_t)(x + 5), 15, COL_YELLOW, game.score, 6);
    centred(19, COL_CYAN, "НАЖМИ ЛЮБУЮ КЛАВИШУ");
    wait_release(); /* the keys of the last move let go first */
    music_title(0, 0);
    wait_release();
}

/* A game from cave `start` with the lives it has: to the exit of the last cave, or to the end of
 * the lives. */
static void play_game(uint8_t start) {
    uint8_t n = start;
    while (game.lives) {
        if (run_cave(n, false) == R_EXITED) {
            if (n + 1 == num_caves) {
                victory();
                return;
            }
            n++;
        } else {
            game.lives--;
        }
    }
    game_over();
}

#ifdef SPECIALIST
/* The colour scheme `d` (boulder.h), and what the machine needs for it. */
static void use_scheme(uint8_t d) {
    colour_scheme = d;
    /* The MX2 comes up in five colours: its configuration register, 0F7F8h, D1 set for eight, D0
     * set for its own ROM switched off, as the game is in RAM. Only for eight colours: on a
     * plain Specialist the address is the optional second PPI's. */
    if (d == SCHEME_8) *(volatile uint8_t *)0xF7F8u = 0x03;
    /* Sixteen colours are the MX2's own mode's: the machine into it, the keyboard and the speaker
     * looked for where they are there, and the latch set to white on black for the screen to be
     * cleared in. */
    if (d == SCHEME_16) {
        sp_mx2_enter();
        sound_on_mx2();
        *(volatile uint8_t *)0xFFF8u = 0xF0;
        screen_clear();
    }
}

/* What the machine has for colour: the player says, since a program cannot find out. Drawn in
 * white, which is the one code every machine takes alike. */
static void choose_scheme(void) {
    screen_clear();
    text_draw(17, 11, COL_WHITE, "ВЫБЕРИ ТИП:");
    text_draw(17, 13, COL_WHITE, "1 - МОНОХРОМ");
    text_draw(17, 14, COL_WHITE, "2 - 5 ЦВЕТОВ");
    text_draw(17, 15, COL_WHITE, "3 - 8 ЦВЕТОВ");
    text_draw(17, 16, COL_WHITE, "4 - 16 ЦВЕТОВ (MX2)");
    uint8_t d;
    while ((d = read_digit()) < SCHEME_MONO || d > SCHEME_16) short_pause();
    wait_release();
    use_scheme(d);
}
#endif

#ifdef VECTOR06C
/* The Vector has sixteen colours whatever it is: eight or sixteen is a matter of taste, the
 * pictures of the Specialist's eight colours or those of its sixteen. */
static void use_scheme(uint8_t d) {
    colour_scheme = d;
    if (d == SCHEME_16) {
        palette_16();
        screen_clear();
    }
}

static void choose_scheme(void) {
    screen_clear();
    text_draw(9, 12, COL_WHITE, "ВЫБЕРИ ТИП:");
    text_draw(9, 14, COL_WHITE, "1 - 8 ЦВЕТОВ");
    text_draw(9, 15, COL_WHITE, "2 - 16 ЦВЕТОВ");
    uint8_t d;
    while ((d = read_digit()) < 1 || d > 2) short_pause();
    wait_release();
    use_scheme(d == 1 ? SCHEME_8 : SCHEME_16);
}
#endif


int main(void) {
    platform_init();
#if defined(SPECIALIST) || defined(VECTOR06C)
    choose_scheme();
#endif
    tiles_init();
    uint8_t start = 0;
    for (;;) {
        uint8_t chosen = title(start);
        game.lives = 3;
        game.score = 0;
        if (chosen == TITLE_DEMO) {
            /* The two caves the demonstration's player gets through, in turn. */
            static uint8_t demo_cave;
            run_cave(demo_cave, true);
            demo_cave ^= 1;
            continue;
        }
        start = chosen;
        play_game(start);
    }
}
