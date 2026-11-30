/* caves.c -- the caves, and how one is built from its description.
 *
 * A cave is not stored cell by cell, which would be 880 bytes each: it is a seed, a random fill
 * -- so much of this, so much of that, dirt for the rest -- and a handful of drawing commands on
 * top of it: points, lines, frames and filled rectangles. That is how the original keeps its
 * caves, and it is why a dozen of them fit in a few hundred bytes.
 *
 * The caves are this game's own; each is built around one of the things a cave can do.
 */
#include "boulder.h"

#define PT(t, x, y) {D_POINT, (t), (x), (y), 0, 0}
#define LN(t, x, y, len, dir) {D_LINE, (t), (x), (y), (len), (dir)}
#define RC(t, x, y, w, h) {D_RECT, (t), (x), (y), (w), (h)}
#define FL(t, x, y, w, h) {D_FILL, (t), (x), (y), (w), (h)}

/* Directions of a line, clockwise from up. */
enum { UP, UP_RIGHT, RIGHT, DOWN_RIGHT, DOWN, DOWN_LEFT, LEFT, UP_LEFT };

/* The drawing commands of a cave, as a list and its length. */
#define CAVE(...)                          \
    .draws = (const CaveDraw[]){__VA_ARGS__}, \
    .num_draws = (uint8_t)(sizeof((const CaveDraw[]){__VA_ARGS__}) / sizeof(CaveDraw))

#ifdef NARROW_SCREEN
/* The same six for the Vector's 32 cells across: the rooms and corridors narrower, and a little
 * fewer diamonds to find. */
