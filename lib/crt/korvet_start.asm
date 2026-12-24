;; korvet_start.asm -- what runs before main on the ПК8020 "Корвет".
;
; The program is a boot disk, .kdi: the ROM (ОПТС) reads track 0's first sector to 8000h, checks
; the 32 bytes at its start -- 66h and the sum of the first 31 is the 32nd -- and then reads that
; many sectors from the first on to the address they give and jumps to the other address there.
; The image starts with those 32 bytes (__x80_korvet_header); the sectors' number and the sum
; are the compiler's to fill in as it writes the image. The program is loaded at 2000h:
; the ROM is at 0000h-1FFFh while it loads, RAM from 2000h to F7FFh.
;
; The memory then: RAM from 0000h to F7FFh, the keyboard at F800h, the system registers at FA00h,
; the devices at FB00h and the text screen at FC00h -- configuration 4Ch, written to FA7Fh --
; the ROM nowhere. The graphics screen is reached through configuration 6Ch, RAM to BEFFh and the
; registers at BF00h, the screen at C000h-FFFFh: lib/bsp/korvet.c goes there for a moment, with
; interrupts off. So a program that draws (any kv_gfx_* function) has its zeros and stack below
; BF00h, and its code and data too; one that does not has them below F800h. RAM 0000h-1FFFh is
; the frame interrupt's table and free for the rest (lib/bsp/korvet.h).
;
; The palette is set as lib/bsp/korvet.h says -- the graphics' eight colours, the text white over
; them -- and both screens are cleared, with no stack yet: the graphics screen is cleared from
; configuration 6Ch, where the stack, were it above BF00h, would not be. Interrupts are off unless
; the program counts frames (kv_frames_start). main's return, exit, _Exit and abort stop the
; processor: the screen stays as the program left it.
;
;   x80cc --target=korvet -o prog.kdi prog.c
;
; Or, with --format=com (X80_KORVET_COM), a program for the Корвет's CP/M: PROG.COM from 100h, no
; header. Its zeros and stack are below C000h (BF00h for one that draws), which CP/M's BDOS has to
; be above -- its page, at 0007h, is checked first, and a program that would not fit says so and
; goes back. CP/M keeps configuration 1Ch, the same memory as 4Ch, so that is the one gone back
; to. Its BIOS has the interrupts' table at F7E0h; the frame's entry, F7F0h, is made to count
; kv_frames on the way to the BIOS's own handler (kv_frames_start, __x80_kv_frame below), and put
; back as it was at the end. main's return, exit, _Exit and abort go back to CP/M (JP 0), the
; interrupts on again, the screens as the program left them.
;
;   x80cc --target=korvet --format=com -o prog.com prog.c

    device NOSLOT64K
    IFDEF X80_ORG
    org X80_ORG
    ELSE
    IFDEF X80_KORVET_COM
    org 0x0100
    ELSE
    org 0x2000
    ENDIF
    ENDIF

    IFDEF X80_KORVET_COM
__x80_korvet_home EQU 1CH   ; CP/M's configuration: RAM to F7FFh, the windows above
    ELSE
__x80_korvet_home EQU 4CH   ; RAM to F7FFh, keyboard, registers, devices, text screen
    ENDIF

    DEFINE X80_EXIT_DEFINED     ; so that the runtime leaves __x80_exit to this file

    ; Whether the program draws: a call of any of the functions that go to the graphics screen,
    ; which the program's code makes and the assembler has seen by the second pass. Not the
    ; functions' own use of kv_gfx_on, seen a pass later: the top of the zeros would move in the
    ; last pass.
__x80_korvet_draws = 0
    IFUSED _kv_gfx_on
__x80_korvet_draws = 1
    ENDIF
    IFUSED _kv_gfx_cls
__x80_korvet_draws = 1
    ENDIF
    IFUSED _kv_gfx_plot
__x80_korvet_draws = 1
    ENDIF
    IFUSED _kv_gfx_fill
