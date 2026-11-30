/* zoo.c -- игра ZOO для «Специалиста» на Си (x80cc).
 *
 * Перевод журнальной версии: С. Переверзев, Е. Филиппов, «Играем в ZOO»,
 * «М-К» № 5/1990, лабиринты -- «М-К» № 6/1990. Логика повторяет ассемблерный
 * исходник disasm/zoo.asm подпрограмма в подпрограмму (имена в комментариях --
 * метки оттуда). Самомодифицирующийся код оригинала стал переменными:
 * фаза хода игрока, режим ввода (игра/демо), задержка.
 *
 * Ассемблера нет: вызовы ПЗУ -- через [[x80::at]], задержка -- через
 * __builtin_x80_delay_loop, сложение BCD -- <bcd.h> (x80cc r1684). С
 * -DZOO_ASM_GFX вывод тайлов и клеток и BCD берутся из gfx.asm
 * (docs/03-c-port.md, «Скорость»).
 *
 * Сборка: python tools/build_c.py
 */
#include "zoo_data.h"
#include <bcd.h>

#include "plat.h"
#ifdef ZOO_SMALL
#include "mazes_256x192.h"
#endif

#ifdef ZOO_ASM_GFX
/* Горячие подпрограммы на ассемблере (gfx.asm) -- алгоритмы оригинала. */
void tile_put(u8 *scr, const u8 *spr);  /* TILE_PUT: тайл 16x16 копированием */
void tile_or(u8 *scr, const u8 *spr);   /* TILE_OR: спрайт 16x16 по ИЛИ */
u8 *cell_scr(u16 cell);                 /* CELL_SCR: адрес экрана клетки */
u8 *cell_draw(u16 cell);                /* CELL_DRAW: нарисовать клетку */
u16 bcd_add(u16 a, u16 b);              /* add/daa: сумма BCD */
#endif

#define SCREEN PLAT_SCREEN    /* экран «Специалиста» или теневой буфер (plat.h) */

/* ------------------------------------------------------------------------ */
/* Клетки поля                                                              */
/* ------------------------------------------------------------------------ */
/* Код клетки, умноженный на 10h (так хранит поле: сразу смещение тайла). */
#define C_WOOD 0x20     /* дерево, прожигается; меньше -- сталь (00) и кирпич (10) */
#define C_LADDER 0x30   /* лестница; клетки >= 30h проходимы */
#define C_BAR 0x40      /* перекладина */
#define C_ITEM 0x50     /* предмет (чайник) */
#define C_EMPTY 0x60    /* пусто */
#define C_HOLE 0x70     /* прожжённая дыра */

#define MAP_COLS ZOO_FIELD_COLS
#define MAP_ROWS ZOO_FIELD_ROWS
#define MAP_STRIDE 16           /* клетка = столбец * 16 + строка на любом поле */
#define MAP_CELLS (MAP_COLS * MAP_STRIDE)
#define ROW_DOWN 1              /* соседние клетки */
#define COL_RIGHT MAP_STRIDE

/* Лабиринты: авторские 24x16 или 16x12 для экранов 256 точек. */
#ifdef ZOO_SMALL
#define ZMAZES mazes_256x192
#define ZMAZE_COUNT MAZE_TOTAL
#define ZMAZE_SIZE MAZE_BYTES
#ifndef ZDEMO
#define ZDEMO demo_script_256x192
#endif
#else
#define ZMAZES mazes
#define ZMAZE_COUNT MAZE_COUNT
#define ZMAZE_SIZE MAZE_SIZE
#ifndef ZDEMO
#define ZDEMO demo_script
#endif
#endif

/* Поле MAP: клетка = столбец*16 + строка, по столбцам, как видео-ОЗУ (на поле
 * 16x12 строки 12..15 не заняты: нули -- сталь, как за краем у оригинала).
 * Значение -- код*10h, т.е. смещение тайла в gfx (его читает cell_draw). */
u8 map[MAP_CELLS];

