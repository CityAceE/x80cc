/* plat_spec.c -- машина «Специалист»: экран -- видео-ОЗУ 9000h, текст, клавиши и
 * звук -- подпрограммы ПЗУ монитора, как у оригинала (disasm/zoo.asm).
 * Собирается с zoo.c для --target=specialist (tools/build_c.py).
 *
 * Клавиши и экран помощи -- общие для советских машин (plat_keys.h): пробел,
 * стрелки, Я и Ч -- огонь, Б и Ю -- уровень, К, П, В. С -DZOO_ORIGINAL_KEYS --
 * авторские (таблица KEYS, экран помощи и строка демо оригинала): так
 * собирается образ для сверки с оригиналом (tools/compare_c.py).
 *
 * На машинах без ПЗУ «Специалиста» («Вектор-06Ц» в режиме 512x256,
 * mon_soft.c + hw512_*.c) этот же файл зовёт Си-копии подпрограмм Монитора
 * (mon_soft.h): игра там та же, что здесь, и экран тот же точка в точку.
 *
 * С -DZOO_SMALL (--target=spec256) -- поле 16x12 лабиринтов для узких экранов,
 * как у машин 256 точек: посередине экрана 384x256 (PLAT_SCREEN = 9820h: 64
 * точки слева, 32 сверху), строка состояния -- в нижней половине пола поля,
 * правее фигурок жизней, короткая, как у них. */
#include "plat.h"
#include "zoo_data.h"
#include "plat_keys.h"

/* ------------------------------------------------------------------------ */
/* ПЗУ монитора: вызовы по адресам, со своими регистрами ([[x80::at]]).    */
/* Что каждая подпрограмма сохраняет -- по дизассемблированному ПЗУ        */
/* (disasm/rom_c000.asm): вывод символа портит C (код 0Ah при прокрутке    */
/* становится 1Ah), вывод строки -- HL и C, остальные сохраняют BC, DE, HL. */
/* ------------------------------------------------------------------------ */
#ifdef X80_TARGET_SPECIALIST
[[x80::at(0xC809), x80::args("c"), x80::preserves("de,hl")]] void rom_putch(char c);
[[x80::at(0xCE1D), x80::args("hl"), x80::preserves("de")]] void rom_puts(const char *s);
[[x80::at(0xCC6C), x80::args("hl"), x80::preserves("bc,de,hl")]] void rom_prhex4(u16 v);
[[x80::at(0xCE9D), x80::args("a"), x80::preserves("bc,de,hl")]] void rom_prhex2(u8 v);
[[x80::at(0xC803), x80::ret("a"), x80::preserves("bc,de,hl")]] u8 rom_getch(void);
[[x80::at(0xC812), x80::ret("a"), x80::preserves("bc,de,hl")]] u8 rom_inkey(void);
[[x80::at(0xC170), x80::preserves("bc,de,hl")]] void rom_beep(void);
[[x80::at(0xC84B)]] void rom_monitor(void);     /* не возвращается */

#define MON_BEEP (*(volatile u16 *)0x8FF1)     /* параметры сигнала rom_beep */
#define MON_CURSOR (*(volatile u16 *)0x8FFC)   /* позиция курсора монитора */

#ifdef ZOO_SMALL
void plat_init(void) { rom_putch(0x1F); }      /* поле не во весь экран: снизу и по бокам пусто */
#else
void plat_init(void) {}
#endif
#else
#include "mon_soft.h"                   /* Монитор на Си (mon_soft.c) */

void plat_init(void) { mon_init(); }
#endif

/* GOTOXY: курсор монитора в столбец col (0..63), строку row (1..25). */
static void gotoxy(u8 col, u8 row) {
    if (row == 0 || row >= 0x1A) return;
    MON_CURSOR = ((u16)(u8)((col & 0x3F) * 3) << 8) | (u8)(row * 10 + 3);
}

/* PRINT_DEC2: число 0..99 двумя десятичными цифрами. */
static void print_dec2(u8 v) {
    rom_prhex2((u8)(((v / 10) % 10) << 4 | v % 10));
}

/* Строка состояния: у авторов -- столбец 10 строки 25 (нижние 8 строк точек
 * пола поля 24x16). На поле 16x12 -- строка 22 (точки 216..223 -- низ пола,
 * поле опущено на 32), столбец 17 (x = 102: правее двух фигурок жизней). */
#ifdef ZOO_SMALL
#define STATUS_COL 17
#define STATUS_ROW 22
#else
#define STATUS_COL 10
#define STATUS_ROW 25
#endif

/* ADD_SCORE: показать счёт. */
void plat_score(u16 score) {
    gotoxy(STATUS_COL + 5, STATUS_ROW);
    rom_prhex4(score);
}

