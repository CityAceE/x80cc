/* mon_soft.c -- игра как на «Специалисте», на машине с экраном 512 точек в ширину:
 * plat_spec.c (поле 24x16 или 16x12, те же строка состояния, помощь, клавиши), а
 * подпрограммы Монитора, которыми он пользуется (mon_soft.h), -- здесь, на Си.
 * Экран «Специалиста» 384x256 переносится точка в точку, по середине (hw512.h:
 * «Вектор-06Ц» в режиме 512x256, ПК8020 «Корвет»).
 *
 * Игра и Монитор рисуют в теневой буфер с раскладкой экрана «Специалиста»: 48
 * столбцов по 8 точек, 256 байт каждый. Изменившиеся куски -- 16 точек (два
 * столбца) на 8 строк -- переносятся на экран машины перед задержкой такта и
 * перед ожиданием клавиши.
 */
#include "mon_soft.h"
#include "hw512.h"
#include "font_koi7.h"
#include <conio.h>

#define SCOLS 48                        /* столбцов экрана «Специалиста» */
#define UNITS (SCOLS / 2 * 32)          /* кусков 16x8: 24 пары столбцов на 32 полосы */

alignas(256) u8 plat_shadow[SCOLS * 256];
u16 mon_cursor = 0x0008;
u16 mon_beep;

/* ------------------------------------------------------------------------ */
/* Изменившиеся куски                                                       */
/* ------------------------------------------------------------------------ */
static u8 dirty_map[UNITS];             /* кусок: пара столбцов * 32 + полоса */
static u16 dirty_list[255];
static u8 dirty_n, dirty_all;

static void mark_unit(u16 i) {
    if (dirty_map[i]) return;
    dirty_map[i] = 1;
    if (dirty_n < sizeof dirty_list / sizeof dirty_list[0]) dirty_list[dirty_n++] = i;
    else dirty_all = 1;
}

static void mark(u8 col, u8 y) { mark_unit((u16)(col >> 1) << 5 | (y >> 3)); }

/* Тайл 16x16 по адресу scr буфера: столбцы col и col + 1, строки y..y + 15,
 * y кратно 8 -- две полосы. Чётный col -- одна пара столбцов (два куска),
 * нечётный (полушаг по горизонтали) -- две (четыре). */
void plat_dirty(u8 *scr) {
    u16 off = (u16)(scr - plat_shadow);
    u8 col = (u8)(off >> 8), y = (u8)off;
    u16 i = (u16)(col >> 1) << 5 | (y >> 3);
    mark_unit(i);
    mark_unit(i + 1);
    if (col & 1) {
        mark_unit(i + 32);
        mark_unit(i + 33);
    }
}

static void put_unit(u16 i) {
    u8 vc = (u8)(i >> 5), band = (u8)(i & 31);
    hw512_unit(vc, band, plat_shadow + ((u16)(vc * 2) << 8) + band * 8);
}

static void flush(void) {
    if (!dirty_all && !dirty_n) return;
    hw512_begin();
    if (dirty_all) {
        for (u16 i = 0; i < UNITS; i++) {
            put_unit(i);
            dirty_map[i] = 0;
        }
    } else {
        for (u8 n = 0; n < dirty_n; n++) {
            u16 i = dirty_list[n];
            put_unit(i);
            dirty_map[i] = 0;
        }
    }
    hw512_end();
    dirty_n = 0;
    dirty_all = 0;
}

/* ------------------------------------------------------------------------ */
/* Монитор: вывод знаков (disasm/rom_c000.asm, PUTCH C809h, PUTCH_RAW C037h)   */
/* ------------------------------------------------------------------------ */
/* Знак c в позицию курсора: 8 строк точек, нижняя -- младший байт курсора,
 * x = старший байт * 2. Знак ПЗУ -- 6 точек в битах 5-0 (в font_koi7 -- 6-1),
 * сдвигается в пару байтов столбцов x / 8 и x / 8 + 1: x mod 8 бывает 0, 2,
 * 4, 6 -- четыре сдвига постоянными (сдвиг на переменное число бит у x80cc --
 * вызов подпрограммы на каждую строку, экран помощи рисовался секунды). clear --
 * стереть точки знака (так ПЗУ рисует знак 7Fh -- сплошной), иначе -- XOR. */
