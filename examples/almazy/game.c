/* game.c -- what happens in a cave, one tick at a time.
 *
 * The cave is scanned once a tick, top row first, left to right, and every cell that can do
 * something does it: boulders and diamonds fall and roll, the player digs, fireflies and
 * butterflies follow the walls, the amoeba grows, explosions burn out. That order is the
 * original's, and it is what gives the game its feel: a boulder falls one cell a tick, and two
 * boulders stacked fall together because the lower one has moved before the upper is looked at.
 *
 * An object that moves down or right lands in a cell the scan has not reached, and must not be
 * moved again when it gets there. Every cell written this tick is therefore marked with the
 * tick's parity in bit 7, and the scan passes over a cell that already carries it. The parity
 * alternates, so the marks never have to be cleared -- but for the same reason every object the
 * scan deals with is marked, moved or not: one left with last tick's mark would be taken for
 * one moved this tick, two ticks from now.
 *
 * Most of a cave does nothing most of the time, and on this machine even looking at it costs:
 * a boulder lying on dirt was a call and a dozen instructions every tick, two hundred of them a
 * tick's whole budget. So bit 6 says whether a cell is awake. A boulder or diamond that finds
 * nothing to do goes to sleep; it is woken by what could change that -- the cell under it or
 * beside it emptied, or something round arriving under it. Creatures, falling things, the player
 * and the rest are always awake. The scan's test is then one XOR and one comparison per cell.
 *
 * Every cell written goes on the dirty list, and the screen is redrawn from that (tiles.c).
 */
#include "boulder.h"

uint8_t cave[2 * CAVE_CELLS];
Game game;
uint16_t dirty[DIRTY_MAX];
uint16_t num_dirty;

static uint8_t parity; /* SCANNED or 0: the mark of this tick */

/* ------------------------------------------------------------------------- */
/* What each kind of cell is                                                 */
/* ------------------------------------------------------------------------- */

enum {
    P_ACTIVE = 1,   /* the scan has something to do with it */
    P_ROUND = 2,    /* boulders and diamonds roll off it */
    P_STURDY = 4,   /* an explosion leaves it */
    P_EDIBLE = 8,   /* an amoeba grows into it, a creature is stopped by it only if not */
};

static const uint8_t props[T_COUNT] = {
    [T_SPACE] = P_EDIBLE,
    [T_DIRT] = P_EDIBLE,
    [T_BRICK] = P_ROUND,
    [T_STEEL] = P_STURDY,
    [T_MAGIC] = 0,
    [T_BOULDER] = P_ACTIVE | P_ROUND,
    [T_BOULDER_F] = P_ACTIVE,
    [T_DIAMOND] = P_ACTIVE | P_ROUND,
    [T_DIAMOND_F] = P_ACTIVE,
    [T_PLAYER] = P_ACTIVE,
    [T_EXIT] = P_STURDY,
    [T_EXIT_OPEN] = P_STURDY,
    [T_AMOEBA] = P_ACTIVE,
    [T_INBOX] = P_ACTIVE | P_STURDY,
    [T_FIREFLY] = P_ACTIVE, P_ACTIVE, P_ACTIVE, P_ACTIVE,
    [T_BUTTERFLY] = P_ACTIVE, P_ACTIVE, P_ACTIVE, P_ACTIVE,
    [T_EXPLODE] = P_ACTIVE, P_ACTIVE, P_ACTIVE, P_ACTIVE, P_ACTIVE,
    [T_EXPLODE_D] = P_ACTIVE, P_ACTIVE, P_ACTIVE, P_ACTIVE, P_ACTIVE,
    [T_BIRTH] = P_ACTIVE, P_ACTIVE, P_ACTIVE,
};

/* The four directions, clockwise: left, up, right, down. A creature turning left goes one
 * back, turning right one on. */
static const int8_t step_of[4] = {-1, -CAVE_W, 1, CAVE_W};

/* How many ticks make a second: the loop's budget is an eighth of a second (main.c). */
enum { TICKS_PER_SECOND = 8 };

/* ------------------------------------------------------------------------- */
/* Small pieces                                                              */
/* ------------------------------------------------------------------------- */

static uint16_t seed = 0x3A5Fu;

/* A byte from a 16-bit xorshift: the amoeba's growth, and whether a push succeeds. */
static uint8_t rnd(void) {
    uint16_t x = seed;
    x ^= (uint16_t)(x << 7);
    x ^= (uint16_t)(x >> 9);
    x ^= (uint16_t)(x << 8);
    seed = x;
    return (uint8_t)x;
}

