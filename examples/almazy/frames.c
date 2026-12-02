/* frames.c -- «Алмазы» on the ZX Spectrum 48, the ПК8000 and the Радио-86РК's kin: the pace and the
 * sound.
 *
 * The two keep time as the Vector does, by the frame interrupt -- the Spectrum's ROM's, which
 * counts the frames in FRAMES, the ПК8000's of its board support package (pk_frames) -- and a tick
 * waits for the frame it is due at: eight ticks a second is 6.25 frames, so 6, 6, 6 and 7. But
 * neither has a timer to make a sound by itself: the speaker is a bit the processor flips. So the
 * sound is made while the tick waits, a frame at a time, by zx_beep or pk_beep: the effect the
 * tick's events started, in the Vector's notes and at its pace, heard in what is left of each
 * tick, as on the Specialist.
 *
 * The notes are the Vector's divisors of its timer's 1.5 MHz: a half of the wave is 7/6 of one in
 * the Spectrum's 3.5 MHz T-states, which zx_beep takes as 61 + 24 * loops; 5/6 of one in the
 * ПК8000's 2.5 MHz, which pk_beep takes as 64 + 24 * loops.
 *
 * The Океан-240 too, by its board support package's timer interrupt (ok_frames), its speaker a bit
 * flipped by ok_beep; its keyboard types, as CP/M's terminal, and each cave has its palette of
 * four colours.
 *
 * The Партнёр keeps time the same way, by its frame interrupt (pt_frames), but has a timer for the
 * sound, the МЦПГ's: the note is set when it changes, and plays by itself while the tick waits. So
 * does the Корвет, by its board support package's frame interrupt (kv_frames) and its own timer.
 * The Апогей, the Микроша and the Криста have no interrupt, but a timer whose counter tells the time
 * (rk_frames, in fiftieths of a second) and whose other counter plays the note; the Радио-86РК
 * counts its display controller's frames, and its speaker is INTE, which rk_buzz flips as the
 * Spectrum's zx_beep flips its bit.
 */
#include "boulder.h"

#if defined(PK8000)
#define FRAMES ((uint8_t)pk_frames)
#define BEEP(until, loops) pk_beep(until, loops)
#define ANY_KEY() pk_any_key()
#define HALF_NUM 5u
#define BEEP_T0 64u

static void wait_until(uint8_t until) {
    while ((int8_t)(uint8_t)((uint8_t)pk_frames - until) < 0) __asm__ volatile("HALT");
}

static bool pk_any_key(void) {
    for (uint8_t row = 0; row < 10; row++)
        if (pk_kbd_row(row)) return true;
    return false;
}
#elif defined(MSX) || defined(MASTER_SYSTEM)
/* The MSX's PSG and the Master System's SN76489 play a note by themselves, of 1789773 / 16 Hz
 * and 3579545 / 32 Hz over its number: both 0.0746 of the Vector's divisor, which is of 1.5 MHz. */
#define TONE_OF(d) ((uint16_t)((uint32_t)(d) * 191u / 2560u))
#ifdef MSX
#define FRAMES ((uint8_t)MSX_JIFFY)
#define ANY_KEY() msx_any_key()
#define SOUND(n) msx_tone(0, n, 12)
#define SILENCE() msx_quiet()

static bool msx_any_key(void) {
    for (uint8_t row = 0; row < 9; row++)
        if ((uint8_t)~msx_snsmat(row)) return true;
    return false;
}
#else
#define FRAMES ((uint8_t)sms_frames)
#define ANY_KEY() (sms_joypad() != 0 || sms_paused)
#define SOUND(n) sms_tone(0, n, 12)
#define SILENCE() sms_quiet()

/* RGBI, the sixteen-colour pictures' -- bit 3 bright, then red, green and blue -- as the chip's:
 * a dark colour's channels 2, a bright one's 3 and the others 1; grey, bright black, 1; brown, the
 * dark yellow, red 2 and green 1. */
