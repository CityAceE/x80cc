/* bot.c -- the player of the demonstration.
 *
 * It looks for the nearest diamond by a breadth-first search over the cave -- or, with enough
 * diamonds, for the open exit -- and walks the way it found, a cell a tick, searching again when
 * the way is used up or something has come to stand in it. What it will not do is what kills in
 * this game: step under something that is falling, come within two cells of a firefly or a
 * butterfly, which move a cell a tick, or go down out of a cell with a boulder or a diamond resting
 * on it and stop there, under what then follows it down -- that it does only to step aside at
 * once. A boulder with space behind it it pushes aside, leaning on it until it gives.
 *
 * A search over the whole cave is over a million T-states, four ticks' worth; so a search is done a
 * piece a tick, at most BOT_CELLS cells, the player standing still meanwhile, and the game's clock
 * keeps its pace. bot_keys says what the tick's piece cost, for the tick's budget (main.c).
 *
 * The search is written for the machine: what can be stood on and what is falling are looked up
 * in a table on a page of its own, one load from the raw byte of a cell; a cell is marked with the
 * number of the search that reached it, so that nothing is cleared between searches; and the
 * neighbours of a cell are dealt with in a function of their own, so that the loop around it keeps
 * what it holds in registers.
 */
#include "boulder.h"

enum { BOT_CELLS = 40 }; /* cells a tick: 40 * BOT_CELL_COST, under half a tick */

/* For each cell the direction it was reached by and the number of the search that reached it; the
 * queue of cells still to look at. */
static uint8_t came_from[CAVE_CELLS];
static uint8_t seen[CAVE_CELLS];
static uint16_t queue[CAVE_CELLS];
static uint8_t search_no;
static uint16_t head, tail;
static uint16_t from; /* where the search started */
static uint8_t goal;
static bool searching;

/* By the raw byte of a cell: whether the player can walk in, whether it is something falling,
 * something resting that would follow the player down, a boulder to push. */
enum { W_WALK = 1, W_FALLING = 2, W_RESTING = 4, W_BOULDER = 8 };
_Alignas(256) static uint8_t what[256];

/* The way found, as directions (0 left, 1 up, 2 right, 3 down), and how far along it we are. In
 * the search a cell may also have been reached by two steps at once, down and aside: 4 down and
 * left, 5 down and right. */
static uint8_t way[CAVE_CELLS];
static uint16_t way_len, way_at;
static uint16_t expect; /* where the last step should have taken the player */
static uint8_t pushing; /* ticks leant on a boulder so far */
static uint8_t idle;

/* The cells two steps from a creature or nearer, marked afresh each tick with its own number:
 * a creature moves a cell a tick, and so does the player, so a cell further than that is one the
 * player can step into without being caught next tick. */
static uint8_t danger[CAVE_CELLS];
static uint8_t danger_no;

static const int8_t step_of[6] = {-1, -CAVE_W, 1, CAVE_W, CAVE_W - 1, CAVE_W + 1};
static const uint8_t key_of[4] = {K_LEFT, K_UP, K_RIGHT, K_DOWN};

static uint8_t what_at(uint16_t i) { return what[cave[i]]; }

/* The danger map, from where game.c left the creatures last tick. */
static void mark_danger(void) {
    static const int8_t near[13] = {0,          -1,         1,          -2,
                                    2,          -CAVE_W,    CAVE_W,     -2 * CAVE_W,
                                    2 * CAVE_W, -CAVE_W - 1, -CAVE_W + 1, CAVE_W - 1,
                                    CAVE_W + 1};
    if (++danger_no == 0) {
        for (uint16_t i = 0; i < CAVE_CELLS; i++) danger[i] = 0;
        danger_no = 1;
    }
    uint8_t n = game.creatures < MAX_CREATURES ? game.creatures : MAX_CREATURES;
    for (uint8_t k = 0; k < n; k++) {
        uint16_t c = game.creature_at[k];
        for (uint8_t j = 0; j < sizeof near; j++) {
            uint16_t i = (uint16_t)(c + near[j]);
            if (i < CAVE_CELLS) danger[i] = danger_no;
        }
    }
}