static uint8_t type_at(uint16_t i) { return cave[i] & TYPE_MASK; }

/* Whether a kind of cell is awake when it is written: everything the scan deals with but a
 * boulder or diamond lying still, which sleeps until woken. */
static const uint8_t awake_of[T_COUNT] = {
    [T_BOULDER_F] = AWAKE,
    [T_DIAMOND_F] = AWAKE,
    [T_PLAYER] = AWAKE,
    [T_AMOEBA] = AWAKE,
    [T_INBOX] = AWAKE,
    [T_FIREFLY] = AWAKE, AWAKE, AWAKE, AWAKE,
    [T_BUTTERFLY] = AWAKE, AWAKE, AWAKE, AWAKE,
    [T_EXPLODE] = AWAKE, AWAKE, AWAKE, AWAKE, AWAKE,
    [T_EXPLODE_D] = AWAKE, AWAKE, AWAKE, AWAKE, AWAKE,
    [T_BIRTH] = AWAKE, AWAKE, AWAKE,
};

static void mark_dirty(uint16_t i) {
    if (num_dirty < DIRTY_MAX) dirty[num_dirty] = i;
    if (num_dirty <= DIRTY_MAX) num_dirty++;
}

/* A boulder or diamond lying still, woken: looked at again from the next tick on. */
static void wake(uint16_t j) {
    uint8_t t = type_at(j);
    if (t == T_BOULDER || t == T_DIAMOND) cave[j] = (uint8_t)(t | parity | AWAKE);
}

/* A cell written this tick: marked, so that the scan passes over it if it comes later; awake or
 * asleep as its kind is; on the dirty list; and what it may set moving, woken. A cell emptied
 * may let what is above it fall, or what is above and beside it roll; something round arriving
 * may let what is above it roll off. */
static void put(uint16_t i, uint8_t t) {
    cave[i] = (uint8_t)(t | parity | awake_of[t]);
    mark_dirty(i);
    if (t == T_SPACE) {
        wake((uint16_t)(i - CAVE_W));
        wake((uint16_t)(i - CAVE_W - 1));
        wake((uint16_t)(i - CAVE_W + 1));
        wake((uint16_t)(i - 1));
        wake((uint16_t)(i + 1));
    } else if (props[t] & P_ROUND) {
        wake((uint16_t)(i - CAVE_W));
    }
}

static void move(uint16_t from, uint16_t to, uint8_t t) {
    put(from, T_SPACE);
    put(to, t);
}

/* Everything in the three by three around `at` burns, but steel and the exit; what is left is
 * space, or diamonds for a butterfly. */
static void explode(uint16_t at, bool diamonds) {
    uint8_t stage = diamonds ? T_EXPLODE_D : T_EXPLODE;
    uint16_t row = (uint16_t)(at - CAVE_W - 1);
    for (uint8_t y = 0; y < 3; y++, row += CAVE_W)
        for (uint8_t x = 0; x < 3; x++) {
            uint16_t i = (uint16_t)(row + x);
            uint8_t t = type_at(i);
            if (props[t] & P_STURDY) continue;
            if (t == T_PLAYER) game.state = S_DEAD;
            put(i, stage);
        }
    game.events |= EV_EXPLODE;
}

/* ------------------------------------------------------------------------- */
/* Boulders and diamonds                                                     */
/* ------------------------------------------------------------------------- */

/* Off something round: to the left if both the cell there and the one under it are empty,
 * otherwise to the right; falling from then on. */
static bool roll(uint16_t i, uint8_t falling) {
    if (type_at(i - 1) == T_SPACE && type_at(i - 1 + CAVE_W) == T_SPACE) {
        move(i, i - 1, falling);
        return true;
    }
    if (type_at(i + 1) == T_SPACE && type_at(i + 1 + CAVE_W) == T_SPACE) {
        move(i, i + 1, falling);
        return true;
    }
    return false;
}

/* One that is lying still: it falls if there is nothing under it, and rolls off round things. */
static void lying(uint16_t i, uint8_t still, uint8_t falling) {
    uint16_t below = (uint16_t)(i + CAVE_W);
    uint8_t b = type_at(below);
    if (b == T_SPACE) {
        move(i, below, falling);
    } else if (props[b] & P_ROUND) {
        if (!roll(i, falling)) put(i, still);
    } else {
        put(i, still);
    }
}

/* The magic wall: what falls onto it comes out below as the other thing, while the wall runs --
 * it starts on the first hit and stops after the cave's time for it; after that it is a wall. */
