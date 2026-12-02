/* plat_gfx256.c -- ZOO на машинах с экраном 256 точек в ширину: «Вектор-06Ц»,
 * «Львов», ZX Spectrum, ПК8000, MSX, Sega Master System (и «Специалист» с
 * -DZOO_SHADOW, для проверки).
 *
 * Игра рисует в теневой буфер plat_shadow -- раскладка экрана «Специалиста»:
 * столбец из 8 точек -- 256 байт, строка точек -- байт в нём, так что клетка
 * 8x8 -- 8 байт подряд. Нарисованные тайлы отмечаются (plat_dirty), и перед
 * каждой задержкой такта изменившиеся клетки переносятся на экран машины
 * (hw_cell, файл машины hw_*.c). Текст -- шрифтом ПЗУ «Специалиста»
 * (font_koi7.c), строки -- в КОИ-7, как у оригинала.
 *
 * Поле 16x12 клеток 16x16 = 32x24 знакоместа 8x8; на экранах 256x256 оно
 * опущено на HW_TOP знакомест (hw_*.c). Строка 11 поля -- пол, на нём слева
 * фигурки жизней, справа (строка знаков 23) -- строка состояния.
 */
#include "plat.h"
#include "hw.h"
#include "zoo_data.h"
#include "font_koi7.h"
#include "plat_keys.h"
#include <conio.h>

#define CELLS_X 32              /* знакомест по горизонтали */
#define CELLS_Y 24              /* знакомест по вертикали в поле */

#define SHADOW_SIZE (CELLS_X * 256u)
#ifndef ZOO_SHADOW_AT
alignas(256) u8 plat_shadow[SHADOW_SIZE];
#endif

/* ------------------------------------------------------------------------ */
/* Изменившиеся клетки                                                      */
/* ------------------------------------------------------------------------ */
/* Знакоместо -- смещение его верхней строки в буфере: x * 256 + y * 8. Карта --
 * байт на знакоместо по смещению / 8 (x * 32 + y), список -- изменившиеся по
 * порядку. Так отметка -- сдвиг на постоянное число бит и два обращения. */
static u8 dirty_map[CELLS_X * 32];
static u16 dirty_list[128];
static u8 dirty_n;
static u8 dirty_all;                            /* переполнилось: всё поле */

static void mark(u16 off) {
    u8 *m = dirty_map + (off >> 3);
    if (*m) return;
    *m = 1;
    if (dirty_n < sizeof dirty_list / sizeof dirty_list[0]) dirty_list[dirty_n++] = off;
    else dirty_all = 1;
}

/* Тайл 16x16 по адресу scr теневого буфера: строки точек кратны 8, так что
 * это 2x2 знакоместа. */
void plat_dirty(u8 *scr) {
    u16 off = (u16)(scr - plat_shadow);
    mark(off);
    mark(off + 8);
    mark(off + 0x100);
    mark(off + 0x108);
}

/* Перенос изменившегося на экран машины. */
static void flush(void) {
    if (dirty_all) {
        for (u8 x = 0; x < CELLS_X; x++)
            for (u8 y = 0; y < CELLS_Y; y++)
                hw_cell(x, y, plat_shadow + ((u16)x << 8) + y * 8);
        for (u16 i = 0; i < sizeof dirty_map; i++) dirty_map[i] = 0;
    } else {
        for (u8 i = 0; i < dirty_n; i++) {
            u16 off = dirty_list[i];
            hw_cell((u8)(off >> 8), (u8)off >> 3, plat_shadow + off);
            dirty_map[off >> 3] = 0;
        }
    }
    dirty_n = 0;
    dirty_all = 0;
}

/* ------------------------------------------------------------------------ */
/* Текст                                                                    */
/* ------------------------------------------------------------------------ */
static void put_char(u8 x, u8 y, u8 c) {
    if (x >= CELLS_X || y >= CELLS_Y) return;
    if (c < FONT_FIRST || c >= FONT_FIRST + FONT_COUNT) c = ' ';
    const u8 *g = font_koi7 + (u16)(c - FONT_FIRST) * 8;
    u8 *p = plat_shadow + ((u16)x << 8) + y * 8;
    for (u8 i = 0; i < 8; i++) p[i] = g[i];
    mark((u16)x << 8 | (u8)(y * 8));
}

