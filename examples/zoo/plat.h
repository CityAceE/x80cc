/* plat.h -- что игра ZOO берёт у машины.
 *
 * Логика игры (zoo.c) одна на все машины. Рисует она, как оригинал на
 * «Специалисте»: экран по столбцам, 256 байт на столбец из 8 точек, тайл 16x16 --
 * две половины на +100h. На «Специалисте» это и есть экран (PLAT_SCREEN = 9000h);
 * на других машинах -- теневой буфер той же раскладки, из которого слой машины
 * переносит на свой экран изменившиеся клетки 8x8 (plat_gfx256.c).
 *
 * Поле -- ZOO_FIELD_COLS x ZOO_FIELD_ROWS клеток 16x16 (последняя строка -- пол
 * и строка состояния): на «Специалисте» авторские 24x16, на экранах 256 точек --
 * 16x12 (mazes/256x192, ZOO_SMALL).
 */
#ifndef ZOO_PLAT_H
#define ZOO_PLAT_H

typedef unsigned char u8;
typedef signed char s8;
#ifdef ZOO_HOST
typedef unsigned short u16;     /* tools/host: 16 бит, как на 8080 */
#else
typedef unsigned u16;
#endif

#if defined(X80_TARGET_SPECIALIST) && !defined(ZOO_SHADOW)
/* «Специалист»: экран -- видео-ОЗУ, текст и клавиши -- подпрограммы ПЗУ. Поле
 * 16x12 (ZOO_SMALL) -- посередине экрана 384x256: на 8 столбцов (64 точки)
 * правее и на 32 строки ниже. */
#ifdef ZOO_SMALL
#define PLAT_SCREEN 0x9820u
#else
#define PLAT_SCREEN 0x9000u
#endif
#define PLAT_DIRTY(scr) ((void)0)
#else
/* Остальные машины: теневой буфер 8 КБ (plat_gfx256.c), выровненный по
 * странице: по адресу ZOO_SHADOW_AT, который tools/build_c.py выбирает для
 * машины над стеком (--stack-top), или массивом. */
#ifdef ZOO_SHADOW_AT
#define plat_shadow ((u8 *)(ZOO_SHADOW_AT))
#define PLAT_SCREEN ((u16)(ZOO_SHADOW_AT))
#else
extern alignas(256) u8 plat_shadow[];
#endif
#if defined(ZOO_SHADOW_AT)
#elif defined(ZOO_HOST)
#define PLAT_SCREEN ((unsigned long long)plat_shadow)  /* tools/host: модель на ПК */
#elif defined(ZOO_MON_SOFT) && defined(ZOO_SMALL)
/* экран «Специалиста» в буфере (mon_soft.c), поле 16x12 -- посередине, как у
 * «Специалиста» с полем 16x12: на 8 столбцов правее и на 32 строки ниже */
#define PLAT_SCREEN ((u16)plat_shadow + 0x0820u)
#else
#define PLAT_SCREEN ((u16)plat_shadow)
#endif
void plat_dirty(u8 *scr);               /* тайл 16x16 по адресу scr изменился */
#define PLAT_DIRTY(scr) plat_dirty(scr)
#if !defined(ZOO_SMALL) && !defined(ZOO_BIG)
#define ZOO_SMALL
#endif
#endif

#ifdef ZOO_SMALL
#define ZOO_FIELD_COLS 16
#define ZOO_FIELD_ROWS 12
#else
#define ZOO_FIELD_COLS 24
#define ZOO_FIELD_ROWS 16
#endif

void plat_init(void);                   /* один раз, в начале main */

/* Строка состояния и справка. Числа -- как у оригинала: счёт BCD, этаж,
 * попытки и уровень двоичные (выводятся двумя десятичными цифрами). */
void plat_status_game(u16 score, u8 floor, u8 tries, u8 level);
void plat_status_demo(u16 score);
void plat_score(u16 score);             /* только счёт (ADD_SCORE) */
void plat_help(void);                   /* экран справки, ждёт клавишу */

/* Клавиши. plat_inkey -- нажатая сейчас, без ожидания, или 0FFh (C812h
 * «Специалиста»); plat_getch -- ждёт нажатия (C803h). */
u8 plat_inkey(void);
u8 plat_getch(void);
/* Номер клавиши игры, как в таблице KEYS оригинала: 1 влево, 2 вправо,
 * 3 вверх, 4 вниз, 5 прожечь влево, 6 прожечь вправо, 7 уровень -1,
 * 8 уровень +1, 9 конец игры; 0 -- другая клавиша. */
u8 plat_key_index(u8 k);
/* Клавиша, прочитанная в паузе после смены уровня, -- как её понимает игра
 * (у оригинала '=' -- это '-', '+' -- ';'). */
u8 plat_pause_map(u8 k);
/* Клавиша в демо: 1 -- выход (в Монитор), 2 -- справка, 3 -- игра, 0 -- нет. */
u8 plat_demo_key(u8 k);
void plat_exit(void);                   /* выход из игры (в Монитор, Бейсик) */

void plat_beep(void);                   /* сигнал в начале этажа */

/* Задержка такта: DELAY оригинала. delay_hi -- старший байт счётчика
 * (уровень * 4); на других машинах длительность пересчитана под их скорость.
 * Вход в zoo_delay -- точка, где харнессы сравнения снимают экран. */
extern u8 delay_hi;
void zoo_delay(void);

/* Из zoo.c: тайл 16x16 копированием в клетку поля (для справки). */
void zoo_tile_at_cell(u16 cell, const u8 *tile);

#endif
