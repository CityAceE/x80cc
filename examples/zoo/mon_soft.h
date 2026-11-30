/* mon_soft.h -- подпрограммы Монитора «Специалиста», которыми пользуется ZOO, на Си:
 * для машин без его ПЗУ, где игра идёт как на «Специалисте» -- на его экране
 * 384x256 точка в точку (mon_soft.c; машины -- hw512.h: «Вектор-06Ц» в режиме 512x256, «Корвет»).
 *
 * plat_spec.c зовёт их теми же именами, что подпрограммы ПЗУ (rom_putch,
 * rom_puts...), и пишет курсор и параметры сигнала в MON_CURSOR и MON_BEEP --
 * здесь это переменные. Рисуют они, как ПЗУ (disasm/rom_c000.asm), в теневой
 * буфер раскладки экрана «Специалиста» (plat_shadow, 48 столбцов по 256 байт).
 */
#ifndef ZOO_MON_SOFT_H
#define ZOO_MON_SOFT_H

#include "plat.h"

extern u16 mon_cursor;          /* 8FFCh: младший байт -- нижняя строка точек знака, старший -- x / 2 */
extern u16 mon_beep;            /* 8FF1h: параметры сигнала (здесь не используются) */
#define MON_CURSOR mon_cursor
#define MON_BEEP mon_beep

void rom_putch(char c);         /* C809h: знак; 1Fh -- очистка экрана */
void rom_puts(const char *s);   /* CE1Dh */
void rom_prhex4(u16 v);         /* CC6Ch */
void rom_prhex2(u8 v);          /* CE9Dh */
u8 rom_getch(void);             /* C803h: курсор, ожидание нажатия, сигнал */
u8 rom_inkey(void);             /* C812h: нажатая сейчас или FFh */
void rom_beep(void);            /* C170h с 8FF1h = FF30h: 1294 Гц, 0,2 с */
void rom_monitor(void);         /* C84Bh: выход */
void mon_init(void);
void mon_delay(void);           /* задержка такта: перенос буфера на экран и пауза */

#endif
