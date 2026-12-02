/* msx.h -- the MSX BIOS routines a program calls, declared as C functions.
 *
 * The guide's "A machine of your own", shown on the MSX (which has its own --target=msx too, with a
 * fuller package: lib/bsp/msx.h): --target=bin gives plain 8080 code for any address, which the MSX's
 * Z80 runs as it is. What a program needs from the machine comes from its BIOS: the
 * routines are at fixed addresses in the main ROM, which stays in page 0 while a cartridge runs.
 * [[x80::at]] declares each one as a function with no body: its address, the registers of the
 * arguments and of the result. msx.c builds putchar and getchar on them, so printf works.
 */
#ifndef MSX_H
#define MSX_H

/* CHPUT: prints the character in A at the cursor and moves the cursor on. */
[[x80::at(0x00A2), x80::args("a")]] void msx_chput(char c);
/* CHGET: waits for a key and gives its character in A. */
[[x80::at(0x009F), x80::ret("a")]] char msx_chget(void);
/* INITXT: text mode 0, 40 by 24 characters (SCREEN 0), the screen cleared. */
[[x80::at(0x006C)]] void msx_initxt(void);
/* BEEP: a short beep. */
[[x80::at(0x00C0)]] void msx_beep(void);

#endif