__x80_korvet_draws = 1
    ENDIF
    IFUSED _kv_gfx_bitmap
__x80_korvet_draws = 1
    ENDIF
    IFUSED _kv_tile
__x80_korvet_draws = 1
    ENDIF
    IFUSED _kv_glyph
__x80_korvet_draws = 1
    ENDIF
    IFUSED _kv_char
__x80_korvet_draws = 1
    ENDIF
    ; The console that knows of the text's inversions and wide characters (lib/bsp/korvet.c,
    ; __x80_kv_*_full) as putchar, kv_cls and screensize, in a program that asks for either: their
    ; names made its, as a program's own definitions are, so that the board support package's
    ; plain ones are not assembled. A program that does not has the plain ones, a byte no longer.
    ; Their copies for interrupts so as well, where a handler calls them.
__x80_korvet_text = 0
    IFUSED _kv_text_inverse
__x80_korvet_text = 1
    ENDIF
    IFUSED _kv_text_wide
__x80_korvet_text = 1
    ENDIF
    IF __x80_korvet_text
    DEFINE __X80_DEF_putchar
_putchar EQU __x80_kv_putchar_full
    DEFINE __X80_DEF_kv_cls
_kv_cls EQU __x80_kv_cls_full
    DEFINE __X80_DEF_screensize
_screensize EQU __x80_kv_screensize_full
    IFUSED _putchar__i
    DEFINE __X80_DEF_putchar__i
_putchar__i EQU __x80_kv_putchar_full__i
    ENDIF
    IFUSED _kv_cls__i
    DEFINE __X80_DEF_kv_cls__i
_kv_cls__i EQU __x80_kv_cls_full__i
    ENDIF
    IFUSED _screensize__i
    DEFINE __X80_DEF_screensize__i
_screensize__i EQU __x80_kv_screensize_full__i
    ENDIF
    ENDIF
    IFDEF X80_BSS_TOP
__x80_bss_top EQU X80_BSS_TOP
    ELSE
    IF __x80_korvet_draws
__x80_bss_top EQU 0xBF00    ; the graphics screen is C000h-FFFFh, the registers BF00h-BFFFh
    ELSE
    IFDEF X80_KORVET_COM
__x80_bss_top EQU 0xC000    ; below CP/M's BDOS
    ELSE
__x80_bss_top EQU 0xF800
    ENDIF
    ENDIF
    ENDIF
    IFDEF X80_BSS_AFTER_IMAGE   ; --zeros=after: the zeros right after the image, the stack from the top
    IFDEF X80_STACK_TOP
__x80_stack_top EQU X80_STACK_TOP
    ELSE
__x80_stack_top EQU __x80_bss_top
    ENDIF
    ENDIF
__x80_bss_off = 0
__x80_xlat_head = 0         ; the chain of the program's function -> interrupt copy tables

; What the ROM reads first, the disk's DSKINFO: where to load, where to start, how many sectors;
; then the disk itself and its parameters for CP/M, and the sum last -- link.c's, which knows how
; many tracks the program takes (write_kdi).
    IFNDEF X80_KORVET_COM
__x80_korvet_header:
    DW   __x80_korvet_header
    DW   __x80_korvet_start
    DS   28, 0
    ENDIF

__x80_korvet_start:
    IFDEF X80_KORVET_COM
    LD   A,(7)              ; the BDOS's page
    IFDEF X80_BSS_AFTER_IMAGE
    CP   HIGH (__x80_stack_top - 1) + 1
    ELSE
    CP   HIGH (__x80_bss_top - 1) + 1
    ENDIF
    JP   NC,__x80_korvet_fits
    LD   DE,__x80_korvet_nomem
    LD   C,9
    CALL 5
    JP   0
__x80_korvet_nomem:
    DB   "Not enough memory$"
__x80_korvet_fits:
    ENDIF
    DI
    LD   A,__x80_korvet_home
    LD   (0FA7FH),A         ; RAM to F7FFh, keyboard, registers, devices, text screen
    ; The palette: each of the 16 a byte, its colour in the high half, its number in the low.
    LD   HL,__x80_korvet_lut
    LD   B,16