static u8 put_str(u8 x, u8 y, const char *s) {
    while (*s) put_char(x++, y, (u8)*s++);
    return x;
}

static u8 put_hex2(u8 x, u8 y, u8 v) {
    static const char hex[] = "0123456789ABCDEF";
    put_char(x, y, (u8)hex[v >> 4]);
    put_char(x + 1, y, (u8)hex[v & 15]);
    return x + 2;
}

/* PRINT_DEC2: 0..99 двумя десятичными цифрами. */
static u8 put_dec2(u8 x, u8 y, u8 v) {
    return put_hex2(x, y, (u8)(((v / 10) % 10) << 4 | v % 10));
}

static void cls(void) {
    for (u16 i = 0; i < SHADOW_SIZE; i++) plat_shadow[i] = 0;
    dirty_all = 1;
}

/* ------------------------------------------------------------------------ */
/* Строка состояния и справка                                               */
/* ------------------------------------------------------------------------ */
#define STATUS_Y 23             /* строка знаков: нижняя половина пола */
#define STATUS_X 5              /* правее двух фигурок жизней */
#define SCORE_X (STATUS_X + 5)  /* после «СЧЕТ:» / «ОЧКИ:» */

void plat_score(u16 score) {
    put_hex2(SCORE_X + 2, STATUS_Y, (u8)score);
    put_hex2(SCORE_X, STATUS_Y, (u8)(score >> 8));
}

void plat_status_game(u16 score, u8 floor, u8 tries, u8 level) {
    u8 x = put_str(STATUS_X, STATUS_Y, "СЧЕТ:");
    x = put_hex2(x, STATUS_Y, (u8)(score >> 8));
    x = put_hex2(x, STATUS_Y, (u8)score);
    x = put_str(x, STATUS_Y, " ЭТАЖ:");
    x = put_dec2(x, STATUS_Y, floor);
    x = put_str(x, STATUS_Y, " П:");
    x = put_dec2(x, STATUS_Y, tries);
    x = put_str(x, STATUS_Y, " У:");
    put_dec2(x, STATUS_Y, level);
}

/* ------------------------------------------------------------------------ */
/* Клавиши и помощь. Советские машины -- по русским буквам, как у всех      */
/* (plat_keys.h); ZX Spectrum -- правый джойстик Синклера и свои клавиши.     */
/* Коды -- <conio.h>: стрелки 08h, 18h, 19h, 1Ah, буквы заглавные.          */
/* ------------------------------------------------------------------------ */
#if defined(X80_TARGET_ZX) || defined(X80_TARGET_ZX128)
#define ZX 1
/* ZX: 6 7 8 9 -- влево, вправо, вниз, вверх (Sinclair 1, он же правый),
 * 0 или Z -- огонь влево, пробел или X -- огонь вправо, Enter -- игра, N и M --
 * уровень -1 и +1, BREAK (CAPS SHIFT + пробел) -- конец игры и выход в Бейсик,
 * H -- помощь. Стрелки (CAPS SHIFT + 5..8) -- тоже движение. */