#ifndef ZOO_ASM_GFX
/* ------------------------------------------------------------------------ */
/* Тайлы и клетки                                                           */
/* ------------------------------------------------------------------------ */
/* TILE_PUT: тайл 16x16 копированием. Левая половина тайла -- 16 байт по spr,
 * правая -- по spr+100h; на экране правая -- в следующем столбце (+100h).
 * Записано, как у авторов: указатели ходят на +100h и обратно, -- так x80cc
 * меняет старший байт регистра на месте (INC H / DEC H), а не считает адрес
 * правой половины заново на каждой строке. Цикл развёрнут: восемь раз по две
 * строки (x80cc сам 8 итераций не разворачивает), без счётчика -- на ~100
 * тактов быстрее. */
#define TILE_2ROWS(OP)                                    \
    *scr OP *spr; scr += 0x100; spr += 0x100;             \
    *scr OP *spr; scr++; spr++;                           \
    *scr OP *spr; scr -= 0x100; spr -= 0x100;             \
    *scr OP *spr; scr++; spr++;
#define TILE_16ROWS(OP) \
    _Pragma("GCC unroll 8") for (u8 n = 8; n; n--) { TILE_2ROWS(OP) }

static void tile_put(u8 *scr, const u8 *spr) {
    PLAT_DIRTY(scr);
    TILE_16ROWS(=)
}

/* TILE_OR: спрайт 16x16 по ИЛИ, так же. */
static void tile_or(u8 *scr, const u8 *spr) {
    PLAT_DIRTY(scr);
    TILE_16ROWS(|=)
}

/* CELL_SCR: адрес экрана клетки. Как у авторов: клетка*16 -- старший байт
 * равен столбцу, младший -- строке*16; столбец экрана = 2*столбец + 90h. */
static u8 *cell_scr(u16 cell) {
    u16 t = cell << 4;
    return (u8 *)(t + (t & 0xFF00) + SCREEN);   /* старший байт: 2*столбец + 90h */
}

/* CELL_DRAW: нарисовать клетку её тайлом (gfx выровнен по странице, тайл --
 * gfx + значение клетки). */
static u8 *cell_draw(u16 cell) {
    u8 *const at = cell_scr(cell);
    u8 *scr = at;
    PLAT_DIRTY(at);
    const u8 *spr = gfx + GFX_TILES + map[cell];
    TILE_16ROWS(=)                      /* TILE_PUT прямо здесь, без вызова */
    return at;
}

/* Сумма BCD a + b: add/adc + daa, как у оригинала (<bcd.h>). */
#define bcd_add bcd_add16
#endif

/* ------------------------------------------------------------------------ */
/* Переменные игры (0340h-0370h оригинала)                                  */
/* ------------------------------------------------------------------------ */
static u8 hole_head, hole_tail;         /* очередь дыр: смещения 0..3Ch, шаг 4 */
static u8 hole_time[16];                /* время восстановления (MOVES+20, BCD) */
static u16 hole_cell[16];
static u8 maze_base;                    /* MAZE_BASE: 0 -- демо, 1 -- игра */
static u8 floor_start = 0;              /* FLOOR_START */
static u8 floor_no;                     /* FLOOR */
static u8 tries_start = 25;             /* TRIES_START */
static u8 tries;                        /* TRIES */
static u8 lives_start = 3;              /* LIVES_START */
static u8 lives;                        /* LIVES */
static u8 level = 12;                   /* LEVEL: скорость */
u8 delay_hi = 12 * 4;                   /* старший байт счётчика задержки (zoo_delay) */
static u16 moves;                       /* MOVES, BCD */
static u16 score;                       /* SCORE, BCD */
static u8 items;                        /* ITEMS */

#define PL_START (MAP_STRIDE + MAP_ROWS - 2)    /* столбец 1, предпоследняя строка */
static u16 pl_cell, pl_next;            /* PL_CELL, PL_NEXT */
static u8 pl_spr;                       /* младший байт PL_SPRITE */
static u8 pl_cmd, pl_lastdir;           /* PL_CMD, PL_LASTDIR */

