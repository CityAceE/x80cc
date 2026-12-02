/* hw.h -- что plat_gfx256.c берёт у машины (hw_zx.c, hw_vector.c, hw_pk8000.c,
 * hw_lviv.c, hw_msx.c, hw_sms.c). Клавиши -- con_inkey() из <conio.h> x80cc, у всех машин одна.
 *
 * Скорость. Такт оригинала -- работа такта плюс DELAY: (delay_hi << 8 | FFh)
 * проходов по 24 такта процессора при 2 МГц. Здесь проходов
 *     n = (delay_hi << 8 | FFh) * HW_DELAY_MUL / 256 - HW_DELAY_SUB,
 * где HW_DELAY_MUL / 256 -- длительность прохода «Специалиста» к длительности
 * прохода этой машины (её частота, такты прохода, прерывания), а HW_DELAY_SUB --
 * на сколько проходов работа такта здесь дольше, чем у оригинала (перенос
 * теневого буфера на экран). Оба замерены в Emu80: средний полутакт демо на
 * уровне 12 -- как у оригинала (tools/emu80_speed.py, docs/05-platforms.md).
 */
#ifndef ZOO_HW_H
#define ZOO_HW_H

#include "plat.h"

void hw_init(void);                             /* экран чёрный, звук тихо */
/* Знакоместо (x, y) поля 32x24 из 8 байт src: верхняя строка первой,
 * старший бит -- левая точка. */
void hw_cell(u8 x, u8 y, const u8 *src);
void hw_beep(void);                             /* ~1294 Гц, ~0,197 с */
void hw_exit(void);                             /* в систему машины */

/* Замерено tools/emu80_speed.py (Emu80 4.0.571, демо mazes/256x192/demo.script,
 * 300 шагов, delay_hi 4, 24 и 48; эталон -- «Специалист» с полем 16x12,
 * build/zoo_spec256.rks: работа шага W = 5,67 мс, проход p = 12,000 мкс). Для
 * машины с проходом q и работой шага Wm: MUL = 256 * 12 / q, SUB = (Wm - 5,67 мс) / q.
 * Wm мерится сборкой с MUL = 256 (умножение -- сдвиг), а в настоящей сборке
 * умножение 32-битное, ~0,36 мс на шаг: к SUB добавлено ~0,36 мс / q.
 * Работа шага зависит от демо (сколько клеток перерисовывается): сменили
 * сценарий -- перемерить. */
#if defined(HW_DELAY_MUL)        /* задано при сборке: замер (tools/emu80_speed.py) */
#elif defined(X80_TARGET_ZX128)
#define HW_DELAY_MUL 440u       /* q = 6,98 мкс (3,5 МГц и прерывание кадра), Wm = 9,5 мс */
#define HW_DELAY_SUB 545u
#elif defined(X80_TARGET_ZX)
#define HW_DELAY_MUL 442u       /* q = 6,95 мкс, Wm = 9,4 мс */
#define HW_DELAY_SUB 537u
#elif defined(X80_TARGET_VECTOR)
#define HW_DELAY_MUL 281u       /* q = 10,93 мкс (3 МГц, такты по 4, кадр; x80cc r1720), Wm = 13,9 мс */
#define HW_DELAY_SUB 790u
#elif defined(X80_TARGET_PK8000)
#define HW_DELAY_MUL 192u       /* q = 16,0 мкс, Wm = 21,1 мс: уровень 1 ему не догнать */
#define HW_DELAY_SUB 990u
#elif defined(X80_TARGET_MSX)
/* Оценка, не замер (Emu80 не знает MSX): проход -- 24 такта Z80 и по такту ожидания на
 * каждую из 4 команд при 3,58 МГц, и прерывание BIOS -- q ~ 8,2 мкс; работа шага -- как у
 * ZX, ~9,4 мс. */
#define HW_DELAY_MUL 375u
#define HW_DELAY_SUB 455u
#elif defined(X80_TARGET_SMS)
/* Оценка, не замер: проход -- 24 такта при 3,58 МГц, q ~ 6,7 мкс; работа шага -- ~9,5 мс
 * (плитки ищутся по узору). */
#define HW_DELAY_MUL 458u
#define HW_DELAY_SUB 570u
#elif defined(X80_TARGET_LVIV)
#define HW_DELAY_MUL 181u       /* q = 16,97 мкс, Wm = 39,9 мс: уровни 1-2 ему не догнать */
#define HW_DELAY_SUB 2044u
#else                           /* «Специалист» с -DZOO_SHADOW: проверка слоя */
#define HW_DELAY_MUL 256u
#define HW_DELAY_SUB 0u
#endif

#endif