#define DEMO_MENU " H-ПОМОЩЬ ENTER"
static const struct help_line help[] = {
    { 9, 0, "З О О П А Р К" },
    { 1, 1, "------------------------------" },
    { 2, 3, "ИГРА ............... <ENTER>" },
    { 2, 5, "ВЛЕВО / ВПРАВО ..... <6>/<7>" },
    { 2, 7, "ВНИЗ / ВВЕРХ ....... <8>/<9>" },
    { 2, 9, "ОГОНЬ ВЛЕВО ........ <0>/<Z>" },
    { 2, 11, "ОГОНЬ ВПРАВО ... <SPACE>/<X>" },
    { 2, 13, "УРОВЕНЬ -1 / +1 .... <N>/<M>" },
    { 2, 15, "КОНЕЦ ИГРЫ, ВЫХОД .. <BREAK>" },
    { 2, 17, "ПОМОЩЬ ................. <H>" },
    { 3, 19, "ФИЛИППОВ (ПРОГРАММА)," },
    { 3, 21, "ПЕРЕВЕРЗЕВ (МУЛЬТИПЛИКАЦИЯ)," },
    { 3, 23, "1988" },
};
#define HELP_N (sizeof help / sizeof help[0])
#elif defined(X80_TARGET_MSX)
/* MSX: клавиатура латинская (международная раскладка), русских букв на ней нет:
 * стрелки, Z и X -- огонь влево и вправо, N и M -- уровень -1 и +1, ESC -- конец
 * игры, H -- помощь, пробел -- игра. Выйти некуда: картридж. */
#define MSX 1
#define DEMO_MENU " H-ПОМОЩЬ ПРОБЕЛ"
static const struct help_line help[] = {
    { 9, 0, "З О О П А Р К" },
    { 1, 1, "------------------------------" },
    { 2, 3, "ИГРА .............. <ПРОБЕЛ>" },
    { 2, 5, "ДВИЖЕНИЕ ......... <СТРЕЛКИ>" },
    { 2, 7, "ОГОНЬ ВЛЕВО ............ <Z>" },
    { 2, 9, "ОГОНЬ ВПРАВО ........... <X>" },
    { 2, 11, "УРОВЕНЬ -1 / +1 .... <N>/<M>" },
    { 2, 13, "КОНЕЦ ИГРЫ ........... <ESC>" },
    { 2, 15, "ПОМОЩЬ ................. <H>" },
    { 3, 19, "ФИЛИППОВ (ПРОГРАММА)," },
    { 3, 21, "ПЕРЕВЕРЗЕВ (МУЛЬТИПЛИКАЦИЯ)," },
    { 3, 23, "1988" },
};
#define HELP_N (sizeof help / sizeof help[0])
#elif defined(X80_TARGET_SMS)
/* Master System: джойпад, коды <conio.h> (sms.h): крестовина -- стрелки, кнопка 1 --
 * '\n', кнопка 2 -- пробел, Pause -- ESC. Огонь -- кнопки, конец игры -- Pause, в демо
 * кнопка -- игра, Pause -- помощь. Уровня с джойпада нет. */
#define SMS 1
#define DEMO_MENU " 1-ИГРА P-ПОМОЩЬ"
static const struct help_line help[] = {
    { 9, 0, "З О О П А Р К" },
    { 1, 1, "------------------------------" },
    { 2, 3, "ИГРА ............ <КНОПКА 1>" },
    { 2, 5, "ДВИЖЕНИЕ ...... <КРЕСТОВИНА>" },
    { 2, 7, "ОГОНЬ ВЛЕВО ..... <КНОПКА 1>" },
    { 2, 9, "ОГОНЬ ВПРАВО .... <КНОПКА 2>" },
    { 2, 11, "КОНЕЦ ИГРЫ ......... <PAUSE>" },
    { 2, 13, "ПОМОЩЬ (В ДЕМО) .... <PAUSE>" },
    { 3, 19, "ФИЛИППОВ (ПРОГРАММА)," },
    { 3, 21, "ПЕРЕВЕРЗЕВ (МУЛЬТИПЛИКАЦИЯ)," },
    { 3, 23, "1988" },
};
#define HELP_N (sizeof help / sizeof help[0])
#else
#define DEMO_MENU KEYS_DEMO_MENU
#define help keys_help
#define HELP_N KEYS_HELP_N
#endif

void plat_status_demo(u16 score) {
    u8 x = put_str(STATUS_X, STATUS_Y, "ОЧКИ:");
    x = put_hex2(x, STATUS_Y, (u8)(score >> 8));
    x = put_hex2(x, STATUS_Y, (u8)score);
    put_str(x, STATUS_Y, DEMO_MENU);
}

