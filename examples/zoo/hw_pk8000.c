/* hw_pk8000.c -- ПК8000 для plat_gfx256.c: графический экран 256x192 (pk_gfx),
 * белое на чёрном; звук -- бит 7 порта 82h. Прерываний нет. */
#include "hw.h"
#include <pk8000.h>

void hw_init(void) {
    pk_gfx();
    volatile u8 *c = PK_GFX_COLORS(0, 0);
    for (u16 i = 0; i < 24u * 256u; i++) c[i] = PK_WHITE;     /* точки белые, фон чёрный */
}

void hw_cell(u8 x, u8 y, const u8 *src) {
    volatile u8 *p = PK_GFX_DOTS(x, y);
    for (u8 r = 8; r; r--) *p++ = *src++;
}

/* 255 периодов по ~773 мкс (1294 Гц), 0,197 с, как у оригинала: полупериод --
 * 22 прохода задержки по 16 мкс (замерено в Emu80) и ~30 мкс на OUT и счётчик. */
#define HW_BEEP_LOOPS 22
void hw_beep(void) {
    for (u8 i = 255; i; i--) {
        __asm__ volatile("OUT (83H),A" : : "a"((u8)0x0F));
        __builtin_x80_delay_loop(HW_BEEP_LOOPS);
        __asm__ volatile("OUT (83H),A" : : "a"((u8)0x0E));
        __builtin_x80_delay_loop(HW_BEEP_LOOPS);
    }
}

void hw_exit(void) { pk_basic(); }