static bool through_magic(uint16_t i, uint8_t t) {
    if (game.magic_done) return false;
    if (!game.magic_on) {
        game.magic_on = true;
        game.magic_left = game.def->magic_time;
    }
    uint16_t out = (uint16_t)(i + 2 * CAVE_W);
    put(i, T_SPACE);
    if (type_at(out) == T_SPACE) put(out, t == T_BOULDER_F ? T_DIAMOND_F : T_BOULDER_F);
    game.events |= EV_MAGIC;
    return true;
}

/* One that is falling: on down through space, into the magic wall, onto the player or a creature
 * -- which explodes -- or it lands, and rolls on if what it landed on is round. */
static void falling(uint16_t i, uint8_t still, uint8_t falling_type) {
    uint16_t below = (uint16_t)(i + CAVE_W);
    uint8_t b = type_at(below);
    switch (b) {
        case T_SPACE: move(i, below, falling_type); return;
        case T_MAGIC:
            if (through_magic(i, falling_type)) return;
            break;
        case T_PLAYER: explode(below, false); return;
        case T_FIREFLY:
        case T_FIREFLY + 1:
        case T_FIREFLY + 2:
        case T_FIREFLY + 3: explode(below, false); return;
        case T_BUTTERFLY:
        case T_BUTTERFLY + 1:
        case T_BUTTERFLY + 2:
        case T_BUTTERFLY + 3: explode(below, true); return;
        default: break;
    }
    if ((props[b] & P_ROUND) && roll(i, falling_type)) return;
    put(i, still);
    game.events |= still == T_BOULDER ? EV_BOULDER : EV_DIAMOND;
}

/* ------------------------------------------------------------------------- */
/* The player                                                                */
/* ------------------------------------------------------------------------- */

static uint16_t exit_at;

/* How long the exit flashes once it opens, before it stays open: three seconds. */
enum { EXIT_FLASH_TICKS = 3 * TICKS_PER_SECOND };

static void collect(void) {
    game.collected++;
    game.score += game.collected > game.def->needed ? game.def->extra : game.def->value;
    game.events |= EV_COLLECT;
    if (game.collected == game.def->needed && exit_at) {
        put(exit_at, T_EXIT_OPEN);
        game.exit_flash = EXIT_FLASH_TICKS;
        game.events |= EV_EXIT_OPEN;
    }
}

/* A boulder at `to`, beside the player, moves sideways into space, and not at the first shove: the
 * player leans on it for a while, as in the original. */
static bool shoved(uint16_t to, uint8_t dir) {
    if ((dir == 0 || dir == 2) && type_at(to + step_of[dir]) == T_SPACE) {
        if (++game.push_wait >= 2 && (rnd() & 3) == 0) {
            game.push_wait = 0;
            put((uint16_t)(to + step_of[dir]), T_BOULDER);
            game.events |= EV_BOULDER;
            return true;
        }
    }
    return false;
}

static void player(uint16_t i, uint8_t keys) {
    uint8_t dir;
    if (keys & K_LEFT) dir = 0;
    else if (keys & K_UP) dir = 1;
    else if (keys & K_RIGHT) dir = 2;
    else if (keys & K_DOWN) dir = 3;
    else {
        put(i, T_PLAYER);
        game.player_dir = 0;
        game.push_wait = 0;
        return;
    }
    if (dir == 0) game.player_dir = K_LEFT;
    if (dir == 2) game.player_dir = K_RIGHT;

    uint16_t to = (uint16_t)(i + step_of[dir]);
    uint8_t t = type_at(to);

    if (keys & K_SNAP) {
        /* Reaching out without stepping: dirt goes, a diamond is taken, a boulder is pushed. */
        if (t == T_DIRT) put(to, T_SPACE);
        else if (t == T_DIAMOND) {
            put(to, T_SPACE);
            collect();
        } else if (t == T_BOULDER && shoved(to, dir))
            put(to, T_SPACE);
        put(i, T_PLAYER);
        return;
    }

    switch (t) {
        case T_SPACE:
        case T_DIRT:
            move(i, to, T_PLAYER);
            game.player_at = to;
            game.events |= EV_STEP;
            return;
        case T_DIAMOND:
            collect();
            move(i, to, T_PLAYER);
            game.player_at = to;
            return;
        case T_EXIT_OPEN:
            put(i, T_SPACE);
            game.state = S_EXITED;
            game.state_ticks = 0;
            return;
        case T_BOULDER:
            if (shoved(to, dir)) {
                move(i, to, T_PLAYER);
                game.player_at = to;
                return;
            }
            break;
        default: break;
    }
    put(i, T_PLAYER);
}

