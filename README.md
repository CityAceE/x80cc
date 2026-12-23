# x80cc

Optimizing C23 compiler for the Intel 8080 / KR580VM80A.

**Website, downloads and documentation: https://x80cc.zx-pk.com**

x80cc is distributed as binary releases, one archive for Windows x64 and Linux
x86-64, and separate ones for macOS (without any warranty: not tested on a Mac)
and Windows XP. This repository is
the place for bug reports, questions and feedback, and it holds the sources of
the example programs built with x80cc: [examples/](examples/) - Tetris, the
games Almazy, Zoo and Sokoban, a JPEG viewer, each with a README. It also
holds the code that connects programs to each machine: the screen, keyboard
and sound in [lib/bsp/](lib/bsp/), and the startup code, what runs before and
after `main`, in [lib/crt/](lib/crt/). Improvements to them are welcome.

## What it is

- A C23 compiler with its own toolchain: from `.c` straight to a ready image
  for the machine.
- On the machines with an 8080 it emits only 8080 instructions; on the ZX
  Spectrum, the MSX and the Master System the code is for the Z80, with IX, IY
  and its other instructions. `-mcpu=8080` and `-mcpu=z80` choose for any
  machine.
- `--target=bin` gives a raw image at the address set by `--org`, for a
  machine of your own - with pages of memory too (`--page-window`).
- Machines with startup code, screen and keyboard libraries and native file
  formats: Specialist, Vector-06C, PK-01 Lviv, ZX Spectrum 48/128,
  PK8000, Korvet, Ocean-240, Radio-86RK, Mikrosha, Krista, Apogee, Partner,
  MSX, Sega Master System, CP/M 2.2.
- Programs over 64 KB: the compiler places code and data in memory pages by
  itself on the ZX Spectrum 128, the Vector-06C with a quasi-disk, the MSX and
  Master System cartridges, a machine of your own and the test machine with
  pages of its emulator x80run; `__far` pointers reach data
  in any page.
- Planned: better Z80 code still, then the Game Boy CPU (SM83).

## Reporting a bug

Open an issue with the **Bug report** template. The most useful report has:

- the output of `x80cc --version`;
- the target (`--target=`) and the full command line;
- the smallest source that shows the problem;
- what you expected and what happened;
- where you ran it: which emulator or real machine.

If you cannot show your code in public, send the report by e-mail:
CityAceE@zx-pk.com.

## Questions and ideas

Use [Discussions](../../discussions): questions, ideas, and your own projects
built with x80cc are all welcome there.

## Terms of use

x80cc is free for any non-commercial use. Selling a program built with x80cc,
or media carrying it, must first of all be discussed with the author: each
such case is agreed separately. See [TERMS.md](TERMS.md).

---

## По-русски

x80cc - оптимизирующий компилятор C23 для Intel 8080 / КР580ВМ80А.
Скачать и почитать документацию: https://x80cc.zx-pk.com

Компилятор распространяется в виде готовых сборок, одним архивом для Windows x64
и Linux x86-64, отдельными - для macOS (без гарантии: на Маке не проверялась) и
Windows XP. Здесь
принимаются сообщения об ошибках, вопросы и пожелания (писать можно по-русски)
и лежат исходники программ-примеров, собранных x80cc: [examples/](examples/) -
тетрис, игры "Алмазы", "Зоопарк" и Sokoban, просмотрщик JPEG. Здесь же код
поддержки машин: экран, клавиатура и звук - в [lib/bsp/](lib/bsp/), стартовый код, что
выполняется до и после `main`, - в [lib/crt/](lib/crt/). Их улучшения
приветствуются.

- **Ошибка** - Issues, шаблон **Bug report**: вывод `x80cc --version`, цель и
  командная строка, самый короткий исходник с ошибкой, что ожидалось и что
  получилось, в каком эмуляторе или на какой машине запускали. Если код нельзя
  показывать открыто - на почту CityAceE@zx-pk.com.
- **Вопросы и идеи** - [Discussions](../../discussions).
- **Обсуждение на форуме** - https://zx-pk.ru/threads/36788
- **Условия** - бесплатно для любого некоммерческого использования. Продажу
  программы, собранной x80cc, или носителя с ней прежде всего нужно обсудить
  с автором: каждый такой случай согласуется отдельно. Подробно - [TERMS.md](TERMS.md).
