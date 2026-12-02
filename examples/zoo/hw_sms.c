/* hw_sms.c -- Sega Master System для plat_gfx256.c (--target=sms).
 *
 * Памяти у приставки 8 КБ, а теневой буфер -- 8 КБ сам по себе. Поэтому он -- в ОЗУ
 * картриджа: маппер Sega включает его на 8000h-BFFFh записью 08h в FFFCh (так у
 * эмуляторов и флеш-картриджей; у простого картриджа на 32 КБ ОЗУ нет). Буфер --
 * 8000h-9FFFh (сборка с -DZOO_SHADOW_AT=0x8000), таблицы ниже -- A000h-BB3Fh.
 *
 * Экран -- 32x24 клетки, у каждой -- плитка из 448, а клеток 768. Плитки делятся:
 * клетки с одинаковым узором показывают одну, найденную по хешу узора; у каждой
 * плитки -- счёт клеток с ней, и плитка без клеток возвращается в свободные. Пустая
 * клетка -- плитка 0. Узор белый на чёрном (цвет 7 палитры кода запуска).
 */
#include "hw.h"
#include <sms.h>

#define CART_RAM_CONTROL (*(volatile u8 *)0xFFFCu)

enum { NTILES = 448, NCELLS = 32 * 24 };
#define HEAD ((u16 *)0xA000u) /* 256 цепочек плиток по хешу узора */
#define NEXT ((u16 *)0xA200u) /* следующая в цепочке (у свободной -- следующая свободная) */
#define REFS ((u8 *)0xA580u)  /* сколько клеток её показывают */
#define PATS ((u8 *)0xA740u)  /* узор каждой, 8 байт */
#define CELL ((u16 *)0xB540u) /* плитка каждой клетки */

static u16 free_head;

static u8 hash(const u8 *p) {
    u8 h = 0;
    for (u8 i = 0; i < 8; i++) h = (u8)((h << 1 | h >> 7) ^ p[i]);
    return h;
}

static bool same(const u8 *a, const u8 *b) {
    for (u8 i = 0; i < 8; i++)
        if (a[i] != b[i]) return false;
    return true;
}

void hw_init(void) {
    CART_RAM_CONTROL = 0x08;
    for (u16 i = 0; i < 256; i++) HEAD[i] = 0;
    for (u16 t = 1; t < NTILES; t++) {
        NEXT[t] = t + 1 < NTILES ? t + 1 : 0;
        REFS[t] = 0;
    }
    free_head = 1;
    for (u16 i = 0; i < NCELLS; i++) CELL[i] = 0;
    sms_cls();
}

void hw_cell(u8 x, u8 y, const u8 *src) {
    u16 at = (u16)y * 32u + x, old = CELL[at], t = 0;
    bool blank = true;
    for (u8 i = 0; i < 8; i++)
        if (src[i]) blank = false;
    if (!blank) {
        u8 h = hash(src);
        for (t = HEAD[h]; t; t = NEXT[t])
            if (same(PATS + t * 8u, src)) break;
        if (!t && free_head) {              /* новый узор: свободная плитка */
            t = free_head;
            free_head = NEXT[t];
            for (u8 i = 0; i < 8; i++) PATS[t * 8u + i] = src[i];
            NEXT[t] = HEAD[h];
            HEAD[h] = t;
            sms_tile_shape(t, src, SMS_WHITE, SMS_BLACK);
        }
    }
    if (t == old) return;
    if (t) REFS[t]++;
    CELL[at] = t;
    sms_cell(x, y, t);
    if (old && !--REFS[old]) {              /* больше не показана: в свободные */
        u16 *p = &HEAD[hash(PATS + old * 8u)];
        while (*p != old) p = &NEXT[*p];
        *p = NEXT[old];
        NEXT[old] = free_head;
        free_head = old;
    }
}

/* 1294 Гц -- тон 3579545 / (32 * 86) -- 0,2 с: 12 кадров по 60 Гц. */
void hw_beep(void) {
    sms_tone(0, 86, 15);
    sms_wait(12);
    sms_tone(0, 86, 0);
}

/* Системы, куда выйти, у приставки нет: картридж заново. */
void hw_exit(void) { __asm__ volatile("DI\n JP 0"); }