/* ------------------------------------------------------------------------- */
/* Fireflies and butterflies                                                 */
/* ------------------------------------------------------------------------- */

/* A firefly keeps a wall on its left: it turns left where it can, goes on where it cannot, and
 * turns right where it can do neither. A butterfly is the same with the sides swapped. Either
 * explodes when it touches the player or the amoeba -- a firefly to space, a butterfly to
 * diamonds. */
/* Where the creature the scan is dealing with was left: for the demonstration's player, which
 * keeps away from them. */
static void left_at(uint16_t i) {
    uint8_t k = (uint8_t)(game.creatures - 1);
    if (k < MAX_CREATURES) game.creature_at[k] = i;
}

static void creature(uint16_t i, uint8_t base, uint8_t dir, bool butterfly) {
    for (uint8_t d = 0; d < 4; d++) {
        uint8_t n = type_at((uint16_t)(i + step_of[d]));
        if (n == T_PLAYER || n == T_AMOEBA) {
            explode(i, butterfly);
            return;
        }
    }
    uint8_t turn = butterfly ? (uint8_t)((dir + 1) & 3) : (uint8_t)((dir + 3) & 3);
    uint8_t other = butterfly ? (uint8_t)((dir + 3) & 3) : (uint8_t)((dir + 1) & 3);
    uint16_t to = (uint16_t)(i + step_of[turn]);
    if (type_at(to) == T_SPACE) {
        move(i, to, (uint8_t)(base + turn));
        left_at(to);
        return;
    }
    to = (uint16_t)(i + step_of[dir]);
    if (type_at(to) == T_SPACE) {
        move(i, to, (uint8_t)(base + dir));
        left_at(to);
        return;
    }
    put(i, (uint8_t)(base + other));
    left_at(i);
}

/* ------------------------------------------------------------------------- */
/* The amoeba                                                                */
/* ------------------------------------------------------------------------- */

static uint16_t amoeba_seen;
static bool amoeba_room;
static uint8_t amoeba_slow_left; /* seconds of slow growth still to come */

/* It grows, one cell at a time, into space and dirt, slowly at first. Shut in, it turns into
 * diamonds; grown too big, into boulders. What it did as a whole is known only at the end of the
 * scan, so the turning happens the tick after. */
static void amoeba(uint16_t i) {
    if (game.amoeba_trapped) {
        put(i, T_DIAMOND);
        return;
    }
    if (game.amoeba_count >= 200) {
        put(i, T_BOULDER);
        return;
    }
    amoeba_seen++;
    put(i, T_AMOEBA);
    bool room = false;
    for (uint8_t d = 0; d < 4 && !room; d++)
        if (props[type_at((uint16_t)(i + step_of[d]))] & P_EDIBLE) room = true;
    if (!room) return;
    amoeba_room = true;
    uint8_t chance = amoeba_slow_left ? 4 : 24; /* out of 256, per cell, per tick */
    if (rnd() >= chance) return;
    uint16_t to = (uint16_t)(i + step_of[rnd() & 3]);
    if (props[type_at(to)] & P_EDIBLE) {
        put(to, T_AMOEBA);
        game.events |= EV_AMOEBA;
    }
}

/* ------------------------------------------------------------------------- */
/* The tick                                                                  */
/* ------------------------------------------------------------------------- */


void game_start_cave(const CaveDef *def) {
    cave_build(def);
    game.def = def;
    game.state = S_START;
    game.state_ticks = 0;
    game.collected = 0;
    game.time = def->time;
    game.ticks = 0;
    game.player_dir = 0;
    game.magic_on = game.magic_done = false;
    game.magic_left = 0;
    game.amoeba_count = 0;
    game.amoeba_trapped = false;
    game.push_wait = 0;
    game.exit_flash = 0;
    game.player_at = 0;
    amoeba_slow_left = def->amoeba_slow;
    exit_at = 0;
    /* Everything that can move is awake to begin with, the boulders and diamonds too: each is
     * looked at once, and those with nothing to do go to sleep. */
    for (uint16_t i = 0; i < CAVE_CELLS; i++) {
        uint8_t t = type_at(i);
        if (t == T_EXIT) exit_at = i;
        if (t == T_INBOX) game.player_at = i;
        cave[i] = (uint8_t)(t | ((props[t] & P_ACTIVE) ? AWAKE : 0));
    }
    num_dirty = 0;
    parity = 0;
}