__x80_lut:
    LD   A,(HL)
    LD   (0FAFBH),A
    INC  HL
    DEC  B
    JP   NZ,__x80_lut
    ; The text screen: spaces, none inverted -- written with the attribute mask 2 (port C of
    ; the first 8255, bits 5-4), which clears a character's inversion as it writes it; then 0,
    ; the inversions left alone; page 0 shown and written, the font 0, 64 columns.
    LD   A,20H
    LD   (0FB3AH),A
    LD   HL,0FC00H
    LD   A,' '
__x80_text:
    LD   (HL),A
    INC  L
    JP   NZ,__x80_text
    INC  H
    JP   NZ,__x80_text
    XOR  A
    LD   (0FB3AH),A
    ; The graphics screen: in colour mode with colour 0, a byte written clears its dots in all
    ; three planes.
    LD   A,6CH
    LD   (0FA7FH),A
    LD   A,80H
    LD   (0BFBFH),A
    LD   HL,0C000H
    LD   A,0FFH
__x80_gfx:
    LD   (HL),A
    INC  L
    JP   NZ,__x80_gfx
    INC  H
    JP   NZ,__x80_gfx
    LD   A,__x80_korvet_home
    LD   (0BF7FH),A
    ; The objects that start as zeros, and the stack below them.
    IFDEF X80_BSS_AFTER_IMAGE
    LD   SP,__x80_stack_top & 0FFFFH
    LD   HL,(__x80_bss_top-__x80_bss_size) & 0FFFFH
    ELSE
    LD   HL,(__x80_bss_top-__x80_bss_size) & 0FFFFH
    LD   SP,HL
    ENDIF
    LD   BC,__x80_bss_size
    IFDEF X80_Z80
    IFNDEF X80_OPT_SIZE
    DEFINE X80_Z80_BLOCK        ; -mcpu=z80, not -Os: LDIR for the clearing and the copy, 4 bytes longer
    ENDIF
    ENDIF
    IFDEF X80_Z80_BLOCK
; -mcpu=z80: the first byte, the rest by LDIR from it, 21 T-states a byte for 50
__x80_clear:
    LD   A,B
    OR   C
    JR   Z,__x80_cleared
    LD   (HL),0
    DEC  BC
    LD   A,B
    OR   C
    JR   Z,__x80_cleared
    LD   D,H
    LD   E,L
    INC  DE
    LDIR
    ELSE
__x80_clear:
    LD   A,B
    OR   C
    JP   Z,__x80_cleared
    LD   (HL),0
    INC  HL
    DEC  BC
    JP   __x80_clear
    ENDIF
__x80_cleared:
    IFDEF X80_RST_CALLS
    ; -mrst-calls: a jump at each of 08H, 10H .. 30H to the routine the program
    ; calls with that RST, from __x80_rst_table. RAM at 0 by now. 10H is the frame's level 4 once kv_frames_start sets it: the
    ; driver gives that vector no routine, but under CP/M, whose table is at F7E0h.
    LD   HL,__x80_rst_table
    LD   DE,0008H
__x80_rst_put:
    LD   A,0C3H             ; JP
    LD   (DE),A
    INC  E
    LD   A,(HL)
    LD   (DE),A
    INC  HL
    INC  E
    LD   A,(HL)
    LD   (DE),A
    INC  HL
    LD   A,E
    ADD  A,6                ; the next vector
    LD   E,A
    CP   38H
    JP   C,__x80_rst_put
    ENDIF
    IFDEF X80_KORVET_COM
    IF EXIST __x80_main_args
    CALL __x80_cpm_args     ; HL = argc, DE = argv: CP/M's command line's words (runtime.asm)
    ELSE
    LD   HL,0               ; argc: no arguments
    LD   DE,__x80_argv      ; argv: argv[argc], argv[0] here, is the null pointer C requires
    ENDIF
    ELSE
    LD   HL,0               ; argc: no arguments: the ROM starts the disk with none
    LD   DE,__x80_argv
    ENDIF
    CALL _main
    IFUSED _atexit
    JP   _exit              ; returning from main is exit(its value): what atexit registered runs
    ENDIF