/* STATUS_DRAW: строка состояния игры. */
void plat_status_game(u16 score, u8 floor, u8 tries, u8 level) {
    gotoxy(STATUS_COL, STATUS_ROW);
#ifdef ZOO_SMALL
    /* короткая, как на машинах 256 точек: «СЧЕТ:0000 ЭТАЖ:00 П:25 У:12» */
    rom_puts("СЧЕТ:");
    rom_prhex4(score);                  /* с пробелом после цифр */
    rom_puts("ЭТАЖ:");
    print_dec2(floor);
    rom_puts(" П:");
    print_dec2(tries);
    rom_puts(" У:");
    print_dec2(level);
#else
    rom_puts(str_score);
    rom_prhex4(score);
    rom_puts(str_floor);
    print_dec2(floor);
    rom_puts(str_tries);
    print_dec2(tries);
    rom_puts(str_level);
    print_dec2(level);
#endif
}

/* DEMO_STATUS: строка состояния демо. */
void plat_status_demo(u16 score) {
    gotoxy(STATUS_COL, STATUS_ROW);
#ifdef ZOO_ORIGINAL_KEYS
    rom_puts(str_demo_score);
    rom_prhex4(score);
    rom_puts(str_demo_menu);
#else
    rom_puts("ОЧКИ:");
    rom_prhex4(score);                  /* с пробелом после цифр */
    rom_puts(KEYS_DEMO_MENU_WIDE);
#endif
}

#ifdef ZOO_ORIGINAL_KEYS
/* HELP: экран с описанием клавиш, ждёт нажатия. */
void plat_help(void) {
    static const struct { u8 col, row; const char *s; } lines[] = {
        { 0x15, 3, str_help_title }, { 0x14, 4, str_help_move },
        { 0x23, 7, str_help_fire1 }, { 0x28, 8, str_help_fire2 },
        { 0x23, 9, str_help_fire3 }, { 0x25, 11, str_help_fire4 },
        { 0x26, 12, str_help_fire5 }, { 0x25, 16, str_help_level1 },
        { 0x25, 17, str_help_level2 }, { 0x23, 19, str_help_level3 },
        { 0x26, 20, str_help_level4 },
    };
    rom_putch(0x1F);
    for (u8 i = 0; i < sizeof lines / sizeof lines[0]; i++) {
        gotoxy(lines[i].col, lines[i].row);
        rom_puts(lines[i].s);
    }
    zoo_tile_at_cell(15, gfx + GFX_MISC);           /* знак (C) */
    gotoxy(3, 25);
    rom_puts(str_authors);
    rom_getch();
}
#else
/* HELP: общий экран помощи (plat_keys.h) -- 32 знака посередине 64, строки
 * 1..24; знак (C) -- слева от «1988» (клетка: столбец 6, строка 15). */
void plat_help(void) {
    rom_putch(0x1F);
    for (u8 i = 0; i < KEYS_HELP_N; i++) {
        gotoxy((u8)(keys_help[i].x + 16), (u8)(keys_help[i].y + 1));
        rom_puts(keys_help[i].s);
    }
#ifdef ZOO_SMALL
    /* экран -- от 9820h (столбец 8, строка 32): клетка 2Dh -- столбец 12, строка 240 */
    zoo_tile_at_cell(0x2D, gfx + GFX_MISC);
    rom_getch();
    rom_putch(0x1F);                    /* поле не закроет помощь целиком */
#else
    zoo_tile_at_cell(6 * 16 + 15, gfx + GFX_MISC);
    rom_getch();
#endif
}
#endif

u8 plat_inkey(void) { return rom_inkey(); }
u8 plat_getch(void) { return rom_getch(); }

#ifdef ZOO_ORIGINAL_KEYS
/* FIND: номер клавиши в списке keys (с 1) или 0. */
u8 plat_key_index(u8 k) {
    for (u8 i = 1; i <= keys[0]; i++)
        if (keys[i] == k) return i;
    return 0;
}

u8 plat_pause_map(u8 k) {
    if (k == '=') k = '-';
    if (k == '+') k = ';';
    return k;
}

/* DEMO_KEYS: <E> -- в Монитор, <H> -- справка, пробел -- игра. */
u8 plat_demo_key(u8 k) {
    if (k == 'e') return 1;
    if (k == 'h') return 2;
    if (k == ' ') return 3;
    return 0;
}
#else
u8 plat_key_index(u8 k) { return keys_index(k); }
u8 plat_pause_map(u8 k) { return k; }
u8 plat_demo_key(u8 k) { return keys_demo(k); }
#endif

void plat_exit(void) {
    rom_putch(0x1F);
    rom_monitor();
}

void plat_beep(void) {
    MON_BEEP = 0xFF30;
    rom_beep();
}

/* DELAY оригинала: счётчик (delay_hi << 8) | 0FFh вниз до нуля, 24 такта на проход. Отдельной
 * функцией -- на её вход харнесс сравнения ставит шаги. */
#ifdef X80_TARGET_SPECIALIST
__attribute__((used, noinline)) void zoo_delay(void) { __builtin_x80_delay_loop((u16)delay_hi << 8 | 0xFF); }
#else
__attribute__((used, noinline)) void zoo_delay(void) { mon_delay(); }
#endif