void platform_init(void) {
    for (uint8_t c = 0; c < 16; c++) {
        uint8_t on = c & 8 ? 3 : 2, off = c & 8 ? 1 : 0;
        uint8_t r = c & 4 ? on : off, g = c & 2 ? on : off, b = c & 1 ? on : off;
        if (c == 6) g = 1;
        sms_color(c, SMS_RGB(r, g, b));
    }
    sms_draw_from = TILE_BASE + TL_NUM;
    sms_cls();
}
#endif

static void wait_until(uint8_t until) {
    while ((int8_t)(uint8_t)(FRAMES - until) < 0) __asm__ volatile("HALT");
}

static uint16_t playing;

static void BEEP(uint8_t until, uint16_t n) {
    if (n != playing) {
        SOUND(n);
        playing = n;
    }
    wait_until(until);
}

static void QUIET(void) {
    if (playing) {
        SILENCE();
        playing = 0;
    }
}
#elif defined(KORVET)
#define FRAMES ((uint8_t)kv_frames)
#define ANY_KEY() kv_any_key()
/* The Корвет's timer counts 2 MHz, the Vector's 1.5: its divisor is a third more. */
#define TONE_OF(d) ((uint16_t)((d) + (d) / 3u))

static void wait_until(uint8_t until) {
    while ((int8_t)(uint8_t)((uint8_t)kv_frames - until) < 0) __asm__ volatile("HALT");
}

/* The timer plays a note by itself: set once, and changed only for another. */
static uint16_t playing;

static void BEEP(uint8_t until, uint16_t divisor) {
    if (divisor != playing) {
        kv_sound(divisor);
        playing = divisor;
    }
    wait_until(until);
}

static void QUIET(void) {
    if (playing) {
        kv_quiet();
        playing = 0;
    }
}

static bool kv_any_key(void) {
    for (uint8_t row = 0; row < 11; row++)
        if (kv_kbd_row(row)) return true;
    return false;
}
#elif defined(OKEAN)
#define FRAMES ((uint8_t)ok_frames)
#define BEEP(until, loops) ok_beep(until, loops)
#define ANY_KEY() ok_any_key()
#define QUIET() ((void)0)

static void wait_until(uint8_t until) {
    while ((int8_t)(uint8_t)((uint8_t)ok_frames - until) < 0) __asm__ volatile("HALT");
}

/* The speaker is a bit the processor flips: half the Vector's period is 4/5 of one in the
 * Океан's 2.4 MHz T-states, which ok_beep takes as 64 + 24 * loops. */
static uint16_t ok_loops(uint16_t divisor) {
    uint16_t half = (uint16_t)(divisor - divisor / 5u);
    return half > 64u + 24u ? (uint16_t)((half - 64u) / 24u) : 1u;
}
#define TONE_OF(d) ok_loops(d)

/* A key typed is kept for main.c's to take (key_pending): the keyboard types, as a terminal. */
uint8_t key_pending;

static bool ok_any_key(void) {
    if (!key_pending) key_pending = ok_key();
    return key_pending != 0;
}

/* Each cave its palette of the machine's seven, as on the Lviv (lviv.c): black and three. */
static const uint8_t cave_palette[6] = {
    OK_PAL_GCR, /* ПЕРВАЯ ШАХТА: red earth, the stones cyan and green, the diamonds cyan */
    OK_PAL_GCR, /* СВЕТЛЯЧКИ: in blue, of the palette with it, the diamonds would hardly show */
    OK_PAL_GCR, /* БАБОЧКИ */
    OK_PAL_GYW, /* АМЁБА: the amoeba green, the stones yellow */
    OK_PAL_GCR, /* МАГИЯ */
    OK_PAL_GBR, /* ЛАБИРИНТ */
};