static void glyph(u8 c, u8 clear) {
    u8 h = (u8)(mon_cursor >> 8), y = (u8)((u8)mon_cursor - 7);
    u8 col = h >> 2, at = h & 3, right = col < SCOLS - 1;
    const u8 *g = font_koi7 + (u16)(c - FONT_FIRST) * 8;
    u8 *p = plat_shadow + ((u16)col << 8) + y;
    for (u8 r = 0; r < 8; r++, p++) {
        u8 b = g[r], hi, lo;
        switch (at) {
        case 0: hi = (u8)(b << 1); lo = 0; break;
        case 1: hi = b >> 1; lo = 0; break;
        case 2: hi = b >> 3; lo = (u8)(b << 5); break;
        default: hi = b >> 5; lo = (u8)(b << 3); break;
        }
        if (clear) {
            p[0] &= (u8)~hi;
            if (right) p[256] &= (u8)~lo;
        } else {
            p[0] ^= hi;
            if (right) p[256] ^= lo;
        }
    }
    mark(col, y);
    mark(col, (u8)(y + 7));
    if (right) {
        mark((u8)(col + 1), y);
        mark((u8)(col + 1), (u8)(y + 7));
    }
}

static void cls(void) {
    for (u16 i = 0; i < sizeof plat_shadow; i++) plat_shadow[i] = 0;
    dirty_all = 1;
}

/* C809h: печатаемый знак -- сначала 7Fh (стереть место), шаг назад, знак (пробел
 * не рисуется), курсор на 6 точек вправо; 1Fh -- экран очистить, курсор в
 * начало. В конце строки -- на следующую (прокрутки ZOO не нужно). */
void rom_putch(char ch) {
    u8 c = (u8)ch;
    if (c == 0x1F) {
        cls();
        mon_cursor = 0x0008;
        return;
    }
    if (c < 0x20 || c >= FONT_FIRST + FONT_COUNT) return;
    if ((u8)(mon_cursor >> 8) >= 0xBE) mon_cursor = (u8)((u8)mon_cursor + 10);
    glyph(0x7F, 1);
    if (c != ' ') glyph(c, 0);
    mon_cursor += 0x0300;
}

void rom_puts(const char *s) {
    while (*s) rom_putch(*s++);
}

void rom_prhex2(u8 v) {
    static const char hex[] = "0123456789ABCDEF";
    rom_putch(hex[v >> 4]);
    rom_putch(hex[v & 15]);
}

/* CC6Ch: четыре цифры и пробел (LCE29). */
void rom_prhex4(u16 v) {
    rom_prhex2((u8)(v >> 8));
    rom_prhex2((u8)v);
    rom_putch(' ');
}

/* ------------------------------------------------------------------------ */
/* Клавиши, сигнал, выход                                                    */
/* ------------------------------------------------------------------------ */
u8 rom_inkey(void) {
    int k = con_inkey();
    return k < 0 ? 0xFF : (u8)k;
}

/* Курсор Монитора -- знак «_» по XOR на 2 строки точек ниже знака. */
static void cursor_toggle(void) {
    mon_cursor += 2;
    glyph('_', 0);
    mon_cursor -= 2;
}

/* Сигнал ПЗУ (C170h) с 8FF1h = FF30h: 255 периодов по ~773 мкс -- 1294 Гц,
 * 0,197 с. */
void rom_beep(void) {
    flush();
    hw512_beep();
}

/* C803h: дождаться, пока отпустят прежнюю клавишу, мигать курсором до
 * нажатия, убрать курсор, сигнал (ПЗУ подаёт его на каждое нажатие). */
u8 rom_getch(void) {
    u8 k, on = 0;
    flush();
    while (rom_inkey() != 0xFF) hw512_idle();
    for (;;) {
        cursor_toggle();
        on ^= 1;
        flush();
        u16 until = (u16)(hw512_frames() + 12);
        while ((k = rom_inkey()) == 0xFF && (int)(u16)(hw512_frames() - until) < 0) hw512_idle();
        if (k != 0xFF) break;
    }
    if (on) cursor_toggle();
    rom_beep();
    return k;
}

/* C84Bh -- в Монитор: здесь его нет, экран чёрный, процессор стоит. */
void rom_monitor(void) {
    flush();
    hw512_halt();
}

/* ------------------------------------------------------------------------ */
/* Начало и задержка такта                                                   */
/* ------------------------------------------------------------------------ */
void mon_init(void) {
    hw512_init();
    cls();
    flush();
}

/* DELAY оригинала -- (delay_hi << 8 | FFh) проходов по 24 такта при 2 МГц.
 * Здесь -- перенос изменившегося на экран и проходы этой машины: MUL / 256 --
 * длительность прохода «Специалиста» к её проходу, SUB -- лишняя работа такта
 * (перенос буфера), в проходах (hw512.h). */
void mon_delay(void) {
    flush();
    unsigned long n = ((unsigned long)((u16)delay_hi << 8 | 0xFF) * HW512_DELAY_MUL) >> 8;
    n = n > HW512_DELAY_SUB ? n - HW512_DELAY_SUB : 1;
    while (n > 0x8000) {
        __builtin_x80_delay_loop(0x8000);
        n -= 0x8000;
    }
    __builtin_x80_delay_loop((u16)n);
}