__x80_exit:
    DI
    IFDEF X80_KORVET_COM
    IFUSED _kv_frames_start
    LD   A,(_kv_irq)
    OR   A
    JP   Z,__x80_korvet_unhooked
    LD   HL,(__x80_kv_chain)
    LD   (0F7F1H),HL        ; the frame's entry the BIOS's again
__x80_korvet_unhooked:
    ENDIF
    LD   A,__x80_korvet_home
    LD   (0FA7FH),A
    EI
__x80_korvet_keys:          ; the keys let go -- the one that ended the program, ВК, say -- and
    LD   A,(0F8FFH)         ; what the BIOS gathered from the keyboard meanwhile is not CP/M's
    LD   B,A
    LD   A,(0F907H)
    OR   B
    JP   NZ,__x80_korvet_keys
__x80_korvet_flush:
    LD   C,6
    LD   E,0FFH
    CALL 5
    OR   A
    JP   NZ,__x80_korvet_flush
    JP   0                  ; a warm boot: back to CP/M
    ELSE
    HALT                    ; stopped for good, the screens as they are
    ENDIF

    IFDEF X80_KORVET_COM
    IFUSED _kv_frames_start
; The frame's interrupt under CP/M: kv_frames counted, then on to the handler the BIOS's table had
; at F7F0h (kv_frames_start), which gives the controller its end of interrupt.
__x80_kv_frame:
    PUSH HL
    LD   HL,(_kv_frames)
    INC  HL
    LD   (_kv_frames),HL
    POP  HL
    DB   0C3H               ; JP to it
__x80_kv_chain:
    DW   0
    ENDIF
    ENDIF

; The palette (lib/bsp/korvet.h): the graphics' colours 0-7 black and the bright ones -- blue,
; green, cyan, red, magenta, yellow, white -- and the text, 8-15, white over any of them.
__x80_korvet_lut:
    DB   00H, 91H, 0A2H, 0B3H, 0C4H, 0D5H, 0E6H, 0F7H
    DB   0F8H, 0F9H, 0FAH, 0FBH, 0FCH, 0FDH, 0FEH, 0FFH

; The cells of 16 by 8 dots, 32 across and 32 down (lib/bsp/korvet.h). Cell (cx, cy) starts at
; C000h + 512 * cy + 2 * cx; a row is 64 bytes on, and four rows are a page: the low byte goes
; 2cx, +40h, +80h, +C0h and back to 2cx, the high one up by one. Placed before the table and
; kv_gfx_on, which they name.

; void kv_tile(uint8_t cx, uint8_t cy, const uint8_t *art): eight rows of a colour and eight dots,
; the dots in the colour and the rest of the row black. cx in A, cy in L, art in DE. Each row:
; the colour register to the row's colour, the two bytes, the register to black, their
; complements -- some 1500 T-states a cell.
    IFUSED _kv_tile
_kv_tile:
    ADD  A,A
    LD   C,A
    LD   A,L
    ADD  A,A
    ADD  A,0C0H
    LD   H,A
    LD   L,C                ; HL: the cell's first row, left half
    CALL _kv_gfx_on
    LD   B,HIGH __x80_korvet_dbl
    REPT 2
    REPT 4
    LD   A,(DE)
    INC  DE
    ADD  A,A
    OR   80H
    LD   (0BFBFH),A         ; the row's colour, colour mode
    LD   A,(DE)
    INC  DE
    LD   C,A
    LD   A,(BC)
    LD   (HL),A             ; the left half's dots
    INC  B
    LD   A,(BC)
    INC  L
    LD   (HL),A             ; the right half's
    LD   A,80H
    LD   (0BFBFH),A         ; black
    LD   A,(BC)
    CPL
    LD   (HL),A             ; the rest of the right half
    DEC  B
    LD   A,(BC)
    CPL
    DEC  L
    LD   (HL),A             ; and of the left
    LD   A,L
    ADD  A,40H
    LD   L,A
    ENDR
    INC  H
    ENDR
    JP   _kv_gfx_off
    ENDIF

