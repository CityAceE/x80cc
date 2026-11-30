/* sound.c -- the beeper, in what is left of each tick.
 *
 * With no timer and no interrupt, sound and time are one thing: the tick's work is added up in
 * T-states (main.c), and what is left of its budget is spent here -- on the effect the tick's
 * events started, and on silence for the rest. Every piece of sound is a call to beeper.asm whose
 * length is known exactly, so the tick is as long as its budget whether it made a noise or not.
 *
 * An effect may run over several ticks (an explosion dies down over four, the exit's chime rises
 * over four); a new event interrupts it only if it matters more.
 */
#include "boulder.h"

/* What the code here costs besides the loops of beeper.asm, as measured: a call of
 * tone or noise, with its division; a turn of silence's loop; the rest of a call of sound_pad --
 * choosing the effect, and the last of the silence. */
enum { CALL_COST = 2650, TURN_COST = 445, PAD_COST = 1700 };

static uint32_t left; /* T-states still to spend in this tick */

/* A tone of `period` (30 * period T-states a swing) for about `t` T-states, or less if the tick
 * has less left. */
static void tone(uint8_t period, uint16_t t) {
    period = PITCH(period); /* the Lviv's T-states are slower: boulder.h */
    uint16_t per = (uint16_t)(30u * period);
    if (left < (uint32_t)per + CALL_COST) return;
    if ((uint32_t)t + CALL_COST > left) t = (uint16_t)(left - CALL_COST);
    uint16_t swings = t / per;
    if (!swings) return;
    bp_tone(period, (uint16_t)(swings - 1));
    /* No more than t: sixteen bits. */
    left -= (uint16_t)(swings * per) + (uint32_t)CALL_COST;
}

/* Noise: each step 84 + 15 * period T-states, the speaker following a random bit. */
static void noise(uint8_t period, uint16_t t) {
    uint16_t per = (uint16_t)(84u + 15u * period);
    if (left < (uint32_t)per + CALL_COST) return;
    if ((uint32_t)t + CALL_COST > left) t = (uint16_t)(left - CALL_COST);
    uint16_t steps = t / per;
    if (!steps) return;
    bp_noise(period, steps);
    left -= (uint16_t)(steps * per) + (uint32_t)CALL_COST;
}

/* The rest of the tick, in silence: whole pieces of 60 000 T-states first, so that what is left
 * fits the sixteen bits of bp_spend. */
static void silence(void) {
    while (left >= 60000u + TURN_COST) {
        bp_spend(60000u - 47);
        left -= 60000u + TURN_COST;
    }
    uint16_t rest = (uint16_t)left;
    if (rest >= 47) bp_spend((uint16_t)(rest - 47));
    left = 0;
}

#ifdef SPECIALIST
/* On the MX2 in its own mode the PPI is at 0xFFE0: its control register, which the routines of
 * beeper.asm load into HL, is written into the two instructions that load it. */
extern uint8_t bp_ppi_tone[], bp_ppi_noise[];

void sound_on_mx2(void) {
    bp_ppi_tone[1] = 0xE3;
    bp_ppi_noise[1] = 0xE3;
    mx2_timer_init();
}
#endif

/* ------------------------------------------------------------------------- */
/* The effects                                                               */
/* ------------------------------------------------------------------------- */

/* In order of how much they matter: an effect is interrupted only by one above it. */
enum { FX_NONE, FX_AMOEBA, FX_STEP, FX_DIAMOND, FX_BOULDER, FX_MAGIC, FX_COLLECT, FX_TIME,
       FX_BONUS, FX_EXIT, FX_EXPLODE };

static uint8_t fx, fx_tick;
static uint8_t wobble = 0x5B;

