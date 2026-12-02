/* msx.h -- the board support package for the MSX, MSX2 and later, as a header.
 *
 * lib/bsp/msx.c is the implementation, which `x80cc --target=msx` compiles with the program;
 * lib/crt/msx_start.asm the startup. The program is a cartridge, .rom: its code in the cartridge's
 * ROM from 4000h, up to 32 K, which the BIOS starts as the machine is switched on; the program
 * then has the machine to itself and does not return to BASIC. What the machine gives it:
 *
 *   the memory    the BIOS's ROM at 0000h-3FFFh, the cartridge at 4000h-BFFFh, the RAM at
 *                 C000h-F37Fh: the variables at its top, those with initial values copied there
 *                 by the startup, the stack below them, the heap from C000h. Any MSX with 16 K of
 *                 RAM or more.
 *   the BIOS      its routines, at fixed addresses in page 0, declared below as functions with
 *                 [[x80::at]]: the screen, the keyboard, the video memory, the sound chip.
 *   the screen    the video chip, a TMS9918 or its successors: 16 K of its own memory, reached
 *                 through ports 98h and 99h (msx_vram_*) or the BIOS. The program starts in
 *                 SCREEN 0, 40 by 24 characters, white on blue, which putchar writes.
 *   the keyboard  a matrix of eleven rows, read by the BIOS at each frame: msx_snsmat gives a
 *                 row, a pressed key a 0 in it; CHGET the characters typed.
 *   the sound     the AY-3-8910 (PSG): three tones and noise, msx_psg; BEEP.
 *   the time      JIFFY, which the BIOS's frame interrupt counts: 50 a second on a European
 *                 MSX, 60 on the others.
 *
 * putchar writes through the BIOS's CHPUT, '\n' a new line; getchar reads a line, shown as it is
 * typed. <conio.h> is there too.
 */
#ifndef X80_BSP_MSX_H
#define X80_BSP_MSX_H

#include <stdbool.h>
#include <stdint.h>

/* The text screen the program starts with. */
#define MSX_COLS 40
#define MSX_ROWS 24

/* The video chip's colours. */
enum {
    MSX_TRANSPARENT, MSX_BLACK, MSX_GREEN, MSX_LIGHT_GREEN, MSX_DARK_BLUE, MSX_LIGHT_BLUE,
    MSX_DARK_RED, MSX_CYAN, MSX_RED, MSX_LIGHT_RED, MSX_DARK_YELLOW, MSX_LIGHT_YELLOW,
    MSX_DARK_GREEN, MSX_MAGENTA, MSX_GREY, MSX_WHITE
};

/* ------------------------------------------------------------------------- */
/* The BIOS                                                                  */
/* ------------------------------------------------------------------------- */

/* CHPUT: the character at the cursor, the cursor on; control codes as the BIOS has them (0Ch
 * clears, 0Dh to the line's start, 0Ah down a line, 1Bh an escape sequence). */
[[x80::at(0x00A2), x80::args("a")]] void msx_chput(char c);
/* CHGET: the next character typed, waited for; the cursor shown while it waits, in text. */
[[x80::at(0x009F), x80::ret("a")]] char msx_chget(void);
/* KILBUF: the characters typed and not yet taken, dropped. */
[[x80::at(0x0156)]] void msx_kilbuf(void);
/* SNSMAT: row `row` of the keyboard's matrix, a pressed key a 0. */
[[x80::at(0x0141), x80::args("a"), x80::ret("a")]] uint8_t msx_snsmat(uint8_t row);
/* GTSTCK: a stick's direction, 0 none, 1 up, then clockwise to 8 up and left; stick 0 the
 * cursor keys, 1 and 2 the joysticks. GTTRIG: whether a trigger is pressed (FFh) or not (0);
 * 0 the space bar, 1 and 2 the joysticks' first buttons, 3 and 4 their second. */
[[x80::at(0x00D5), x80::args("a"), x80::ret("a")]] uint8_t msx_gtstck(uint8_t stick);
[[x80::at(0x00D8), x80::args("a"), x80::ret("a")]] uint8_t msx_gttrig(uint8_t trigger);

/* The screens: INITXT SCREEN 0 (text, 40 by 24 at most, LINL40 wide), INIT32 SCREEN 1 (text, 32 by
 * 24, a colour for each eight characters), INIGRP SCREEN 2 (256 by 192 dots, a pattern and colours
 * for each of the 768 cells), INIMLT SCREEN 3 (64 by 48 blocks); CHGMOD any of them by number.
 * Each clears the screen and takes FORCLR, BAKCLR and BDRCLR; CHGCLR sets those again. */
[[x80::at(0x006C)]] void msx_initxt(void);
[[x80::at(0x006F)]] void msx_init32(void);
[[x80::at(0x0072)]] void msx_inigrp(void);
[[x80::at(0x0075)]] void msx_inimlt(void);
[[x80::at(0x005F), x80::args("a")]] void msx_chgmod(uint8_t mode);
[[x80::at(0x0062)]] void msx_chgclr(void);

/* The video memory through the BIOS: a byte written (WRTVRM) and read (RDVRM), `n` bytes from
 * `src` to `vram` (LDIRVM) and back (LDIRMV), `n` bytes of `v` (FILVRM); a register of the chip
 * (WRTVDP: `rv` the value in the high byte, the register in the low -- msx_vdp_reg), its status
 * (RDVDP). */