/* Once a second: the cave's clock, the magic wall's, the amoeba's. */
static void second(void) {
    if (game.state == S_PLAY && game.time) {
        game.time--;
        if (game.time == 0) {
            if (type_at(game.player_at) == T_PLAYER) explode(game.player_at, false);
            game.state = S_OUT_OF_TIME;
        }
    }
    if (game.magic_on && game.magic_left && --game.magic_left == 0) {
        game.magic_on = false;
        game.magic_done = true;
    }
    if (amoeba_slow_left) amoeba_slow_left--;
}

static uint8_t tick_keys;

/* One cell that has something to do. Apart from the scan, and never inlined into it: the scan
 * passes over some 850 cells a tick that do nothing, and it is fast only if all it holds is its
 * pointer -- everything this needs would push that into memory for every cell. */
__attribute__((noinline)) static void act(uint8_t *p) {
    uint16_t i = (uint16_t)(p - cave);
    uint8_t t = *p & TYPE_MASK;
    game.active++;
    switch (t) {
        case T_BOULDER: lying(i, T_BOULDER, T_BOULDER_F); break;
        case T_DIAMOND: lying(i, T_DIAMOND, T_DIAMOND_F); break;
        case T_BOULDER_F: falling(i, T_BOULDER, T_BOULDER_F); break;
        case T_DIAMOND_F: falling(i, T_DIAMOND, T_DIAMOND_F); break;
        case T_PLAYER:
            game.player_at = i;
            if (game.state == S_PLAY) player(i, tick_keys);
            else put(i, T_PLAYER);
            break;
        case T_AMOEBA: amoeba(i); break;
        case T_INBOX:
            /* The player appears when the flashing is over. */
            put(i, game.state_ticks >= 2 * TICKS_PER_SECOND ? T_BIRTH : T_INBOX);
            break;
        case T_BIRTH + 2:
            put(i, T_PLAYER);
            game.player_at = i;
            game.state = S_PLAY;
            break;
        case T_EXPLODE + 4: put(i, T_SPACE); break;
        case T_EXPLODE_D + 4: put(i, T_DIAMOND); break;
        default:
            if (t >= T_FIREFLY && t < T_BUTTERFLY + 4) game.creatures++;
            if (t >= T_FIREFLY && t < T_FIREFLY + 4) {
                creature(i, T_FIREFLY, (uint8_t)(t - T_FIREFLY), false);
            } else if (t >= T_BUTTERFLY && t < T_BUTTERFLY + 4) {
                creature(i, T_BUTTERFLY, (uint8_t)(t - T_BUTTERFLY), true);
            } else {
                /* An explosion or a birth, one stage on. */
                put(i, (uint8_t)(t + 1));
            }
            break;
    }
}

void game_tick(uint8_t keys) {
    parity ^= SCANNED;
    tick_keys = keys;
    game.events = 0;
    game.active = 0;
    game.creatures = 0;
    amoeba_seen = 0;
    amoeba_room = false;
    uint8_t in_state = (uint8_t)game.state;

    if (keys & K_GIVEUP && game.state == S_PLAY && type_at(game.player_at) == T_PLAYER)
        explode(game.player_at, false);

    /* The top and bottom rows are steel and never looked at. A cell has something to do when it
     * is awake and not yet marked with this tick's parity: bits 6 and 7 both set once the parity
     * is taken away. */
    uint8_t *end = cave + CAVE_CELLS - CAVE_W;
    uint8_t par = parity;
    for (uint8_t *p = cave + CAVE_W; p != end; p++) {
        if ((uint8_t)(*p ^ par) >= (AWAKE | SCANNED)) act(p);
#ifdef CLOCK_POLL
        /* A clock that must be read often -- the Апогей's counter goes round every 37 ms, the
         * Радио-86РК's frames are 20 (boulder.h): read as the scan goes. */
        if (!((uint8_t)(uintptr_t)p & 63)) CLOCK_POLL();
#endif
    }
    /* The exit, just opened, flashes, and nothing else redraws it; the last time, open. */
    if (game.exit_flash) {
        game.exit_flash--;
        mark_dirty(exit_at);
    }

    game.amoeba_trapped = amoeba_seen && !amoeba_room;
    game.amoeba_count = amoeba_seen;

    if ((uint8_t)game.state != in_state) game.state_ticks = 0;
    else if (game.state_ticks < 255) game.state_ticks++;
    if (++game.ticks == TICKS_PER_SECOND) {
        game.ticks = 0;
        second();
    }
}