/* Whether the player may stand at i, what is there aside: nothing falling onto it -- nor resting
 * over it if it is empty, which is only waiting its turn to fall -- and no creature near. */
static bool standable(uint16_t i) {
    uint8_t above = what_at((uint16_t)(i - CAVE_W));
    if (above & W_FALLING) return false;
    if ((above & W_RESTING) && (cave[i] & TYPE_MASK) == T_SPACE) return false;
    return danger[i] != danger_no;
}

static bool under_resting(uint16_t at) { return what_at((uint16_t)(at - CAVE_W)) & W_RESTING; }

/* Whether a boulder at i can be pushed in direction d: sideways, into space. */
static bool pushable(uint16_t i, uint8_t d) {
    return !(d & 1) && (what_at(i) & W_BOULDER) &&
           (cave[(uint16_t)(i + step_of[d])] & TYPE_MASK) == T_SPACE;
}

/* Whether the player can step into `to`, which is in direction d: something it walks into or a
 * boulder it pushes, and somewhere it may stand. */
static bool enterable(uint16_t to, uint8_t d) {
    return ((what_at(to) & W_WALK) || pushable(to, d)) && standable(to);
}

/* One neighbour of a cell in the search, `to` in direction d: queued if it is new and the player
 * can get there. */
__attribute__((noinline)) static void visit(uint16_t at, uint16_t to, uint8_t d) {
    uint8_t no = search_no;
    if (seen[to] == no) return;
    if (d < 4) {
        if (d == 3 && under_resting(at)) return;
        if (!enterable(to, d)) return;
    } else {
        /* Down from under what rests on the player, and aside before it arrives. */
        uint16_t below = (uint16_t)(at + CAVE_W);
        if (!(what_at(below) & W_WALK) || !standable(below) || !(what_at(to) & W_WALK) ||
            !standable(to))
            return;
    }
    seen[to] = no;
    came_from[to] = d;
    queue[tail++] = to;
}

static void search_start(uint16_t start, uint8_t what_for) {
    if (++search_no == 0) {
        for (uint16_t i = 0; i < CAVE_CELLS; i++) seen[i] = 0;
        search_no = 1;
    }
    head = tail = 0;
    queue[tail++] = start;
    seen[start] = search_no;
    from = start;
    goal = what_for;
    searching = true;
    way_len = way_at = 0;
}

/* Up to BOT_CELLS cells more of the search; when it ends, the way to what it found into `way`, or
 * none. Returns how many cells it looked at, which is what it cost. */
__attribute__((noinline)) static uint8_t search_more(void) {
    uint16_t found = 0;
    uint8_t looked = 0;
    while (head != tail) {
#ifdef CLOCK_POLL
        if (!(head & 31)) CLOCK_POLL(); /* a clock read often, in a long search too (boulder.h) */
#endif
        if (looked == BOT_CELLS) return looked;
        looked++;
        uint16_t at = queue[head++];
        if (at != from && (cave[at] & TYPE_MASK) == goal) {
            found = at;
            break;
        }
        visit(at, (uint16_t)(at - 1), 0);
        visit(at, (uint16_t)(at - CAVE_W), 1);
        visit(at, (uint16_t)(at + 1), 2);
        visit(at, (uint16_t)(at + CAVE_W), 3);
        if (under_resting(at)) {
            visit(at, (uint16_t)(at + CAVE_W - 1), 4);
            visit(at, (uint16_t)(at + CAVE_W + 1), 5);
        }
    }
    searching = false;
    if (!found) return looked;
    /* Back from the goal, then turned round; a way longer than there is room for is not taken. */
    uint16_t n = 0;
    for (uint16_t at = found; at != from; at = (uint16_t)(at - step_of[came_from[at]])) {
        if (n >= sizeof way - 1) return looked;
        uint8_t d = came_from[at];
        if (d < 4) {
            way[n++] = d;
        } else {
            way[n++] = d == 4 ? 0 : 2;
            way[n++] = 3;
        }
    }
    for (uint16_t a = 0, b = (uint16_t)(n - 1); n && a < b; a++, b--) {
        uint8_t t = way[a];
        way[a] = way[b];
        way[b] = t;
    }
    way_len = n;
    return looked;
}

