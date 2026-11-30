/* hw_zx.c -- ZX Spectrum 48/128 для plat_gfx256.c: экран 256x192 у 4000h, белое
 * на чёрном; звук -- бит 4 порта FEh. */
#include "hw.h"
#include <zx.h>

void hw_init(void) {
    zx_cls();
    u8 *a = (u8 *)0x5800u;
    for (u16 i = 0; i < 768; i++) a[i] = ZX_BRIGHT | zx_ink(ZX_WHITE);
}

void hw_cell(u8 x, u8 y, const u8 *src) {
    u8 *p = zx_cell_at(x, y);
    for (u8 r = 8; r; r--) {
        *p = *src++;
        p += 256;
    }
}

/* Полупериод 61 + 24 * 54 = 1357 тактов при 3,5 МГц -- 1290 Гц, 10 кадров. */
void hw_beep(void) { zx_beep((u8)(zx_frames + 10u), 54); }

/* В Бейсик: сброс по 0. */
void hw_exit(void) { __asm__ volatile("DI\n JP 0"); }
