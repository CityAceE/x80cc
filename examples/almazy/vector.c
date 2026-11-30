/* vector.c -- «Алмазы» on the Вектор-06Ц: the palette, the pace, the sound.
 *
 * The Vector's timer, the frame interrupt, makes this the easy machine: a tick waits for the
 * frame it is due at (eight ticks in a second is 6.25 frames, so 6, 6, 6, 7), and the sound is
 * played from the interrupt, a frame at a time, on the timer chip's first counter -- no counting
 * of T-states, and the game's work between two ticks is free to take as long as it takes.
 *
 * A tone is a divisor of the chip's 1.5 MHz: the Specialist's periods, which are 30 T-states
 * apiece at 2 MHz, times 22.5.
 */
#include "boulder.h"

/* The sixteen colours, BBGGGRRR: the first eight the bits of the tiles' numbering (bit 0 blue,
 * 1 green, 2 red), the rest the ones the pictures may use besides. */
static const uint8_t palette[16] = {0x00, 0xC0, 0x38, 0xF8, 0x07, 0xC7, 0x3F, 0xFF,
                                    0x1F, 0x14, 0x52, 0xAD, 0x80, 0x1D, 0x03, 0x8F};

void platform_init(void) { vc_init(palette); }

/* The sixteen of the MX2's mode, RGBI -- bit 3 bright, then red, green and blue -- in BBGGGRRR, as
 * its emulator shows them: a colour at two thirds, or full when bright, and a third of each when
 * bright alone. */
static const uint8_t palette16[16] = {0x00, 0x80, 0x28, 0xA8, 0x05, 0x85, 0x2D, 0xAD,
                                      0x52, 0xD2, 0x7A, 0xFA, 0x57, 0xD7, 0x7F, 0xFF};

void palette_16(void) { vc_palette(palette16); }

/* ------------------------------------------------------------------------- */
/* The effects                                                               */
/* ------------------------------------------------------------------------- */

/* In order of how much they matter: an effect is interrupted only by one above it. */
enum { FX_NONE, FX_AMOEBA, FX_STEP, FX_DIAMOND, FX_BOULDER, FX_MAGIC, FX_COLLECT, FX_TIME,
       FX_BONUS, FX_EXIT, FX_EXPLODE };

static volatile uint8_t fx, fx_frame;
static uint16_t noise_state = 0xACE1;

static uint8_t rnd(void) {
    uint16_t x = noise_state;
    x ^= (uint16_t)(x << 7);
    x ^= (uint16_t)(x >> 9);
    x ^= (uint16_t)(x << 8);
    noise_state = x;
    return (uint8_t)(x >> 8);
}

/* The divisor of the effect's frame `f`, or 0 when it is over. */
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

/* One frame of whatever is playing: the interrupt's. */
void vc_on_frame(void) {
    uint8_t e = fx;
    if (!e) return;
    uint16_t d = fx_divisor(e, fx_frame++);
    if (d) {
        vc_tone(d);
    } else {
        fx = FX_NONE;
        vc_silence();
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

static uint16_t deadline; /* a frame of vc_frames, which is a word */
static uint8_t tick_count;

/* The end of a tick: starts the effect its events call for, and waits for the frame it is due. */
void tick_wait(uint16_t events) {
    uint8_t e = effect_of(events);
    if (e != FX_NONE && (e >= fx || fx == FX_NONE)) {
        fx_frame = 0;
        fx = e;
    }
    /* A tick that is a long way behind, as after a new cave is drawn, starts the count again. */
    if ((int16_t)(uint16_t)(vc_frames - deadline) > 10) deadline = vc_frames;
    deadline = (uint16_t)(deadline + ((tick_count++ & 3) == 3 ? 7 : 6));
    vc_wait_until(deadline);
}

/* ------------------------------------------------------------------------- */
/* The title's tune                                                          */
/* ------------------------------------------------------------------------- */

/* Divisors of the notes: 1 500 000 / Hz. */
enum { A4 = 3420, B4 = 3038, C5 = 2858, D5 = 2565, E5 = 2273, F5 = 2160, G5 = 1913, A5 = 1710,
       B5 = 1508, C6 = 1440, REST = 0 };

/* The same tune as the Specialist's: pairs of a note and its length in eighths. */
static const struct { uint16_t note; uint8_t len; } tune[] = {
    {A4, 1}, {E5, 1}, {A5, 1}, {G5, 1}, {E5, 1}, {C5, 1}, {D5, 1}, {E5, 1},
    {A4, 1}, {E5, 1}, {A5, 1}, {B5, 1}, {C6, 2}, {B5, 1}, {A5, 1},
    {F5, 1}, {A5, 1}, {C6, 1}, {A5, 1}, {G5, 1}, {E5, 1}, {C5, 1}, {D5, 1},
    {E5, 1}, {D5, 1}, {C5, 1}, {B4, 1}, {A4, 3}, {REST, 1},
    {C5, 1}, {E5, 1}, {G5, 1}, {C6, 1}, {B5, 1}, {G5, 1}, {E5, 1}, {G5, 1},
    {A5, 1}, {F5, 1}, {D5, 1}, {F5, 1}, {E5, 2}, {REST, 2},
};

static bool key_down(void) {
    for (uint8_t row = 0; row < 8; row++)
        if (vc_keys[row]) return true;
    return false;
}

/* Waits until frame `until`, and says whether a key was touched meanwhile. */
static bool wait_key(uint8_t until) {
    while ((int8_t)(uint8_t)(vc_frames - until) < 0) {
        if (key_down()) return true;
        __asm__ volatile("HALT");
    }
    return false;
}

bool music_title(void (*between)(void), uint8_t times) {
    fx = FX_NONE;
    uint8_t t = vc_frames, half = 0;
    for (uint8_t pass = 0; !times || pass < times; pass++) {
        for (unsigned k = 0; k < sizeof tune / sizeof tune[0]; k++) {
            /* An eighth is 7.5 frames. */
            half += (uint8_t)(tune[k].len * 15);
            uint8_t frames = (uint8_t)(half >> 1);
            half &= 1;
            t = (uint8_t)(t + frames);
            /* The note sounds by itself, on the timer, so the letters sparkle while it does --
             * drawn in the gap after it, they would take longer than the gap and hold the tune
             * back. Its last frame is silence, so that two of the same do not run together. */
            if (tune[k].note) vc_tone(tune[k].note);
            else vc_silence();
            if (between) between();
            if (wait_key((uint8_t)(t - 1))) {
                vc_silence();
                return true;
            }
            vc_silence();
            if (wait_key(t)) return true;
        }
    }
    return false;
}
