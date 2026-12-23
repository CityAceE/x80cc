/* conio.h -- the console, the same names on every machine with a screen and a keyboard.
 *
 * A program that keeps to these and to printf and getchar builds for each of them as it is, with
 * no #ifdef: the Специалист, the Радио-86РК and its kin, the Вектор-06Ц, the Львов, the ZX
 * Spectrum, the ПК8000, the Корвет, the Океан-240, the MSX, the Master System (whose keys are its
 * joypad's: the arrows, Enter and space, the escape for Pause). The names are cc65's, which the 8-bit machines' C programs know. Each machine's
 * board support package has them, over its own: sp_cls, rk_locate, vc_keys and so on are still
 * there for what only one machine has.
 *
 * The keys come as the Специалист's and the Радио-86РК's monitors give them, on every machine:
 * Latin letters as capitals (with the shift, the small ones' codes), digits and signs as the key
 * has them, F1, F2... as 81h, 82h..., and the CH_ codes below for the other keys that are not
 * characters.
 */
#ifndef X80_BSP_CONIO_H
#define X80_BSP_CONIO_H

/* The size of the screen in characters. */
#if defined(X80_TARGET_SPECIALIST)
#define CON_COLS 48
#define CON_ROWS 32
#elif defined(X80_TARGET_VECTOR) || defined(X80_TARGET_VECTOR_KD) || defined(X80_TARGET_LVIV) || \
    defined(X80_TARGET_OKEAN)
#define CON_COLS 32
#define CON_ROWS 32
#elif defined(X80_TARGET_ZX) || defined(X80_TARGET_ZX128) || defined(X80_TARGET_SMS)
#define CON_COLS 32
#define CON_ROWS 24
#elif defined(X80_TARGET_PK8000) || defined(X80_TARGET_MSX)
#define CON_COLS 40
#define CON_ROWS 24
#elif defined(X80_TARGET_KORVET)
#define CON_COLS 64
#define CON_ROWS 16
#else /* the Радио-86РК and its kin */
#define CON_COLS 64
#define CON_ROWS 25
#endif

/* The keys that are not characters. */
#define CH_ENTER '\n'
#define CH_DEL 0x7F       /* ЗБ, the rubout */
#define CH_ESC 0x1B
#define CH_HOME 0x0C
#define CH_CURS_LEFT 0x08
#define CH_CURS_RIGHT 0x18
#define CH_CURS_UP 0x19
#define CH_CURS_DOWN 0x1A

/* The screen cleared, the cursor at the top left. */
void clrscr(void);
/* The cursor to column x, line y, from 0: where putchar and printf write next. */
void gotoxy(unsigned char x, unsigned char y);
/* Whether a key that types something is held down now. */
unsigned char kbhit(void);
/* The next key pressed, waited for and not shown: one press, one key. */
char cgetc(void);
/* The key held down now, or -1: not waited for, and as long as it is held the same key each time
 * -- what a game polls each frame. The codes cgetc gives, read as they are: no wait for the key
 * before to be let go, no second look against a bouncing contact. */
int con_inkey(void);
/* The screen's width and height in characters, CON_COLS and CON_ROWS. */
void screensize(unsigned char *x, unsigned char *y);
/* A short beep, about a tenth of a second at about 1 kHz. */
void beep(void);

#endif