void cave_colours(uint8_t n) {
    ok_palette(n == PAL_TITLE ? OK_PAL_GYW : cave_palette[n % 6]);
    tiles_colour();
}
#elif defined(PARTNER)
#define FRAMES ((uint8_t)pt_frames)
#define ANY_KEY() pt_any_key()
/* The МЦПГ's timer counts 2 MHz, the Vector's 1.5: its divisor is a third more. */
#define TONE_OF(d) ((uint16_t)((d) + (d) / 3u))

static void wait_until(uint8_t until) {
    while ((int8_t)(uint8_t)((uint8_t)pt_frames - until) < 0) __asm__ volatile("HALT");
}

/* The timer plays a note by itself: set once, and changed only for another. */
static uint16_t playing;

static void BEEP(uint8_t until, uint16_t divisor) {
    if (divisor != playing) {
        pt_tone(divisor);
        playing = divisor;
    }
    wait_until(until);
}

static void QUIET(void) {
    if (playing) {
        pt_quiet();
        playing = 0;
    }
}

static bool pt_any_key(void) {
    for (uint8_t col = 0; col < 8; col++)
        if (rk_kbd_col(col)) return true;
    return false;
}
#elif defined(CPM_TERM)
/* CP/M has no clock: a frame is a delay of 40 000 T-states, a fiftieth of a second of a 2 MHz
 * 8080 (NTVCM: -s:2000000), after the work; no sound. */
static uint8_t frames_now;
#define FRAMES frames_now
#define ANY_KEY() cpm_any_key()
#define TONE_OF(d) (d)
#define QUIET() ((void)0)

static void wait_until(uint8_t until) {
    while (frames_now != until) {
        for (unsigned i = 0; i < 1660; i++) __asm__ volatile("");
        frames_now++;
    }
}

#define BEEP(until, divisor) wait_until(until)

/* A key typed is kept for main.c's to take (cpm_pending). */
uint8_t cpm_pending;

static bool cpm_any_key(void) {
    if (!cpm_pending) cpm_pending = con_key();
    return cpm_pending != 0;
}
#elif defined(APOGEY) || defined(MIKROSHA) || defined(KRISTA) || defined(RK86)
#define FRAMES ((uint8_t)rk_frames())
#define ANY_KEY() rk_any_key()

static void wait_until(uint8_t until) {
    while ((int8_t)(uint8_t)((uint8_t)rk_frames() - until) < 0) {
    }
}

static bool rk_any_key(void) {
    for (uint8_t col = 0; col < 8; col++)
        if (rk_kbd_col(col)) return true;
    return false;
}

#ifdef RK86
/* The Радио-86РК's speaker is INTE, flipped by rk_buzz: half the Vector's period is 16/27 of it in
 * the 1 777 777 Hz T-states, which rk_buzz takes as 81 + 24 * loops. */
static uint16_t rk_loops(uint16_t divisor) {
    uint16_t half = (uint16_t)(divisor / 27u * 16u + divisor % 27u * 16u / 27u);
    return half > 81u + 24u ? (uint16_t)((half - 81u) / 24u) : 1u;
}
#define TONE_OF(d) rk_loops(d)
#define BEEP(until, loops) rk_buzz(until, loops)
#define QUIET() ((void)0)
#else
/* The timers count 1 777 777 Hz, the Vector's 1 500 000: their divisor is 19/16 of its. */
#define TONE_OF(d) ((uint16_t)((d) + (d) * 3u / 16u))

static uint16_t playing;

static void BEEP(uint8_t until, uint16_t divisor) {
    if (divisor != playing) {
        rk_tone(divisor);
        playing = divisor;
    }
    wait_until(until);
}

static void QUIET(void) {
    if (playing) {
        rk_quiet();
        playing = 0;
    }
}
#endif
#else
#define FRAMES zx_frames
#define BEEP(until, loops) zx_beep(until, loops)
#define ANY_KEY() (zx_kbd(ZX_HALF_ALL) != 0)
#define HALF_NUM 7u
#define BEEP_T0 61u
#define wait_until(f) zx_wait_until(f)
#endif