/* Вторая фаза хода игрока (переход PL_EXEC оригинала). */
enum { PH_MOVE, PH_BURN_LEFT, PH_BURN_RIGHT };
static u8 pl_phase;

struct police {
    u16 start, cell, next;              /* Pn_START, Pn_CELL, Pn_NEXT */
    u8 spr;                             /* младший байт Pn_SPRITE */
    u8 carry;                           /* Pn_CARRY: ходов до того, как бросит предмет */
    u8 page;                            /* для MOVE_STEP: 2 -- первый, 4 -- второй */
};
static struct police police[2] = {
    { 0x10, 0x14, 0x15, 0x80, 0, 2 },
    { 0x10, 0x14, 0x15, 0x80, 0, 4 },
};

/* Режим: демо (ввод по сценарию) или игра (клавиатура). */
static u8 demo_mode;
static u8 demo_count;                   /* DEMO_COUNT */
static u8 demo_ptr;                     /* DEMO_PTR: индекс в demo_script */

/* Итоги такта и партии. */
enum { R_OK, R_DONE, R_DEAD, R_TO_GAME, R_RESTART };

/* ------------------------------------------------------------------------ */
/* Вывод текста                                                             */
/* ------------------------------------------------------------------------ */
/* ADD_SCORE: прибавить очки и показать счёт. */
static void add_score(u16 n) {
    score = bcd_add(score, n);          /* n -- как в оригинале: 0Ah или 3 */
    plat_score(score);
}

/* STATUS_DRAW, DEMO_STATUS: строка состояния игры и демо. */
static void status_draw(void) { plat_status_game(score, floor_no, tries, level); }
static void demo_status(void) { plat_status_demo(score); }

/* ------------------------------------------------------------------------ */
/* Графика                                                                  */
/* ------------------------------------------------------------------------ */
/* MAP_DRAW */
static void map_draw(void) {
    for (u16 c = 0; c < MAP_CELLS; c++)
        if ((c & 15) < MAP_ROWS) cell_draw(c);
}

/* Тайл в клетку поля -- для справки (plat.h). */
void zoo_tile_at_cell(u16 cell, const u8 *tile) { tile_put(cell_scr(cell), tile); }

/* LIVES_DRAW: n-1 фигурок оставшихся жизней внизу слева. */
static void lives_draw(u8 n) {
    u8 *scr = cell_scr(MAP_ROWS - 1);
    while (--n) {
        tile_or(scr, gfx + GFX_PLAYER);
        scr += 0x200;
    }
}

/* MAZE_UNPACK: лабиринт в поле; результат -- число предметов. */
static u8 maze_unpack(const u8 *maze) {
    u8 n = 0;
    u8 *m = map;
    for (u8 c = 0; c < MAP_COLS; c++) {
        for (u8 i = 0; i < MAP_ROWS / 2; i++) {
            u8 b = *maze++;
            u8 top = (u8)(b << 4), bottom = b & 0xF0;
            *m++ = top;
            *m++ = bottom;
            if (top == C_ITEM) n++;
            if (bottom == C_ITEM) n++;
        }
        m += MAP_STRIDE - MAP_ROWS;
    }
    return n;
}

/* MOVE_FINISH: перерисовать старую и новую клетки, на новой -- финальный
 * кадр спрайта (кадр полушага + 10h). */
static void move_finish(u16 old, u16 cell, const u8 *spr) {
    cell_draw(old);
    tile_or(cell_draw(cell), spr + 0x10);
}