const CaveDef caves[] = {
    {
        .name = "ПЕРВАЯ ШАХТА",
        .seed = 15,
        .fill_tile = {T_BOULDER, T_DIAMOND, T_SPACE},
        .fill_prob = {45, 12, 18},
        .needed = 10, .value = 10, .extra = 15, .time = 150,
        CAVE(PT(T_INBOX, 3, 2), PT(T_EXIT, 30, 18),
             LN(T_BRICK, 1, 8, 17, RIGHT), LN(T_BRICK, 14, 14, 17, RIGHT)),
    },
    {
        .name = "СВЕТЛЯЧКИ",
        .seed = 1,
        .fill_tile = {T_BOULDER, T_DIAMOND},
        .fill_prob = {32, 14},
        .needed = 16, .value = 10, .extra = 20, .time = 160,
        CAVE(PT(T_INBOX, 2, 19), PT(T_EXIT, 30, 2),
             RC(T_BRICK, 2, 3, 7, 6), FL(T_SPACE, 3, 4, 5, 4), PT(T_FIREFLY, 5, 5),
             RC(T_BRICK, 12, 3, 7, 6), FL(T_SPACE, 13, 4, 5, 4), PT(T_FIREFLY + 2, 15, 6),
             RC(T_BRICK, 22, 3, 7, 6), FL(T_SPACE, 23, 4, 5, 4), PT(T_FIREFLY + 1, 25, 5),
             RC(T_BRICK, 7, 12, 7, 6), FL(T_SPACE, 8, 13, 5, 4), PT(T_FIREFLY + 3, 10, 14),
             RC(T_BRICK, 17, 12, 7, 6), FL(T_SPACE, 18, 13, 5, 4), PT(T_FIREFLY, 20, 15),
             PT(T_DIRT, 5, 3), PT(T_DIRT, 15, 8), PT(T_DIRT, 25, 3), PT(T_DIRT, 10, 17),
             PT(T_DIRT, 20, 12)),
    },
    {
        .name = "БАБОЧКИ",
        .seed = 51,
        .fill_tile = {T_BOULDER, T_SPACE},
        .fill_prob = {22, 6},
        .needed = 24, .value = 5, .extra = 10, .time = 150,
        CAVE(PT(T_INBOX, 16, 19), PT(T_EXIT, 1, 5),
             LN(T_STEEL, 1, 12, 30, RIGHT),
             FL(T_SPACE, 3, 10, 3, 2), PT(T_BUTTERFLY, 4, 10), LN(T_BOULDER, 4, 5, 4, DOWN),
             FL(T_SPACE, 9, 10, 3, 2), PT(T_BUTTERFLY + 2, 10, 11), LN(T_BOULDER, 10, 5, 4, DOWN),
             FL(T_SPACE, 15, 10, 3, 2), PT(T_BUTTERFLY + 1, 16, 10), LN(T_BOULDER, 16, 5, 4, DOWN),
             FL(T_SPACE, 21, 10, 3, 2), PT(T_BUTTERFLY + 3, 22, 11), LN(T_BOULDER, 22, 5, 4, DOWN),
             FL(T_SPACE, 27, 10, 3, 2), PT(T_BUTTERFLY, 28, 10), LN(T_BOULDER, 28, 5, 4, DOWN),
             PT(T_DIRT, 16, 12), PT(T_DIRT, 4, 12), PT(T_DIRT, 28, 12)),
    },
    {
        .name = "АМЁБА",
        .seed = 99,
        .fill_tile = {T_BOULDER, T_DIAMOND, T_SPACE},
        .fill_prob = {40, 8, 6},
        .needed = 10, .value = 10, .extra = 25, .time = 180, .amoeba_slow = 40,
        CAVE(PT(T_INBOX, 2, 2), PT(T_EXIT, 30, 19),
             RC(T_BRICK, 10, 7, 13, 9), FL(T_DIRT, 11, 8, 11, 7), PT(T_AMOEBA, 16, 12),
             PT(T_SPACE, 16, 7), LN(T_BOULDER, 16, 2, 4, DOWN)),
    },
    {
        .name = "МАГИЯ",
        .seed = 140,
        .fill_tile = {T_BOULDER, T_SPACE},
        .fill_prob = {70, 12},
        .needed = 24, .value = 10, .extra = 20, .time = 160, .magic_time = 40,
        CAVE(PT(T_INBOX, 2, 19), PT(T_EXIT, 30, 19),
             LN(T_MAGIC, 4, 11, 26, RIGHT), LN(T_SPACE, 4, 12, 26, RIGHT),
             LN(T_BRICK, 4, 13, 26, RIGHT), LN(T_SPACE, 1, 14, 30, RIGHT),
             PT(T_DIRT, 16, 13)),
    },
    {
        .name = "ЛАБИРИНТ",
        .seed = 201,
        .fill_tile = {T_BOULDER, T_DIAMOND},
        .fill_prob = {24, 20},
        .needed = 24, .value = 10, .extra = 15, .time = 180,
        CAVE(PT(T_INBOX, 2, 2), PT(T_EXIT, 30, 19),
             LN(T_BRICK, 5, 1, 16, DOWN), LN(T_BRICK, 10, 5, 16, DOWN),
             LN(T_BRICK, 15, 1, 16, DOWN), LN(T_BRICK, 20, 5, 16, DOWN),
             LN(T_BRICK, 25, 1, 16, DOWN),
             LN(T_SPACE, 6, 20, 4, RIGHT), PT(T_FIREFLY, 8, 20),
             LN(T_SPACE, 16, 20, 4, RIGHT), PT(T_FIREFLY + 2, 17, 20),
             LN(T_SPACE, 11, 1, 4, RIGHT), PT(T_FIREFLY, 13, 1),
             LN(T_SPACE, 21, 1, 4, RIGHT), PT(T_FIREFLY + 2, 22, 1)),
    },
#else
const CaveDef caves[] = {
    {
        .name = "ПЕРВАЯ ШАХТА",
        .seed = 7,
        .fill_tile = {T_BOULDER, T_DIAMOND, T_SPACE},
        .fill_prob = {45, 12, 18},
        .needed = 12, .value = 10, .extra = 15, .time = 150,
        CAVE(PT(T_INBOX, 3, 2), PT(T_EXIT, 38, 18),
             LN(T_BRICK, 1, 8, 20, RIGHT), LN(T_BRICK, 18, 14, 21, RIGHT)),
    },
    {
        .name = "СВЕТЛЯЧКИ",
        .seed = 23,
        .fill_tile = {T_BOULDER, T_DIAMOND},
        .fill_prob = {32, 14},
        .needed = 20, .value = 10, .extra = 20, .time = 160,
        CAVE(PT(T_INBOX, 2, 19), PT(T_EXIT, 38, 2),
             RC(T_BRICK, 4, 3, 9, 6), FL(T_SPACE, 5, 4, 7, 4), PT(T_FIREFLY, 8, 5),
             RC(T_BRICK, 16, 3, 9, 6), FL(T_SPACE, 17, 4, 7, 4), PT(T_FIREFLY + 2, 20, 6),
             RC(T_BRICK, 28, 3, 9, 6), FL(T_SPACE, 29, 4, 7, 4), PT(T_FIREFLY + 1, 32, 5),
             RC(T_BRICK, 10, 12, 9, 6), FL(T_SPACE, 11, 13, 7, 4), PT(T_FIREFLY + 3, 14, 14),
             RC(T_BRICK, 23, 12, 9, 6), FL(T_SPACE, 24, 13, 7, 4), PT(T_FIREFLY, 27, 15),
             PT(T_DIRT, 8, 3), PT(T_DIRT, 20, 8), PT(T_DIRT, 32, 3), PT(T_DIRT, 14, 17),
             PT(T_DIRT, 27, 12)),
    },
    {
        .name = "БАБОЧКИ",
        .seed = 51,
        .fill_tile = {T_BOULDER, T_SPACE},
        .fill_prob = {22, 6},
        .needed = 30, .value = 5, .extra = 10, .time = 150,
        CAVE(PT(T_INBOX, 20, 19), PT(T_EXIT, 1, 5),
             LN(T_STEEL, 1, 12, 38, RIGHT),
             FL(T_SPACE, 5, 10, 3, 2), PT(T_BUTTERFLY, 6, 10), LN(T_BOULDER, 6, 5, 4, DOWN),
             FL(T_SPACE, 12, 10, 3, 2), PT(T_BUTTERFLY + 2, 13, 11), LN(T_BOULDER, 13, 5, 4, DOWN),
             FL(T_SPACE, 19, 10, 3, 2), PT(T_BUTTERFLY + 1, 20, 10), LN(T_BOULDER, 20, 5, 4, DOWN),
             FL(T_SPACE, 26, 10, 3, 2), PT(T_BUTTERFLY + 3, 27, 11), LN(T_BOULDER, 27, 5, 4, DOWN),
             FL(T_SPACE, 33, 10, 3, 2), PT(T_BUTTERFLY, 34, 10), LN(T_BOULDER, 34, 5, 4, DOWN),
             PT(T_DIRT, 20, 12), PT(T_DIRT, 6, 12), PT(T_DIRT, 34, 12)),
    },
    {
        .name = "АМЁБА",
        .seed = 99,
        .fill_tile = {T_BOULDER, T_DIAMOND, T_SPACE},
        .fill_prob = {40, 8, 6},
        .needed = 15, .value = 10, .extra = 25, .time = 180, .amoeba_slow = 40,
        CAVE(PT(T_INBOX, 2, 2), PT(T_EXIT, 38, 19),
             RC(T_BRICK, 14, 7, 13, 9), FL(T_DIRT, 15, 8, 11, 7), PT(T_AMOEBA, 20, 12),
             PT(T_SPACE, 20, 7), LN(T_BOULDER, 20, 2, 4, DOWN)),
    },
    {
        .name = "МАГИЯ",
        .seed = 140,
        .fill_tile = {T_BOULDER, T_SPACE},
        .fill_prob = {70, 12},
        .needed = 30, .value = 10, .extra = 20, .time = 160, .magic_time = 40,
        CAVE(PT(T_INBOX, 2, 19), PT(T_EXIT, 38, 19),
             LN(T_MAGIC, 4, 11, 32, RIGHT), LN(T_SPACE, 4, 12, 32, RIGHT),
             LN(T_BRICK, 4, 13, 32, RIGHT), LN(T_SPACE, 1, 14, 38, RIGHT),
             PT(T_DIRT, 20, 13)),
    },
    {
        .name = "ЛАБИРИНТ",
        .seed = 201,
        .fill_tile = {T_BOULDER, T_DIAMOND},
        .fill_prob = {24, 20},
        .needed = 30, .value = 10, .extra = 15, .time = 180,
        CAVE(PT(T_INBOX, 2, 2), PT(T_EXIT, 38, 19),
             LN(T_BRICK, 6, 1, 16, DOWN), LN(T_BRICK, 12, 5, 16, DOWN),
             LN(T_BRICK, 18, 1, 16, DOWN), LN(T_BRICK, 24, 5, 16, DOWN),
             LN(T_BRICK, 30, 1, 16, DOWN), LN(T_BRICK, 35, 5, 16, DOWN),
             LN(T_SPACE, 7, 20, 4, RIGHT), PT(T_FIREFLY, 9, 20),
             LN(T_SPACE, 19, 20, 4, RIGHT), PT(T_FIREFLY + 2, 20, 20),
             LN(T_SPACE, 13, 1, 4, RIGHT), PT(T_FIREFLY, 15, 1),
             LN(T_SPACE, 25, 1, 4, RIGHT), PT(T_FIREFLY + 2, 26, 1)),
    },
#endif
};

const uint8_t num_caves = sizeof caves / sizeof caves[0];

/* ------------------------------------------------------------------------- */
/* Building                                                                  */
/* ------------------------------------------------------------------------- */

static uint16_t fill_seed;

static uint8_t fill_rnd(void) {
    uint16_t x = fill_seed;
    x ^= (uint16_t)(x << 7);
    x ^= (uint16_t)(x >> 9);
    x ^= (uint16_t)(x << 8);
    fill_seed = x;
    return (uint8_t)(x >> 8);
}

static const int8_t line_dx[8] = {0, 1, 1, 1, 0, -1, -1, -1};
static const int8_t line_dy[8] = {-1, -1, 0, 1, 1, 1, 0, -1};

static void plot(int8_t x, int8_t y, uint8_t t) {
    if (x < 0 || x >= CAVE_W || y < 0 || y >= CAVE_H) return;
    cave[(uint16_t)y * CAVE_W + (uint16_t)x] = t;
}

void cave_build(const CaveDef *def) {
    fill_seed = (uint16_t)(def->seed * 0x0101u ^ 0x2C47u);
    uint8_t *c = cave;
    for (uint8_t y = 0; y < CAVE_H; y++)
        for (uint8_t x = 0; x < CAVE_W; x++) {
            uint8_t t = T_DIRT;
            uint8_t r = fill_rnd();
            uint16_t bound = 0;
            for (uint8_t k = 0; k < 4; k++) {
                bound += def->fill_prob[k];
                if (r < bound) {
                    t = def->fill_tile[k];
                    break;
                }
            }
            if (x == 0 || y == 0 || x == CAVE_W - 1 || y == CAVE_H - 1) t = T_STEEL;
            *c++ = t;
        }

    for (uint8_t k = 0; k < def->num_draws; k++) {
        const CaveDraw *d = &def->draws[k];
        int8_t x = (int8_t)d->x, y = (int8_t)d->y;
        switch (d->kind) {
            case D_POINT: plot(x, y, d->tile); break;
            case D_LINE:
                for (uint8_t i = 0; i < d->w; i++) {
                    plot(x, y, d->tile);
                    x = (int8_t)(x + line_dx[d->h]);
                    y = (int8_t)(y + line_dy[d->h]);
                }
                break;
            case D_RECT:
                for (uint8_t i = 0; i < d->w; i++) {
                    plot((int8_t)(x + i), y, d->tile);
                    plot((int8_t)(x + i), (int8_t)(y + d->h - 1), d->tile);
                }
                for (uint8_t i = 0; i < d->h; i++) {
                    plot(x, (int8_t)(y + i), d->tile);
                    plot((int8_t)(x + d->w - 1), (int8_t)(y + i), d->tile);
                }
                break;
            case D_FILL:
                for (uint8_t j = 0; j < d->h; j++)
                    for (uint8_t i = 0; i < d->w; i++) plot((int8_t)(x + i), (int8_t)(y + j), d->tile);
                break;
        }
    }
}