[[x80::at(0x004D), x80::args("hl", "a")]] void msx_wrtvrm(uint16_t vram, uint8_t v);
[[x80::at(0x004A), x80::args("hl"), x80::ret("a")]] uint8_t msx_rdvrm(uint16_t vram);
[[x80::at(0x005C), x80::args("hl", "de", "bc")]] void msx_ldirvm(const void *src, uint16_t vram, uint16_t n);
[[x80::at(0x0059), x80::args("hl", "de", "bc")]] void msx_ldirmv(uint16_t vram, void *dst, uint16_t n);
[[x80::at(0x0056), x80::args("hl", "bc", "a")]] void msx_filvrm(uint16_t vram, uint16_t n, uint8_t v);
[[x80::at(0x0047), x80::args("bc")]] void msx_wrtvdp(uint16_t rv);
[[x80::at(0x013E), x80::ret("a")]] uint8_t msx_rdvdp(void);
#define msx_vdp_reg(r, v) msx_wrtvdp((uint16_t)((unsigned)(v) << 8 | (uint8_t)(r)))

/* The sound chip: register `reg` set to `v` (WRTPSG), read (RDPSG); all of it quiet (GICINI).
 * BEEP: a short beep. */
[[x80::at(0x0093), x80::args("a", "e")]] void msx_wrtpsg(uint8_t reg, uint8_t v);
[[x80::at(0x0096), x80::args("a"), x80::ret("a")]] uint8_t msx_rdpsg(uint8_t reg);
[[x80::at(0x0090)]] void msx_gicini(void);
[[x80::at(0x00C0)]] void msx_beep(void);

/* The BIOS's work area. */
#define MSX_JIFFY (*(volatile uint16_t *)0xFC9Eu)  /* the frames counted */
#define MSX_FORCLR (*(volatile uint8_t *)0xF3E9u)  /* the ink */
#define MSX_BAKCLR (*(volatile uint8_t *)0xF3EAu)  /* the paper */
#define MSX_BDRCLR (*(volatile uint8_t *)0xF3EBu)  /* the border */
#define MSX_LINL40 (*(volatile uint8_t *)0xF3AEu)  /* SCREEN 0's width */
#define MSX_CSRY (*(volatile uint8_t *)0xF3DCu)    /* the cursor's line, from 1 */
#define MSX_CSRX (*(volatile uint8_t *)0xF3DDu)    /* its column, from 1 */
#define MSX_CLIKSW (*(volatile uint8_t *)0xF3DBu)  /* the keys click: 0 not */
#define MSX_FONT (*(const uint8_t *const *)0xF920u) /* the BIOS's font, 8 bytes a character */
#define MSX_VERSION (*(const uint8_t *)0x002Du)    /* 0 MSX1, 1 MSX2, 2 MSX2+, 3 turbo R */

/* ------------------------------------------------------------------------- */
/* The video chip through its ports                                          */
/* ------------------------------------------------------------------------- */

/* Faster than the BIOS: the address set once, then a byte each OUT to port 98h. The address is two
 * writes to port 99h, which the frame interrupt must not come between: they are made with the
 * interrupts off. In SCREEN 2 and the others but text, the chip takes a byte of data only every 29
 * T-states or so while it draws the picture: msx_vram_put is a call apart from the next, as are
 * the loops here. */
void msx_vram_at(uint16_t vram);
void msx_vram_put(uint8_t v);
void msx_vram_write(uint16_t vram, const void *src, uint16_t n);

/* The sound chip through its ports: register `reg` set to `v`. A tone of channel `ch` (0..2) of
 * 1789773 / (16 * n) Hz (n 1..4095) at volume `volume` (0 quiet, 15 the loudest), the channel's
 * tone on and its noise off in the mixer; all three quiet. */
void msx_psg(uint8_t reg, uint8_t v);
void msx_tone(uint8_t ch, uint16_t n, uint8_t volume);
void msx_quiet(void);

/* ------------------------------------------------------------------------- */
/* Graphics: SCREEN 2                                                        */
/* ------------------------------------------------------------------------- */

/* 256 by 192 dots, cells of 8 by 8 -- 32 by 24 of them -- each with a shape of its own, and each of
 * its eight rows two colours of its own, the dots' (the high four bits of a colour byte) and the
 * background's (the low four). msx_gfx sets it up, every cell black, the border black; the cell
 * (x, y)'s shape is eight bytes of the video memory at MSX_GFX_DOTS(x, y), the top row first, bit 7
 * the left, and its colours eight at MSX_GFX_COLORS(x, y). putchar does not write it. */
#define MSX_GFX_DOTS(x, y) ((uint16_t)((unsigned)(y) * 256u + (unsigned)(x) * 8u))
#define MSX_GFX_COLORS(x, y) ((uint16_t)(0x2000u + (unsigned)(y) * 256u + (unsigned)(x) * 8u))
#define MSX_INK(ink, paper) ((uint8_t)((ink) << 4 | (paper)))
void msx_gfx(void);
/* Every cell black. */
void msx_gfx_cls(void);
/* A cell: its eight rows of dots and their eight colour bytes. */
void msx_gfx_cell(uint8_t x, uint8_t y, const uint8_t *dots, const uint8_t *colors);
/* A cell, its dots in colour `ink` on black. */
void msx_gfx_glyph(uint8_t x, uint8_t y, uint8_t ink, const uint8_t *dots);
/* Character c of the BIOS's font, in colour `ink` on black. */
void msx_gfx_char(uint8_t x, uint8_t y, uint8_t ink, char c);

/* ------------------------------------------------------------------------- */
/* The time                                                                  */
/* ------------------------------------------------------------------------- */

/* Waits, halted, until JIFFY reaches `until`; and for `frames` frames. */
void msx_wait_until(uint16_t until);
void msx_wait(uint16_t frames);

#endif
