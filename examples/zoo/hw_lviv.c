/* hw_lviv.c -- «Львов» для plat_gfx256.c: экран 256x256 в четыре цвета, поле
 * 256x192 опущено на 4 знакоместа; белое (код 3 палитры LV_PAL_RCW) на
 * чёрном. Звук -- бит 0 порта C2h. Прерываний и таймера нет. */
#include "hw.h"
#include <lviv.h>

#define HW_TOP 4

/* Строка точек d -- два байта экрана: точки кода 3 -- полубайт и в старшей, и в
 * младшей половине байта. Таблицей (сдвиги на 4 у 8080 -- по биту): rows[d] --
 * левый байт, rows[256 + d] -- правый; по странице, так что адрес -- страница
 * таблицы и d. */
alignas(256) static u8 rows[512];

void hw_init(void) {
    u8 d = 0;
    do {
        rows[d] = (u8)((d & 0xF0) | (d >> 4));
        rows[256 + d] = (u8)((d << 4) | (d & 0x0F));
    } while (++d);
    lv_init(LV_PAL_RCW);
}

/* Знакоместо через буфер выше 8000h (lv_cell читает его при открытом экране).
 * Строки -- по одной, с постоянными адресами в буфере: циклом x80cc не хватает
 * регистров 8080 на два указателя, байт и счётчик (~550 тактов на строку). */
static u8 cell_buf[16];

#define ROW(i)                                      {                                                   u8 d = src[i];                                  cell_buf[2 * (i)] = rows[d];                    cell_buf[2 * (i) + 1] = rows[256 + d];      }

void hw_cell(u8 x, u8 y, const u8 *src) {
    ROW(0) ROW(1) ROW(2) ROW(3) ROW(4) ROW(5) ROW(6) ROW(7)
    lv_cell(x, (u8)(y + HW_TOP), cell_buf);
}

/* 255 периодов по ~773 мкс (1294 Гц), 0,197 с, как у оригинала: полупериод --
 * 21 проход задержки по 17 мкс (замерено в Emu80) и ~30 мкс на OUT и счётчик. */
#define HW_BEEP_LOOPS 21
void hw_beep(void) {
    for (u8 i = 255; i; i--) {
        __asm__ volatile("OUT (0C3H),A" : : "a"((u8)1));
        __builtin_x80_delay_loop(HW_BEEP_LOOPS);
        __asm__ volatile("OUT (0C3H),A" : : "a"((u8)0));
        __builtin_x80_delay_loop(HW_BEEP_LOOPS);
    }
}

void hw_exit(void) {
    for (;;) {}
}
