/* hw_msx.c -- MSX для plat_gfx256.c: SCREEN 2, 256x192, белое на чёрном (у каждой
 * строки знакоместа -- свой байт цвета, здесь у всех один); звук -- PSG, канал A.
 * Прерывание кадра -- BIOS-а (клавиатура, JIFFY), картридж (--target=msx). */
#include "hw.h"
#include <msx.h>

void hw_init(void) {
    msx_gfx();
    msx_filvrm(0x2000u, 6144u, MSX_INK(MSX_WHITE, MSX_BLACK));   /* точки белые, фон чёрный */
}

void hw_cell(u8 x, u8 y, const u8 *src) {
    msx_vram_at(MSX_GFX_DOTS(x, y));
    for (u8 r = 8; r; r--) msx_vram_put(*src++);
}

/* 1294 Гц -- тон 1789773 / (16 * 86) -- 0,2 с: 10 кадров по 50 Гц (12 по 60). */
void hw_beep(void) {
    msx_tone(0, 86, 12);
    msx_wait(10);
    msx_quiet();
}

/* Системы, куда выйти, у картриджа нет: машина заново, с заставки картриджа. */
void hw_exit(void) { __asm__ volatile("DI\n JP 0"); }