; void kv_glyph(uint8_t cx, uint8_t cy, uint8_t color, const uint8_t *dots): eight rows of dots in
; one colour, the rest black. cx in A, cy in L, the colour in E, dots in BC. The dots first, all
; eight rows, then the black.
    IFUSED _kv_glyph
_kv_glyph:
    ADD  A,A
    LD   D,A
    LD   A,L
    ADD  A,A
    ADD  A,0C0H
    LD   H,A
    LD   L,D
    CALL _kv_gfx_on
    LD   A,E
    ADD  A,A
    OR   80H
    LD   (0BFBFH),A
    PUSH HL
    PUSH BC
    LD   D,HIGH __x80_korvet_dbl
    REPT 2
    REPT 4
    LD   A,(BC)
    INC  BC
    LD   E,A
    LD   A,(DE)
    LD   (HL),A
    INC  D
    LD   A,(DE)
    INC  L
    LD   (HL),A
    DEC  L
    DEC  D
    LD   A,L
    ADD  A,40H
    LD   L,A
    ENDR
    INC  H
    ENDR
    POP  BC
    POP  HL
    LD   A,80H
    LD   (0BFBFH),A
    REPT 2
    REPT 4
    LD   A,(BC)
    INC  BC
    LD   E,A
    LD   A,(DE)
    CPL
    LD   (HL),A
    INC  D
    LD   A,(DE)
    CPL
    INC  L
    LD   (HL),A
    DEC  L
    DEC  D
    LD   A,L
    ADD  A,40H
    LD   L,A
    ENDR
    INC  H
    ENDR
    JP   _kv_gfx_off
    ENDIF

; kv_tile's and kv_glyph's table: a byte of eight dots drawn twice as wide is two bytes of the
; screen, its high half's the first 256 entries, its low half's the next.
    IFUSED __x80_korvet_dbl
    ALIGN 256
__x80_korvet_dbl:
__x80_kv_n = 0
    DUP 256
    DB   ((__x80_kv_n >> 7) & 1) * 0C0H + ((__x80_kv_n >> 6) & 1) * 30H + ((__x80_kv_n >> 5) & 1) * 0CH + ((__x80_kv_n >> 4) & 1) * 3
__x80_kv_n = __x80_kv_n + 1
    EDUP
__x80_kv_n = 0
    DUP 256
    DB   ((__x80_kv_n >> 3) & 1) * 0C0H + ((__x80_kv_n >> 2) & 1) * 30H + ((__x80_kv_n >> 1) & 1) * 0CH + (__x80_kv_n & 1) * 3
__x80_kv_n = __x80_kv_n + 1
    EDUP
    ENDIF

; kv_gfx_on: configuration 6Ch, the graphics screen at C000h, interrupts off; kv_gfx_off: back to
; 4Ch (1Ch under CP/M), and interrupts on again if the frames are counted. Every kv_gfx_* function of
; lib/bsp/korvet.c draws between the two. Always assembled, 24 bytes: were it IFUSED, a function
; of the package that calls it, assembled a pass after the program named that, would bring it in
; a pass later still.
_kv_gfx_on:
    DI
    LD   A,6CH
    LD   (0FA7FH),A
    RET
_kv_gfx_off:
    LD   A,__x80_korvet_home
    LD   (0BF7FH),A
    LD   A,(_kv_irq)
    OR   A
    RET  Z
    EI
    RET

    IFDEF X80_RST_CALLS
__x80_rst_table:            ; -mrst-calls: what the jumps at 08H..30H go to (the program defines them)
    DW   __x80_rst08,__x80_rst10,__x80_rst18,__x80_rst20,__x80_rst28,__x80_rst30
    ENDIF