/* ------------------------------------------------------------------------ */
/* Движение                                                                 */
/* ------------------------------------------------------------------------ */
/* Первые полушаги (STEP_*): кадр спрайта и куда сдвинуть клетку и картинку. */
enum { S_STAND, S_UP, S_DOWN, S_LEFT, S_RIGHT, S_HANG, S_HANG_LEFT, S_HANG_RIGHT };
static const u8 step_frame[8] = { 0x00, 0x60, 0x80, 0x20, 0x40, 0xE0, 0xA0, 0xC0 };
static const s8 step_cell[8] = { 0, -ROW_DOWN, ROW_DOWN, -COL_RIGHT, COL_RIGHT, 0, -COL_RIGHT, COL_RIGHT };
static const int step_shift[8] = { 0, -8, 8, -0x100, 0x100, 0, -0x100, 0x100 };

static u8 step_spr;     /* кадр, выбранный MOVE_STEP (регистр C оригинала) */

/* STEP_*: перерисовать клетку и наложить кадр полушага со сдвигом на 8 точек
 * в сторону хода. page: 0 -- игрок, 2 -- полицейский. Результат -- новая клетка. */
static u16 step(u16 cell, u8 page, u8 kind) {
    u8 *scr = cell_draw(cell) + step_shift[kind];
    step_spr = step_frame[kind];
    tile_or(scr, gfx + GFX_PLAYER + page * 0x100 + step_spr);
    return cell + step_cell[kind];
}

/* MOVE_STEP: выбрать ход персонажа и сделать первый полушаг.
 * dx, dy -- желаемое направление (важен только знак), page -- 0 игрок,
 * 2 первый полицейский, 4 второй (у него те же спрайты, что у первого, но он
 * сначала пробует ход по вертикали). Результат -- новая клетка. */
static u16 move_step(u16 cell, s8 dx, s8 dy, u8 page) {
    u8 a = map[cell];
    u8 hang = 1;                                    /* на перекладине */
    if (a != C_BAR) {
        hang = 0;
        if (a > C_BAR && map[cell + ROW_DOWN] >= C_BAR) {  /* под ногами пусто -- падает */
            if (page >= 4) page = 2;
            return step(cell, page, S_DOWN);
        }
    }
    if (page >= 4) {
        page = 2;
        goto vert_first;
    }
    if (!dx) goto vertical;
    if (dx > 0) goto try_right;
try_left:
    if (map[cell - COL_RIGHT] < C_LADDER) goto vertical;
    return step(cell, page, hang ? S_HANG_LEFT : S_LEFT);
try_right:
    if (map[cell + COL_RIGHT] < C_LADDER) goto vertical;
    return step(cell, page, hang ? S_HANG_RIGHT : S_RIGHT);
vertical:
    dx = 0;
    if (dy < 0) goto try_up;
    if (dy) goto try_down;
stay:
    return step(cell, page, hang ? S_HANG : S_STAND);
vert_first:
    if (!dy) goto horizontal;
    if (dy > 0) goto try_down;
try_up:
    a = map[cell];
    if (a < C_LADDER) goto horizontal;
    if (a == C_LADDER) {                            /* с лестницы -- если выше проходимо */
        if (map[cell - ROW_DOWN] < C_LADDER) goto horizontal;
        return step(cell, page, S_UP);
    }
    /* игрок с перекладины -- на лестницу над ней */
    if (a != C_BAR || page != 0 || map[cell - ROW_DOWN] != C_LADDER) goto horizontal;
    return step(cell, page, S_UP);
try_down:
    if (map[cell + ROW_DOWN] < C_LADDER) goto horizontal;
    return step(cell, page, S_DOWN);
horizontal:
    dy = 0;
    if (!dx) goto stay;
    if (dx < 0) goto try_left;
    goto try_right;
}

/* ------------------------------------------------------------------------ */
/* Дыры                                                                     */
/* ------------------------------------------------------------------------ */
/* HOLE_PUSH: клетку сделать дырой и поставить в очередь на восстановление. */
static void hole_push(u16 cell) {
    map[cell] = C_HOLE;
    hole_time[hole_head >> 2] = (u8)bcd_add(moves & 0xFF, 0x20);
    hole_cell[hole_head >> 2] = cell;
    hole_head = (hole_head + 4) & 0xBF;
}