void bot_reset(void) {
    for (unsigned b = 0; b < 256; b++) {
        uint8_t t = (uint8_t)(b & TYPE_MASK), w = 0;
        if (t == T_SPACE || t == T_DIRT || t == T_DIAMOND || t == T_EXIT_OPEN) w |= W_WALK;
        if (t == T_BOULDER_F || t == T_DIAMOND_F) w |= W_FALLING;
        if (t == T_BOULDER || t == T_DIAMOND) w |= W_RESTING;
        if (t == T_BOULDER) w |= W_BOULDER;
        what[b] = w;
    }
    bot_forget();
    expect = 0;
    idle = 0;
}

void bot_forget(void) {
    way_len = way_at = 0;
    searching = false;
    pushing = 0;
}

/* Whether the player standing at `at` had better not stay: a creature near, or something falling
 * onto it or about to -- what rests over the empty cell above. */
static bool in_danger(uint16_t at) {
    if (!standable(at)) return true;
    uint16_t up = (uint16_t)(at - CAVE_W);
    return (cave[up] & TYPE_MASK) == T_SPACE &&
           (what_at((uint16_t)(up - CAVE_W)) & (W_FALLING | W_RESTING));
}

/* Whether the step way[k] can be taken from `at` now: the down step from under something resting
 * only as the first half of a step aside. */
static bool can_take(uint16_t at, uint16_t k) {
    uint8_t d = way[k];
    uint16_t to = (uint16_t)(at + step_of[d]);
    if (d == 3 && under_resting(at)) {
        if (k + 1 >= way_len || (way[k + 1] & 1)) return false;
        uint16_t aside = (uint16_t)(to + step_of[way[k + 1]]);
        return (what_at(to) & W_WALK) && standable(to) && (what_at(aside) & W_WALK) &&
               standable(aside);
    }
    return enterable(to, d);
}

static uint8_t step(uint16_t at) {
    uint8_t d = way[way_at++];
    expect = (uint16_t)(at + step_of[d]);
    pushing = 0;
    idle = 0;
    return key_of[d];
}

uint8_t bot_keys(uint32_t *cost) {
    *cost = 0;
    if (game.state != S_PLAY) return 0;
    mark_danger();
    *cost = BOT_TICK_COST + (uint32_t)game.creatures * BOT_MARK_COST;
    uint16_t at = game.player_at;
    if (way_at && way_at <= way_len && !searching && !in_danger(at)) {
        /* Leaning on a boulder: again, while it can still go -- it gives when it will. */
        uint8_t d = way[way_at - 1];
        if (at == (uint16_t)(expect - step_of[d]) && pushing < 40 &&
            pushable(expect, d) && standable(expect)) {
            pushing++;
            return key_of[d];
        }
    }
    /* On the way, if the last step was taken and the next one still can be. */
    if (way_at < way_len && at == expect && can_take(at, way_at)) return step(at);

    /* Off the way, and in danger: away to where it is not, aside first. */
    if (in_danger(at)) {
        static const uint8_t flee[4] = {0, 2, 3, 1};
        for (uint8_t k = 0; k < 4; k++) {
            uint8_t d = flee[k];
            uint16_t to = (uint16_t)(at + step_of[d]);
            if ((what_at(to) & W_WALK) && standable(to)) {
                bot_forget();
                return key_of[d];
            }
        }
    }

    /* A new way: to a diamond while the exit is shut, to the exit once it is open. The search
     * started for somewhere else is dropped. */
    uint8_t what_for = game.collected >= game.def->needed ? T_EXIT_OPEN : T_DIAMOND;
    if (!searching || from != at || goal != what_for) search_start(at, what_for);
    uint8_t looked = search_more();
    /* As measured. */
    *cost += (uint32_t)looked * BOT_CELL_COST;
    if (!searching && way_at < way_len) return step(at);
    /* Nowhere to go now, or not known yet: wait -- what fell may settle -- and after ten
     * seconds give up. */
    if (++idle > 80) return K_GIVEUP;
    return 0;
}
