/* hw512_vector.c -- «Вектор-06Ц» в режиме 512x256 для mon_soft.c: экран
 * «Специалиста» точка в точку, по середине (64 точки слева и справа).
 *
 * Режим 512 (vector06c.h, vc_mode512): точка 256-режима -- две; левая берёт
 * цвет из плоскостей C000h/E000h, правая -- из 8000h/A000h. Байт столбца
 * «Вектора» -- 8 таких пар = 16 точек: левые точки -- в плоскости C000h, правые
 * -- в 8000h. Байт «Специалиста» (8 точек) -- половина пар: его чётные точки
 * (биты 7, 5, 3, 1) -- в C000h, нечётные (6, 4, 2, 0) -- в 8000h. Палитра: все
 * ненулевые цвета белые. Строки плоскости идут вверх по экрану.
 */
#include "hw512.h"
#include <vector06c.h>

#define VLEFT 4                         /* первый столбец «Вектора»: (512 - 384) / 2 / 16 */

/* Байт «Специалиста» -> полубайты пар: чётные точки (в C000h) и нечётные
 * (в 8000h), в старшей половине байта столбца (левый столбец пары) и в младшей. */
alignas(256) static u8 even_hi[256];
alignas(256) static u8 even_lo[256];
alignas(256) static u8 odd_hi[256];
alignas(256) static u8 odd_lo[256];

static const u8 palette[16] = {
    0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
};

void hw512_init(void) {
    u8 b = 0;
    do {
        u8 e = (u8)((b >> 4 & 8) | (b >> 3 & 4) | (b >> 2 & 2) | (b >> 1 & 1));   /* биты 7, 5, 3, 1 */
        u8 o = (u8)((b >> 3 & 8) | (b >> 2 & 4) | (b >> 1 & 2) | (b & 1));        /* биты 6, 4, 2, 0 */
        even_hi[b] = (u8)(e << 4);
        even_lo[b] = e;
        odd_hi[b] = (u8)(o << 4);
        odd_lo[b] = o;
    } while (++b);
    vc_init(palette);
    vc_mode512(true);
}

void hw512_begin(void) {}
void hw512_end(void) {}

#define ROW(k)                                                          \
    {                                                                   \
        u8 a = src[k], b = src[256 + (k)];                              \
        scr[-(k)] = even_hi[a] | even_lo[b];                            \
        scr[-(k) - 0x4000] = odd_hi[a] | odd_lo[b];                     \
    }

/* Кусок: 8 строк двух столбцов «Специалиста» -> столбец «Вектора» в
 * плоскостях C000h и 8000h. */
void hw512_unit(u8 vc, u8 band, const u8 *src) {
    u8 *scr = (u8 *)(0xC000u + ((u16)(vc + VLEFT) << 8) + 255u - band * 8);
    ROW(0) ROW(1) ROW(2) ROW(3) ROW(4) ROW(5) ROW(6) ROW(7)
}

u16 hw512_frames(void) { return vc_frames; }
void hw512_idle(void) { __asm__ volatile("HALT"); }

/* Таймер: 1 500 000 / 1159 = 1294 Гц, 10 кадров. */
void hw512_beep(void) {
    vc_tone(1159);
    vc_wait(10);
    vc_silence();
}

void hw512_halt(void) {
    __asm__ volatile("DI");
    for (;;) {}
}