/* HOLES_RESTORE: если подошло время головной дыры -- снова дерево. */
static void holes_restore(void) {
    if (hole_head == hole_tail) return;
    if ((u8)moves != hole_time[hole_tail >> 2]) return;
    u16 cell = hole_cell[hole_tail >> 2];
    hole_tail = (hole_tail + 4) & 0xBF;
    map[cell] = C_WOOD;
    cell_draw(cell);
}

/* BURN_FINISH: перерисовать соседнюю клетку и дыру под ней. */
static void burn_finish(u16 cell) {
    cell_draw(cell);
    map[cell + ROW_DOWN] = C_HOLE;
    cell_draw(cell + ROW_DOWN);
}

/* ------------------------------------------------------------------------ */
/* Игрок                                                                    */
/* ------------------------------------------------------------------------ */
/* SET_CMD: команда игрока 0..6 (0 стоять, 1-4 влево/вправо/вверх/вниз,
 * 5-6 прожечь влево/вправо). */
static void set_cmd(u8 cmd) {
    if (cmd >= 7) return;
    pl_cmd = cmd;
    if (cmd < 5) pl_lastdir = cmd;
}

/* PL_TAKE_ITEM */
static void take_item(u16 cell) {
    items--;
    map[cell] = C_EMPTY;
    add_score(0x0A);                    /* +10 очков (daa) */
}

/* PL_MOVE: ход в направлении dir (0..4), первый полушаг. */
static void pl_move(u8 dir) {
    s8 dx = 0, dy = 0;                              /* DIR_VECTOR */
    if (dir == 1) dx = -1;
    else if (dir == 2) dx = 1;
    else if (dir == 3) dy = -1;
    else if (dir == 4) dy = 1;
    pl_cmd = dir;
    if (map[pl_cell] == C_ITEM) take_item(pl_cell);
    pl_next = move_step(pl_cell, dx, dy, 0);
    pl_spr = step_spr;
    pl_phase = PH_MOVE;
}

/* PL_BURN: прожечь дерево внизу слева (5) или справа (6). Нужно: очередь не
 * полна, соседняя клетка пуста, под ней дерево. Иначе -- ход по PL_LASTDIR. */
static void pl_burn(u8 cmd) {
    u16 side = cmd == 5 ? pl_cell - COL_RIGHT : pl_cell + COL_RIGHT;
    if (((hole_head + 4) & 0xBF) == hole_tail || map[side] < C_EMPTY ||
        map[side + ROW_DOWN] != C_WOOD) {
        pl_move(pl_lastdir);
        return;
    }
    hole_push(side + ROW_DOWN);
    u8 *scr = cell_draw(pl_cell);                   /* BURN_LEFT / BURN_RIGHT */
    if (cmd == 5) {
        tile_or(scr, gfx + GFX_MISC + 0x80);
        scr -= 0x200;
        tile_or(scr, gfx + GFX_MISC + 0xA0);
        tile_put(scr + 16, gfx + GFX_MISC + 0xB0);
        pl_phase = PH_BURN_LEFT;
    } else {
        tile_or(scr, gfx + GFX_MISC + 0xC0);
        scr += 0x200;
        tile_or(scr, gfx + GFX_MISC + 0xE0);
        tile_put(scr + 16, gfx + GFX_MISC + 0xF0);
        pl_phase = PH_BURN_RIGHT;
    }
    pl_cmd = pl_lastdir = 0;
}

/* PL_DECIDE: решение и первый полушаг игрока. 1 -- игрок погиб (его клетка
 * стала сплошной: дыра заросла). */
static u8 pl_decide(u8 cmd) {
    if (map[pl_cell] < C_LADDER) return 1;
    if (cmd >= 5) pl_burn(cmd);
    else pl_move(cmd);
    return 0;
}