#ifndef TONE_OF
/* The speaker is a bit the processor flips: the note is the loops of each half of the wave. */
static uint16_t loops_of(uint16_t divisor) {
    uint16_t half = (uint16_t)(divisor / 6u * HALF_NUM + divisor % 6u * HALF_NUM / 6u);
    return half > BEEP_T0 + 24u ? (uint16_t)((half - BEEP_T0) / 24u) : 1u;
}
#define TONE_OF(d) loops_of(d)
#define QUIET() ((void)0)
#endif

/* ------------------------------------------------------------------------- */
/* The effects                                                               */
/* ------------------------------------------------------------------------- */

/* In order of how much they matter: an effect is interrupted only by one above it. */
enum { FX_NONE, FX_AMOEBA, FX_STEP, FX_DIAMOND, FX_BOULDER, FX_MAGIC, FX_COLLECT, FX_TIME,
       FX_BONUS, FX_EXIT, FX_EXPLODE };

static uint8_t fx, fx_start;
static uint16_t noise_state = 0xACE1;

static uint8_t rnd(void) {
    uint16_t x = noise_state;
    x ^= (uint16_t)(x << 7);
    x ^= (uint16_t)(x >> 9);
    x ^= (uint16_t)(x << 8);
    noise_state = x;
    return (uint8_t)(x >> 8);
}

/* The divisor of the effect's frame `f`, or 0 when it is over: the Vector's (vector.c). */
static uint16_t fx_divisor(uint8_t e, uint8_t f) {
    switch (e) {
        case FX_EXPLODE: /* a roar, lower and quieter each tick: the noise's pitch runs down */
            if (f >= 24) return 0;
            return (uint16_t)(60 + rnd() + (uint16_t)f * 40);
        case FX_EXIT: {  /* E, G, A, C: a note for a tick */
            static const uint16_t note[4] = {2273, 1913, 1710, 1440};
            if (f >= 24) return 0;
            return note[f / 6];
        }
        case FX_BONUS:
            return f < 3 ? (uint16_t)((24 + (rnd() & 7)) * 22u) : 0;
        case FX_TIME:
            return f < 3 ? 900 : 0;
        case FX_COLLECT: {
            static const uint16_t note[3] = {450, 315, 225};
            return f < 3 ? note[f] : 0;
        }
        case FX_MAGIC:
            return f < 3 ? (uint16_t)((6 + (rnd() & 7)) * 22u) : 0;
        case FX_BOULDER:
            return f < 3 ? (uint16_t)(600 + (rnd() & 0x7F) * 8u) : 0;
        case FX_DIAMOND:
            return f < 2 ? (uint16_t)((10 + (rnd() & 7)) * 22u) : 0;
        case FX_STEP:
            return f < 1 ? (uint16_t)(50 + rnd()) : 0;
        case FX_AMOEBA:
            return f < 2 ? (uint16_t)((180 + (rnd() & 31)) * 22u) : 0;
        default: return 0;
    }
}

static uint8_t effect_of(uint16_t ev) {
    if (ev & EV_EXPLODE) return FX_EXPLODE;
    if (ev & EV_EXIT_OPEN) return FX_EXIT;
    if (ev & EV_BONUS) return FX_BONUS;
    if (ev & EV_TIME) return FX_TIME;
    if (ev & EV_COLLECT) return FX_COLLECT;
    if (ev & EV_MAGIC) return FX_MAGIC;
    if (ev & EV_BOULDER) return FX_BOULDER;
    if (ev & EV_DIAMOND) return FX_DIAMOND;
    if (ev & EV_STEP) return FX_STEP;
    if (ev & EV_AMOEBA) return FX_AMOEBA;
    return FX_NONE;
}

/* ------------------------------------------------------------------------- */
/* Time                                                                      */
/* ------------------------------------------------------------------------- */

static uint8_t deadline, tick_count;

