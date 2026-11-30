/* mx2.c -- «Алмазы» on the Specialist-MX2 in its own mode (the sixteen colours): a clock, and the
 * sound on its timer.
 *
 * The MX2 has what the plain Specialist has not, a К580ВИ53 -- three counters clocked at 2 MHz,
 * in the window of devices at 0FFECh -- and with it the game keeps time the way it does on the
 * Vector: a tick waits until its moment has come, instead of counting the T-states of its work.
 * The three counters make either two voices or one voice and a clock, not both
 * (docs of the MX2, 9.3): counter 1 feeds counter 2, and the speaker hears counter 0 and counter
 * 2 through a NOR. So here counter 0 is the voice, and counters 1 and 2 are the clock: counter 1
 * divides 2 MHz by 250, and counter 2 counts what comes out, 8000 a second, in mode 0 -- whose
 * output stays low while it counts, so that the NOR hears counter 0 alone.
 *
 * A voice on a timer plays on by itself: a note sounds while the game works, and the title's
 * letters sparkle during the notes instead of between them.
 */
#include "boulder.h"

#ifdef SPECIALIST

#define T_COUNT0 (*(volatile uint8_t *)0xFFECu)
#define T_COUNT2 (*(volatile uint8_t *)0xFFEEu)
#define T_CONTROL (*(volatile uint8_t *)0xFFEFu)

enum { UNITS_PER_TICK = 1000 }; /* 8000 a second, eight ticks */

/* ------------------------------------------------------------------------- */
/* The clock                                                                 */
/* ------------------------------------------------------------------------- */

static uint16_t clock_now; /* in units of 1/8000 s, since the start: a 16-bit count, wrapping */
static uint16_t last_raw;  /* what counter 2 read last */

static uint16_t read_counter2(void) {
    T_CONTROL = 0x80; /* latch counter 2 */
    uint8_t lo = T_COUNT2;
    uint8_t hi = T_COUNT2;
    return (uint16_t)(hi << 8 | lo);
}

/* Counter 2 from the top: a count of zero is 65536, eight seconds. Its output goes high when the
 * count runs out, and that would silence the voice, so the clock loads it again long before --
 * and waits for the new count to be there, which it is after one of counter 1's pulses. */
static void restart_counter2(void) {
    T_CONTROL = 0xB0; /* counter 2, both bytes, mode 0 */
    T_COUNT2 = 0;
    T_COUNT2 = 0;
    uint16_t raw;
    do raw = read_counter2();
    while (raw < 0x8000u);
    last_raw = raw;
}

static uint16_t now(void) {
    uint16_t raw = read_counter2();
    clock_now += (uint16_t)(last_raw - raw); /* it counts down */
    last_raw = raw;
    if (raw < 0x8000u) restart_counter2();
    return clock_now;
}

/* ------------------------------------------------------------------------- */
/* The voice                                                                 */
/* ------------------------------------------------------------------------- */

static uint16_t voice_divisor;

/* Counter 0 as a square wave of 2 MHz / divisor, or, for 0, silent: mode 0 with no count, its
 * output held low. Written only when it changes, so that a note is not restarted. */
static void voice(uint16_t divisor) {
    if (divisor == voice_divisor) return;
    voice_divisor = divisor;
    if (divisor) {
        T_CONTROL = 0x36; /* counter 0, both bytes, mode 3 */
        T_COUNT0 = (uint8_t)divisor;
        T_COUNT0 = (uint8_t)(divisor >> 8);
    } else {
        T_CONTROL = 0x30;
    }
}

void mx2_timer_init(void) {
    T_CONTROL = 0x74; /* counter 1, both bytes, mode 2: a pulse every 250 clocks */
    *(volatile uint8_t *)0xFFEDu = 250;
    *(volatile uint8_t *)0xFFEDu = 0;
    restart_counter2();
    voice_divisor = 1;
    voice(0);
}

static uint16_t rnd_state = 0x5B2D;

static uint8_t rnd(void) {
    uint16_t x = rnd_state;
    x ^= (uint16_t)(x << 7);
    x ^= (uint16_t)(x >> 9);
    x ^= (uint16_t)(x << 8);
    rnd_state = x;
    return (uint8_t)x;
}

/* ------------------------------------------------------------------------- */
/* The effects                                                               */
/* ------------------------------------------------------------------------- */

/* The same as sound.c's, in the same order of what matters; their pitches are the beeper's
 * periods, each 30 T-states a swing -- a divisor of 30 times the period -- and their lengths in
 * units. Noise is a divisor chosen at random every other unit. */
enum { FX_NONE, FX_AMOEBA, FX_STEP, FX_DIAMOND, FX_BOULDER, FX_MAGIC, FX_COLLECT, FX_TIME,
       FX_BONUS, FX_EXIT, FX_EXPLODE };

static uint8_t fx, fx_tick, fx_pitch;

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

/* Noise about `base`: a new divisor at random, up to four or five times it, every other unit. */
static uint16_t noise(uint16_t base, uint16_t t) {
    static uint16_t at = 0xFFFF, divisor;
    if ((t >> 1) != at) {
        at = t >> 1;
        divisor = (uint16_t)(base + (uint16_t)rnd() * (base >> 6));
    }
    return divisor;
}

