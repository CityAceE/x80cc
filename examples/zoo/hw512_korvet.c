/* hw512_korvet.c -- ПК8020 «Корвет» для mon_soft.c: экран 512x256, экран
 * «Специалиста» 384x256 -- точка в точку, по середине (столбцы байтов 8..55, 64
 * точки слева и справа). Белое (цвет 7) на чёрном.
 *
 * Графика пишется в окне C000h (kv_gfx_on .. kv_gfx_off, прерывания закрыты):
 * байт -- 8 точек строки, KV_GFX(x8, y); запись в цветном режиме красит единицы
 * байта цветом регистра (KV_COLOR_REG), нули не трогает. Поэтому кусок пишется
 * дважды: точки белым, потом их дополнение чёрным.
 */
#include "hw512.h"
#include <korvet.h>

#define KLEFT 8                         /* первый столбец байтов: (512 - 384) / 2 / 8 */

void hw512_init(void) {
    kv_gfx_cls(KV_BLACK);
    kv_frames_start();
}

void hw512_begin(void) { kv_gfx_on(); }
void hw512_end(void) { kv_gfx_off(); }

#define ROW(k, op)                                                      \
    {                                                                   \
        scr[(k) * 64] = op src[k];                                      \
        scr[(k) * 64 + 1] = op src[256 + (k)];                          \
    }

/* Кусок: 8 строк двух столбцов «Специалиста» -> два байта строки «Корвета». */
void hw512_unit(u8 vc, u8 band, const u8 *src) {
    volatile u8 *scr = &KV_GFX(KLEFT + vc * 2, band * 8);
    KV_COLOR_REG = KV_PAINT(KV_WHITE);
    ROW(0, ) ROW(1, ) ROW(2, ) ROW(3, ) ROW(4, ) ROW(5, ) ROW(6, ) ROW(7, )
    KV_COLOR_REG = KV_PAINT(KV_BLACK);
    ROW(0, ~) ROW(1, ~) ROW(2, ~) ROW(3, ~) ROW(4, ~) ROW(5, ~) ROW(6, ~) ROW(7, ~)
}

u16 hw512_frames(void) { return kv_frames; }
void hw512_idle(void) { __asm__ volatile("HALT"); }

/* Таймер: 2 000 000 / 1546 = 1294 Гц, 10 кадров (0,2 с). */
void hw512_beep(void) {
    kv_sound(1546);
    kv_wait(10);
    kv_quiet();
}

void hw512_halt(void) {
    __asm__ volatile("DI");
    for (;;) {}
}
