/* hw_vector.c -- «Вектор-06Ц» для plat_gfx256.c: экран 256x256, поле 256x192
 * опущено на 4 знакоместа (по середине). Рисуется одна плоскость (8000h), все
 * ненулевые цвета палитры белые. Звук -- таймер. */
#include "hw.h"
#include <vector06c.h>

#define HW_TOP 4

static const u8 palette[16] = {
    0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
};

void hw_init(void) { vc_init(palette); }

/* Адреса плоскости идут вверх по экрану: верхняя строка знакоместа -- старший
 * адрес. */
void hw_cell(u8 x, u8 y, const u8 *src) {
    u8 *p = (u8 *)(0x8000u + ((u16)x << 8) + 255u - (u8)((y + HW_TOP) * 8));
    for (u8 r = 8; r; r--) *p-- = *src++;
}

/* 1 500 000 / 1159 = 1294 Гц, 10 кадров. */
void hw_beep(void) {
    vc_tone(1159);
    vc_wait(10);
    vc_silence();
}

void hw_exit(void) {
    __asm__ volatile("DI");
    for (;;) {}
}
