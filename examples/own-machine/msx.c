/* msx.c -- the console of the MSX for the C library: putchar and getchar through the BIOS (msx.h).
 *
 * With --target=bin x80cc gives the program no putchar and no getchar: there is no machine to know
 * them from. A program defines its own, and printf, puts, getchar and the rest of stdio use them.
 */
#include <stdio.h>
#include "msx.h"

/* The MSX moves the cursor down on LF and to the left edge on CR, so a C newline is both. */
int putchar(int c) {
    if (c == '\n') msx_chput('\r');
    msx_chput((char)c);
    return (unsigned char)c;
}

/* Enter gives CR, which C programs expect as a newline. */
int getchar(void) {
    char c = msx_chget();
    return c == '\r' ? '\n' : (unsigned char)c;
}
