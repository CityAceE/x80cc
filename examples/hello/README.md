# Hello

The first program from the x80cc user guide: `printf` in a loop and `puts`.
It only prints, through the C library's `putchar`, which each machine's
support package puts on its screen (and CP/M on its console), so the same
source runs on every machine.

```
1 squared is 1
2 squared is 4
3 squared is 9
4 squared is 16
5 squared is 25
Hello from x80cc!
```

## Build

```
x80cc --target=cpm -O2 hello.c           hello.com
x80cc --target=specialist -O2 hello.c    hello.rks
x80cc --target=vector -O2 hello.c        hello.rom
x80cc --target=lviv -O2 hello.c          hello.lvt
x80cc --target=zx -O2 hello.c            hello.tap
x80cc --target=test -O2 hello.c          hello.bin, for x80run hello.bin
```

As a CP/M program it is 567 bytes. How to load each file on its machine is on
the website: https://x80cc.zx-pk.com/en/machines/

The same file is in the x80cc release archive, in `examples/hello/`.