static uint8_t next_wobble(void) {
    wobble = (uint8_t)(wobble * 5 + 1);
    return wobble;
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

void sound_pad(uint32_t tstates, uint16_t events) {
    left = tstates > PAD_COST ? tstates - PAD_COST : 0;
    uint8_t e = effect_of(events);
    if (e != FX_NONE && e >= fx) {
        fx = e;
        fx_tick = 0;
    }
    switch (fx) {
        case FX_EXPLODE: {
            /* A roar, lower and quieter each tick. */
            static const uint8_t period[4] = {1, 3, 7, 14};
            static const uint16_t length[4] = {60000u, 50000u, 36000u, 24000u};
            noise(period[fx_tick], length[fx_tick]);
            if (++fx_tick == 4) fx = FX_NONE;
            break;
        }
        case FX_EXIT: {
            /* The exit opens: E, G, A, C, one a tick. */
            static const uint8_t note[4] = {101, 85, 76, 64};
            tone(note[fx_tick], 30000u);
            if (++fx_tick == 4) fx = FX_NONE;
            break;
        }
        case FX_BONUS:
            tone((uint8_t)(24 + (next_wobble() & 7)), 8000u);
            fx = FX_NONE;
            break;
        case FX_TIME:
            tone(40, 16000u);
            fx = FX_NONE;
            break;
        case FX_COLLECT:
            tone(20, 5000u);
            tone(14, 5000u);
            tone(10, 7000u);
            fx = FX_NONE;
            break;
        case FX_MAGIC:
            tone((uint8_t)(6 + (next_wobble() & 7)), 9000u);
            fx = FX_NONE;
            break;
        case FX_BOULDER:
            noise(26, 16000u);
            fx = FX_NONE;
            break;
        case FX_DIAMOND:
            tone((uint8_t)(10 + (next_wobble() & 7)), 5000u);
            fx = FX_NONE;
            break;
        case FX_STEP:
            noise(2, 900u);
            fx = FX_NONE;
            break;
        case FX_AMOEBA:
            tone((uint8_t)(180 + (next_wobble() & 31)), 2500u);
            fx = FX_NONE;
            break;
        default: break;
    }
    silence();
}

/* ------------------------------------------------------------------------- */
/* The title's tune                                                          */
/* ------------------------------------------------------------------------- */

/* Periods of the notes: 30 * period T-states a swing at 2 MHz, so period = 66 667 / Hz. */
enum { A4 = 152, B4 = 135, C5 = 127, D5 = 114, E5 = 101, F5 = 96, G5 = 85, A5 = 76, B5 = 67,
       C6 = 64, REST = 0 };

/* A tune of this game's own, in A minor: pairs of a note and its length in eighths. */
static const uint8_t tune[] = {
    A4, 1, E5, 1, A5, 1, G5, 1, E5, 1, C5, 1, D5, 1, E5, 1,
    A4, 1, E5, 1, A5, 1, B5, 1, C6, 2, B5, 1, A5, 1,
    F5, 1, A5, 1, C6, 1, A5, 1, G5, 1, E5, 1, C5, 1, D5, 1,
    E5, 1, D5, 1, C5, 1, B4, 1, A4, 3, REST, 1,
    C5, 1, E5, 1, G5, 1, C6, 1, B5, 1, G5, 1, E5, 1, G5, 1,
    A5, 1, F5, 1, D5, 1, F5, 1, E5, 2, REST, 2,
};

static bool key_down(void) {
#ifdef LVIV
    for (uint8_t row = 0; row < 8; row++)
        if (lv_kbd_row(row)) return true;
    for (uint8_t row = 0; row < 4; row++)
        if (lv_kbd_func(row)) return true;
#else
    for (int row = 0; row < 6; row++)
        if (sp_kbd_row(row)) return true;
#endif
    return false;
}

bool music_title(void (*between)(void), uint8_t times) {
#ifdef SPECIALIST
    if (colour_scheme == SCHEME_16) return mx2_music_title(between, times);
#endif
    for (uint8_t pass = 0; !times || pass < times; pass++) {
        for (unsigned k = 0; k < sizeof tune; k += 2) {
            /* The swings counted from the note's period, played at PITCH of it: on the Lviv both
             * are its slower T-states, and the note is as long. */
            uint8_t n = tune[k], len = tune[k + 1], p = PITCH(n);
            /* An eighth is 150 ms: 300 000 T-states, 10 000 / period swings. The note is cut
             * short by a little, so that two of the same do not run together. */
            /* In quarters, with a look at the keyboard between them: a key pressed and let go
             * in the middle of a note is still seen. */
            for (uint8_t q = 0; q < 4; q++) {
                if (n == REST) {
                    bp_wait((uint16_t)(TSCALE(len * 1875u) - 1));
                } else {
                    uint16_t swings = (uint16_t)(2500u / n * len);
                    if (q < 3) {
                        bp_tone(p, (uint16_t)(swings - 1));
                    } else {
                        bp_tone(p, (uint16_t)(swings - swings / 2 - 1));
                        bp_wait((uint16_t)((uint32_t)(swings / 2) * 30u * p / 40u));
                    }
                }
                if (key_down()) return true;
            }
            if (between) between();
        }
    }
    return false;
}