/* The end of a tick: starts the effect its events call for, and plays whatever is playing until
 * the frame the tick is due. The effect runs by the frames since it started, whether they were
 * heard or spent on the game's work. */
void tick_wait(uint16_t events) {
    uint8_t e = effect_of(events);
    if (e != FX_NONE && (e >= fx || fx == FX_NONE)) {
        fx = e;
        fx_start = FRAMES;
    }
    /* A tick that is a long way behind, as after a new cave is drawn, starts the count again. */
    if ((int8_t)(uint8_t)(FRAMES - deadline) > 10) deadline = FRAMES;
    deadline = (uint8_t)(deadline + ((tick_count++ & 3) == 3 ? 7 : 6));
    for (;;) {
        uint8_t now = FRAMES;
        if ((int8_t)(uint8_t)(now - deadline) >= 0) break;
        uint16_t d = fx ? fx_divisor(fx, (uint8_t)(now - fx_start)) : 0;
        if (d) {
            BEEP((uint8_t)(now + 1), TONE_OF(d));
        } else {
            fx = FX_NONE;
            QUIET();
            wait_until((uint8_t)(now + 1));
        }
    }
}

/* ------------------------------------------------------------------------- */
/* The title's tune                                                          */
/* ------------------------------------------------------------------------- */

/* The Vector's divisors: 1 500 000 / Hz. */
enum { A4 = 3420, B4 = 3038, C5 = 2858, D5 = 2565, E5 = 2273, F5 = 2160, G5 = 1913, A5 = 1710,
       B5 = 1508, C6 = 1440, REST = 0 };

/* The same tune as the other machines': pairs of a note and its length in eighths. */
static const struct { uint16_t note; uint8_t len; } tune[] = {
    {A4, 1}, {E5, 1}, {A5, 1}, {G5, 1}, {E5, 1}, {C5, 1}, {D5, 1}, {E5, 1},
    {A4, 1}, {E5, 1}, {A5, 1}, {B5, 1}, {C6, 2}, {B5, 1}, {A5, 1},
    {F5, 1}, {A5, 1}, {C6, 1}, {A5, 1}, {G5, 1}, {E5, 1}, {C5, 1}, {D5, 1},
    {E5, 1}, {D5, 1}, {C5, 1}, {B4, 1}, {A4, 3}, {REST, 1},
    {C5, 1}, {E5, 1}, {G5, 1}, {C6, 1}, {B5, 1}, {G5, 1}, {E5, 1}, {G5, 1},
    {A5, 1}, {F5, 1}, {D5, 1}, {F5, 1}, {E5, 2}, {REST, 2},
};

/* Sounds `loops` (or silence, 0) a frame at a time until frame `until`, and says whether a key
 * was touched meanwhile. */
static bool play_until(uint8_t until, uint16_t loops) {
    for (;;) {
        uint8_t now = FRAMES;
        if ((int8_t)(uint8_t)(now - until) >= 0) return false;
        if (ANY_KEY()) return true;
        if (loops) {
            BEEP((uint8_t)(now + 1), loops);
        } else {
            QUIET();
            wait_until((uint8_t)(now + 1));
        }
    }
}

bool music_title(void (*between)(void), uint8_t times) {
    fx = FX_NONE;
    uint8_t t = FRAMES, half = 0;
    for (uint8_t pass = 0; !times || pass < times; pass++) {
        for (unsigned k = 0; k < sizeof tune / sizeof tune[0]; k++) {
            /* An eighth is 7.5 frames. */
            half += (uint8_t)(tune[k].len * 15);
            uint8_t frames = (uint8_t)(half >> 1);
            half &= 1;
            t = (uint8_t)(t + frames);
            /* The letters sparkle first, in silence: the processor is the sound. The note's last
             * frame is silence too, so that two of the same do not run together. */
            if (between) between();
            if (play_until((uint8_t)(t - 1), tune[k].note ? TONE_OF(tune[k].note) : 0)) return true;
            if (play_until(t, 0)) return true;
        }
    }
    return false;
}