void plat_help(void) {
    cls();
    for (u8 i = 0; i < HELP_N; i++) put_str(help[i].x, help[i].y, help[i].s);
    zoo_tile_at_cell(ZOO_FIELD_ROWS - 1, gfx + GFX_MISC);  /* знак (C) слева от «1988» */
    plat_getch();
}

u8 plat_inkey(void) {
    int k = con_inkey();
    return k < 0 ? 0xFF : (u8)k;
}

/* Как C803h: дождаться, пока отпустят прежнюю, и нажатия новой. */
u8 plat_getch(void) {
    flush();
    u8 k;
    while (plat_inkey() != 0xFF) {}
    while ((k = plat_inkey()) == 0xFF) {}
    return k;
}

u8 plat_key_index(u8 k) {
#ifdef ZX
    switch (k) {
    case '6': case 0x08: return 1;
    case '7': case 0x18: return 2;
    case '9': case 0x19: return 3;
    case '8': case 0x1A: return 4;
    case '0': case 'Z': case 'z': return 5;
    case ' ': case 'X': case 'x': return 6;
    case 'N': case 'n': case '-': return 7;
    case 'M': case 'm': case '+': return 8;
    case 0x1B: return 9;                            /* BREAK */
    }
    return 0;
#elif defined(MSX)
    switch (k) {
    case 0x08: return 1;
    case 0x18: return 2;
    case 0x19: return 3;
    case 0x1A: return 4;
    case 'Z': case 'z': return 5;
    case 'X': case 'x': return 6;
    case 'N': case 'n': case '-': return 7;
    case 'M': case 'm': case '+': return 8;
    case 0x1B: return 9;
    }
    return 0;
#elif defined(SMS)
    switch (k) {
    case 0x08: return 1;
    case 0x18: return 2;
    case 0x19: return 3;
    case 0x1A: return 4;
    case '\n': return 5;
    case ' ': return 6;
    case 0x1B: return 9;
    }
    return 0;
#else
    return keys_index(k);
#endif
}

u8 plat_pause_map(u8 k) { return k; }

u8 plat_demo_key(u8 k) {
#ifdef ZX
    if (k == 0x1B) return 1;                        /* BREAK -- в Бейсик */
    if (k == 'H' || k == 'h') return 2;
    if (k == '\n') return 3;                        /* Enter */
    return 0;
#elif defined(MSX)
    if (k == 'H' || k == 'h') return 2;
    if (k == ' ') return 3;
    return 0;
#elif defined(SMS)
    if (k == 0x1B) return 2;                        /* Pause -- помощь */
    if (k == '\n' || k == ' ') return 3;
    return 0;
#else
    return keys_demo(k);
#endif
}

void plat_exit(void) {
    cls();
    flush();
    hw_exit();
}

/* Сигнал оригинала (C170h, 8FF1h = FF30h): 255 периодов по ~1545 тактов при
 * 2 МГц -- 1294 Гц, 0,197 с. */
void plat_beep(void) {
    flush();
    hw_beep();
}

void plat_init(void) {
    hw_init();
    cls();
}

/* ------------------------------------------------------------------------ */
/* Задержка такта                                                           */
/* ------------------------------------------------------------------------ */
/* DELAY оригинала -- (delay_hi << 8 | FFh) проходов по 24 такта при 2 МГц.
 * Здесь: сначала перенос изменившегося на экран (это часть работы такта),
 * затем столько проходов по 24 такта этой машины, сколько даёт её
 * множитель HW_DELAY_MUL / 256 (скорость машины к «Специалисту»), минус
 * HW_DELAY_SUB -- поправка на то, что работа такта здесь дольше (замерено,
 * hw_*.c). */
__attribute__((used, noinline)) void zoo_delay(void) {
    flush();
    unsigned long n = ((unsigned long)((u16)delay_hi << 8 | 0xFF) * HW_DELAY_MUL) >> 8;
    n = n > HW_DELAY_SUB ? n - HW_DELAY_SUB : 1;
    while (n > 0x8000) {
        __builtin_x80_delay_loop(0x8000);
        n -= 0x8000;
    }
    __builtin_x80_delay_loop((u16)n);
}
