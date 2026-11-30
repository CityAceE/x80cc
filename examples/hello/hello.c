/* hello.c -- the first program, for any machine: it only prints, through the C library's putchar,
 * which each machine's board support package puts on its screen (and CP/M on its console).
 *
 *     x80cc --target=cpm -O2 hello.c           hello.com
 *     x80cc --target=specialist -O2 hello.c    hello.rks
 *     x80cc --target=vector -O2 hello.c        hello.rom
 *     x80cc --target=lviv -O2 hello.c          hello.lvt
 *     x80cc --target=zx -O2 hello.c            hello.tap
 *     x80cc --target=test -O2 hello.c          hello.bin, for x80run hello.bin
 */
#include <stdio.h>

static int square(int x) { return x * x; }

int main(void) {
    for (int i = 1; i <= 5; i++) printf("%d squared is %d\n", i, square(i));
    puts("Hello from x80cc!");
    return 0;
}