/* What the effect sounds `t` units into tick `k` of it: a divisor, or 0. */
static uint16_t effect_at(uint16_t t) {
    uint8_t k = fx_tick;
    switch (fx) {
        case FX_EXPLODE: {
            /* A roar, lower and shorter each tick. */
            static const uint16_t length[4] = {240, 200, 144, 96};
            static const uint16_t base[4] = {90, 150, 270, 480};
            return t < length[k] ? noise(base[k], t) : 0;
        }
        case FX_EXIT: {
            /* E, G, A, C, one a tick, each ringing on while the game works. */
            static const uint16_t note[4] = {3030, 2550, 2280, 1920};
            return note[k];
        }
        case FX_BONUS: return t < 32 ? (uint16_t)(30u * (24u + fx_pitch)) : 0;
        case FX_TIME: return t < 64 ? 1200 : 0;
        case FX_COLLECT: return t < 20 ? 600 : t < 40 ? 420 : t < 68 ? 300 : 0;
        case FX_MAGIC: return t < 36 ? (uint16_t)(30u * (6u + fx_pitch)) : 0;
        case FX_BOULDER: return t < 64 ? noise(780, t) : 0;
        case FX_DIAMOND: return t < 20 ? (uint16_t)(30u * (10u + fx_pitch)) : 0;
        case FX_STEP: return t < 4 ? noise(120, t) : 0;
        case FX_AMOEBA: return t < 10 ? (uint16_t)(30u * (180u + fx_pitch * 4u)) : 0;
        default: return 0;
    }
}

/* How many ticks each lasts. */
static uint8_t effect_ticks(uint8_t e) { return e == FX_EXPLODE || e == FX_EXIT ? 4 : 1; }

static uint16_t deadline;

/* The end of a tick: the effect its events call for started, and played until the tick's moment
 * has come. */
void mx2_tick(uint16_t events) {
    uint8_t e = effect_of(events);
    if (e != FX_NONE && e >= fx) {
        fx = e;
        fx_tick = 0;
        fx_pitch = rnd() & 7;
    }
    uint16_t start = now();
    /* A tick far behind -- the first, after a cave was drawn -- starts the count again. */
    if ((int16_t)(start - deadline) > UNITS_PER_TICK) deadline = start;
    deadline += UNITS_PER_TICK;
    for (;;) {
        uint16_t t = now();
        if ((int16_t)(t - deadline) >= 0) break;
        voice(fx ? effect_at((uint16_t)(t - start)) : 0);
    }
    if (fx && ++fx_tick >= effect_ticks(fx)) {
        fx = FX_NONE;
        voice(0);
    }
}

/* ------------------------------------------------------------------------- */
/* The title's tune                                                          */
/* ------------------------------------------------------------------------- */

/* The divisors of the notes, 2 MHz / Hz. */
enum { A4 = 4545, B4 = 4050, C5 = 3822, D5 = 3405, E5 = 3034, F5 = 2863, G5 = 2551, A5 = 2273,
       B5 = 2025, C6 = 1911, REST = 0 };

/* The same tune as sound.c's: a note and its length in eighths. */
static const struct { uint16_t note; uint8_t len; } tune[] = {
    {A4, 1}, {E5, 1}, {A5, 1}, {G5, 1}, {E5, 1}, {C5, 1}, {D5, 1}, {E5, 1},
    {A4, 1}, {E5, 1}, {A5, 1}, {B5, 1}, {C6, 2}, {B5, 1}, {A5, 1},
    {F5, 1}, {A5, 1}, {C6, 1}, {A5, 1}, {G5, 1}, {E5, 1}, {C5, 1}, {D5, 1},
    {E5, 1}, {D5, 1}, {C5, 1}, {B4, 1}, {A4, 3}, {REST, 1},
    {C5, 1}, {E5, 1}, {G5, 1}, {C6, 1}, {B5, 1}, {G5, 1}, {E5, 1}, {G5, 1},
    {A5, 1}, {F5, 1}, {D5, 1}, {F5, 1}, {E5, 2}, {REST, 2},
};

enum { EIGHTH = 1200 }; /* 150 ms */

static bool key_down(void) {
    for (int row = 0; row < 6; row++)
        if (sp_kbd_row(row)) return true;
    return false;
}

/* Waits until `until` on the clock; true if a key is pressed meanwhile. */
static bool wait_until(uint16_t until) {
    while ((int16_t)(now() - until) < 0)
        if (key_down()) return true;
    return false;
}

bool mx2_music_title(void (*between)(void), uint8_t times) {
    fx = FX_NONE;
    uint16_t t = now();
    for (uint8_t pass = 0; !times || pass < times; pass++) {
        for (unsigned k = 0; k < sizeof tune / sizeof tune[0]; k++) {
            uint16_t len = (uint16_t)(tune[k].len * EIGHTH);
            /* The note sounds by itself, so the letters sparkle while it does; its last eighth of
             * an eighth is silence, so that two of the same do not run together. */
            voice(tune[k].note);
            if (between) between();
            if (wait_until((uint16_t)(t + len - EIGHTH / 8))) {
                voice(0);
                return true;
            }
            voice(0);
            t += len;
            if (wait_until(t)) return true;
        }
    }
    return false;
}

#endif