/* PL_EXEC: вторая фаза хода игрока. */
static void pl_exec(void) {
    u16 old = pl_cell;
    switch (pl_phase) {
    case PH_MOVE:                                   /* PL_EXEC_MOVE */
        pl_cell = pl_next;
        move_finish(old, pl_cell, gfx + GFX_PLAYER + pl_spr);
        break;
    case PH_BURN_LEFT:                              /* BURN_LEFT_2 */
        tile_or(cell_draw(old), gfx + GFX_MISC + 0x90);
        burn_finish(old - COL_RIGHT);
        break;
    default:                                        /* BURN_RIGHT_2 */
        tile_or(cell_draw(old), gfx + GFX_MISC + 0xD0);
        burn_finish(old + COL_RIGHT);
        break;
    }
}

/* ------------------------------------------------------------------------ */
/* Полицейские                                                              */
/* ------------------------------------------------------------------------ */
/* Pn_DECIDE: решение и первый полушаг полицейского, идёт к игроку.
 * 1 -- поймал игрока. Погибший в заросшей дыре появляется снова на старте,
 * игроку +3 очка; на предмете -- отбирает его. */
/* Столбец клетки: (клетка*16) >> 8, как CELL_XY оригинала. */
#define CELL_COL(c) ((u8)((u16)((c) << 4) >> 8))
#define CELL_ROW(c) ((u8)(c) & 15)

static u8 police_decide(struct police *p) {
    u16 cell = p->cell;
    s8 dx = (s8)(CELL_COL(pl_cell) - CELL_COL(cell));     /* CELL_DIFF */
    s8 dy = (s8)(CELL_ROW(pl_cell) - CELL_ROW(cell));
    if (!dx && !dy) return 1;
    u8 *m = map + cell;
    u8 a = *m;
    if (a < C_LADDER) {                             /* Pn_KILLED */
        p->cell = p->next = p->start;
        add_score(3);
        return 0;
    }
    if (a == C_ITEM && !p->carry) {                 /* Pn_TAKE */
        p->carry = 0x20;
        *m = C_EMPTY;
    }
    p->next = move_step(cell, dx, dy, p->page);
    p->spr = step_spr;
    return 0;
}

/* Pn_EXEC: вторая фаза; несомый предмет через 20h ходов кладётся на пустую
 * клетку (POLICE_DROP), если она занята -- ещё через ход. */
static void police_exec(struct police *p) {
    u16 old = p->cell;
    u8 carry = p->carry;
    if (carry && !--carry) {
        u8 *m = map + old;
        if (*m == C_EMPTY) *m = C_ITEM;
        else carry = 1;
    }
    p->carry = carry;
    u16 cell = p->next;
    p->cell = cell;
    move_finish(old, cell, gfx + GFX_POLICE + p->spr);
}

/* ------------------------------------------------------------------------ */
/* Ввод                                                                     */
/* ------------------------------------------------------------------------ */
/* SPEED_ADJ: 0 -- уровень -1, 1 -- уровень +1 (по модулю 64). */
static void speed_adj(u8 up) {
    level = (u8)(level + (up ? 1 : -1)) & 0x3F;
    delay_hi = (u8)(level * 4);
}

/* READ_KEYS: задержка, опрос клавиатуры. <-> и <+> меняют уровень и
 * останавливают игру до следующего нажатия; <К> -- в начало программы. */
static u8 read_keys(void) {
    zoo_delay();
    u8 k = plat_inkey();
    if (k == 0xFF) return R_OK;
    for (;;) {
        u8 n = plat_key_index(k);
        if (n == 9) return R_RESTART;
        if (n < 7) {
            set_cmd(n);
            return R_OK;
        }
        speed_adj(n - 7);
        status_draw();
        k = plat_pause_map(plat_getch());
    }
}

/* DEMO_INPUT: команда игрока из сценария. */
#ifdef ZOO_HOST
void host_demo_input(void);             /* tools/host: модель отмечает такт демо */
#endif
static void demo_input(void) {
#ifdef ZOO_HOST
    host_demo_input();
#endif
    zoo_delay();
    u8 b = demo_count;
    if (!(b & 0xF0)) {
        b = ZDEMO[++demo_ptr];
        if (!b) {                                   /* DEMO_RESET */
            demo_ptr = 0;
            b = ZDEMO[0];
        }
    }
    demo_count = b - 0x10;
    set_cmd(b & 0x0F);
}

