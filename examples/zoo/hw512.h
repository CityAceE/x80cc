/* hw512.h -- что mon_soft.c берёт у машины с экраном 512 точек в ширину, где
 * экран «Специалиста» 384x256 помещается точка в точку, по середине: «Вектор-06Ц»
 * в режиме 512x256 (hw512_vector.c), ПК8020 «Корвет» (hw512_korvet.c).
 *
 * Перенос -- кусками: два столбца «Специалиста» (16 точек) на 8 строк. vc --
 * номер пары столбцов 0..23, band -- полоса строк 0..31, src -- левый столбец
 * куска в теневом буфере (правый -- src + 256), 8 строк подряд.
 */
#ifndef ZOO_HW512_H
#define ZOO_HW512_H

#include "plat.h"

void hw512_init(void);                  /* экран чёрный, звук тихо, кадры считаются */
void hw512_begin(void);                 /* перед переносом кусков (у «Корвета» -- окно графики) */
void hw512_unit(u8 vc, u8 band, const u8 *src);
void hw512_end(void);
u16 hw512_frames(void);                 /* кадры, 50 в секунду */
void hw512_idle(void);                  /* ждать прерывания (HALT) */
void hw512_beep(void);                  /* ~1294 Гц, ~0,2 с */
void hw512_halt(void);                  /* выход: процессор стоит */

/* Задержка такта (mon_soft.c, mon_delay): проходов = (delay_hi << 8 | FFh) *
 * MUL / 256 - SUB. Замерено tools/emu80_speed.py: эталон -- «Специалист» с тем
 * же полем (build/zoo_c.rks или build/zoo_spec256.rks), docs/05-platforms.md. */
#if defined(HW512_DELAY_MUL)            /* задано при сборке: замер */
#elif defined(X80_TARGET_VECTOR)
#define HW512_DELAY_MUL 281u            /* проход 10,93 мкс (3 МГц, такты по 4, кадр; x80cc r1720) */
#define HW512_DELAY_SUB 1584u           /* работа шага 23,4 мс против 6,4 у «Специалиста»: уровень 1 не догнать */
#elif defined(X80_TARGET_KORVET) && defined(ZOO_SMALL)
#define HW512_DELAY_MUL 319u            /* проход 9,64 мкс (2,5 МГц) */
#define HW512_DELAY_SUB 1045u           /* работа шага 15,2 мс против 5,6 у «Специалиста» 16x12 */
#elif defined(X80_TARGET_KORVET)
#define HW512_DELAY_MUL 319u            /* проход 9,64 мкс (2,5 МГц) */
#define HW512_DELAY_SUB 1279u           /* работа шага 18,2 мс против 6,4 у «Специалиста» */
#endif

#endif
