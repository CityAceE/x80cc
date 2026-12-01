/* hello.c -- x80cc on the MSX: printf, string functions and the keyboard through the BIOS.
 *
 *     x80cc --target=bin --org=0x8000 --stack-top=0xF380 -o hello.bin hello.c msx.c
 *     python mkrom.py hello.bin hello.rom
 *
 * hello.rom is a cartridge: openmsx -cart hello.rom, or any MSX emulator, or a flash cartridge.
 */
#include <stdio.h>
#include <string.h>
#include "msx.h"

static int square(int x) { return x * x; }

int main(void) {
    msx_initxt();
    puts("Hello from x80cc!");
    for (int i = 1; i <= 5; i++) printf("%d squared is %d\n", i, square(i));
    const char *s = "MSX";
    printf("strlen(\"%s\") is %u\n", s, (unsigned)strlen(s));

    puts("\nPress keys, Enter to beep:");
    for (;;) {
        int c = getchar();
        if (c == '\n') {
            msx_beep();
            putchar('\n');
        } else {
            putchar(c);
        }
    }
}