static u8 help(void);

/* DEMO_KEYS: <E> -- в Монитор, <H> -- справка, пробел -- игра. */
static u8 demo_keys(void) {
    zoo_delay();
    u8 k = plat_demo_key(plat_inkey());
    if (k == 1) plat_exit();
    if (k == 2) return help();
    if (k == 3) return R_TO_GAME;
    return R_OK;
}

/* ------------------------------------------------------------------------ */
/* Игра                                                                     */
/* ------------------------------------------------------------------------ */
/* TICK: такт игры из двух половин: решения и первые полушаги, затем вторые
 * полушаги. R_DONE -- этаж пройден, R_DEAD -- игрок погиб. */
static u8 tick(void) {
    u8 r;
    for (;;) {
        if (demo_mode) demo_input();
        else if ((r = read_keys()) != R_OK) return r;
        if (pl_decide(pl_cmd) || police_decide(&police[0]) || police_decide(&police[1]))
            return R_DEAD;
        r = demo_mode ? demo_keys() : read_keys();
        if (r != R_OK) return r;
        pl_exec();
        police_exec(&police[0]);
        police_exec(&police[1]);
        holes_restore();
        moves = bcd_add(moves, 1);
        if (!items) return R_DONE;
    }
}

/* FLOOR_INIT */
static void floor_init(void) {
    lives = lives_start;
    plat_beep();
    hole_head = hole_tail = 0;
    police[0].carry = police[1].carry = 0;
}

/* MAZE_ADDR: лабиринт этажа. За последним этажом оригинал читает память за
 * концом программы; здесь там пустые (нулевые) лабиринты. */
static const u8 *maze_addr(void) {
    static const u8 nothing[ZMAZE_SIZE];
    u8 n = maze_base + floor_no;
    return n < ZMAZE_COUNT ? ZMAZES[n] : nothing;
}

/* FLOOR_DRAW: поле, жизни, персонажи на стартовых клетках. */
static void floor_draw(void) {
    map_draw();
    lives_draw(lives);
    pl_cell = PL_START;
    police[0].cell = police[0].start;
    police[1].cell = police[1].start;
}

/* PLAY: общий цикл игры и демо. Этаж пройден -- следующий; погиб -- жизнь
 * долой, этаж заново; жизни кончились -- попытка долой, этаж сначала;
 * попытки кончились -- R_OK. */
static u8 play(void) {
    moves = score = 0;                              /* GAME_INIT */
    floor_no = floor_start;
    tries = tries_start;
    for (;;) {                                      /* PLAY_FLOOR */
        floor_init();
        items = maze_unpack(maze_addr());
        for (;;) {                                  /* PLAY_TRY */
            floor_draw();
            if (demo_mode) demo_status();
            else status_draw();
            pl_cmd = pl_lastdir = 0;
            u8 r = tick();
            if (r == R_DONE) {                      /* NEXT_FLOOR */
                floor_no = (floor_no + 1) & 0x1F;
                break;
            }
            if (r != R_DEAD) return r;
            if (--lives) continue;
            if (--tries) break;
            return R_OK;
        }
    }
}

/* HELP: экран с описанием клавиш, после нажатия -- в начало программы. */
static u8 help(void) {
    plat_help();
    return R_RESTART;
}

/* MAIN: демо, затем игра, и снова сначала. */
int main(void) {
    plat_init();
    for (;;) {
        maze_base = 0;                              /* DEMO */
        demo_mode = 1;
        demo_ptr = 0;                               /* DEMO_RESET */
        demo_count = ZDEMO[0];
        if (play() == R_RESTART) continue;
        maze_base = 1;                              /* GAME */
        demo_mode = 0;
        play();
    }
}
