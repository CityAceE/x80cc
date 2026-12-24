;; pk8000_start.asm -- what runs before main on the ПК8000: the "Веста", the "Хобби", the "Сура".
;
; The program is a binary .cas, loaded and started by BASIC's BLOAD"NAME",R (or by an emulator)
; from 4000h, where BASIC's own program would be, unless --org says otherwise. BASIC's variables
; and stack are above F700h: the objects that start as zeros go just below X80_BSS_TOP, F700h --
; C000h if the program has the graphics screen there (pk_gfx) -- the stack below them.
;
; The program runs with interrupts off -- the ROM's would blink BASIC's cursor over its screen --
; unless it counts the frames itself (lib/bsp/pk8000.c, pk_frames_start), and with RAM in all
; four windows (port 80h, FFh), so that the screen, in the RAM under the ROM at 0000h, can be
; read back as well as written (lib/bsp/pk8000.c scrolls it). main's return, exit,
; _Exit and abort put the ROM back and start BASIC afresh: it has lost its program to this one.
;
;   x80cc --target=pk8000 -o prog.cas prog.c

    device NOSLOT64K
    IFDEF X80_ORG
    org X80_ORG
    ELSE
    org 0x4000
    ENDIF

    DEFINE X80_EXIT_DEFINED     ; so that the runtime leaves __x80_exit to this file

    IFDEF X80_BSS_TOP
__x80_bss_top EQU X80_BSS_TOP
    ELSE
    IFUSED _pk_gfx
__x80_bss_top EQU 0xC000    ; the graphics screen is C000h-FFFFh (lib/bsp/pk8000.c, pk_gfx)
    ELSE
__x80_bss_top EQU 0xF700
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

__x80_pk8000_start:
    DI
    LD   A,0FFH
    OUT  (80H),A            ; RAM in every window: the screen readable at 0000h
    IFDEF X80_BSS_AFTER_IMAGE
    LD   SP,__x80_stack_top & 0FFFFH
    LD   HL,(__x80_bss_top-__x80_bss_size) & 0FFFFH
    ELSE
    LD   HL,(__x80_bss_top-__x80_bss_size) & 0FFFFH
    LD   SP,HL          ; the stack below them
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
    LD   HL,0               ; argc: no arguments
    LD   DE,__x80_argv      ; argv: argv[argc], argv[0] here, is the null pointer C requires
    CALL _main
    IFUSED _atexit
    JP   _exit              ; returning from main is exit(its value): what atexit registered runs
    ENDIF
__x80_exit:
    DI                      ; the frame interrupt, if the program had it, goes to the ROM's again
    LD   A,0FCH
    OUT  (80H),A            ; the ROM back at 0000h, RAM above it, as BASIC has them
    JP   0                  ; BASIC from the start

; void pk_gfx_cell(uint8_t x, uint8_t y, const uint8_t *dots, const uint8_t *colors): a cell of
; the graphics screen (lib/bsp/pk8000.c, pk_gfx), its dots at C000h + 256 * y + 8 * x and their
; colours 2000h above: the high byte of the address is the row, the low one eight times the
; column, and a row of the cell is INC L. x in A, y in L, dots in DE, colours in BC. Some 450
; T-states, where the loop in C took several times that.
    IFUSED _pk_gfx_cell
_pk_gfx_cell:
    ADD  A,A
    ADD  A,A
    ADD  A,A                ; 8 * x
    LD   H,A
    LD   A,L
    ADD  A,0C0H
    LD   L,H
    LD   H,A                ; HL: the cell's dots
    REPT 8
    LD   A,(DE)
    LD   (HL),A
    INC  DE
    INC  L
    ENDR
    LD   A,H
    ADD  A,20H
    LD   H,A
    LD   A,L
    SUB  8
    LD   L,A                ; HL: their colours
    REPT 8
    LD   A,(BC)
    LD   (HL),A
    INC  BC
    INC  L
    ENDR
    RET
    ENDIF

; void pk_gfx_glyph(uint8_t x, uint8_t y, uint8_t color, const uint8_t *dots): the same, one colour
; byte for all eight rows. x in A, y in L, the colour in E, dots in BC.
    IFUSED _pk_gfx_glyph
_pk_gfx_glyph:
    ADD  A,A
    ADD  A,A
    ADD  A,A
    LD   H,A
    LD   A,L
    ADD  A,0C0H
    LD   L,H
    LD   H,A
    REPT 8
    LD   A,(BC)
    LD   (HL),A
    INC  BC
    INC  L
    ENDR
    LD   A,H
    ADD  A,20H
    LD   H,A
    LD   A,L
    SUB  8
    LD   L,A
    LD   A,E
    REPT 8
    LD   (HL),A
    INC  L
    ENDR
    RET
    ENDIF

; void pk_beep(uint8_t until, uint16_t loops): a square wave on the speaker, bit 7 of port 82h
; (the keyboard's row 0 with it), each half 64 + 24 * loops T-states -- the frame interrupt aside --
; until the low byte of pk_frames is `until` (lib/bsp/pk8000.c, pk_frames_start). Loops 1 or more.
    IFUSED _pk_beep
_pk_beep:
    LD   C,A                ; until
    LD   B,0                ; what port 82h gets: the speaker's bit, flipped each half
pk_beep_1:
    LD   A,B                ; 5
    XOR  80H                ; 7
    LD   B,A                ; 5
    OUT  (82H),A            ; 10
    LD   D,H                ; 5
    LD   E,L                ; 5
pk_beep_2:
    DEC  DE                 ; 5
    LD   A,D                ; 5
    OR   E                  ; 4
    JP   NZ,pk_beep_2       ; 10
    LD   A,(_pk_frames)     ; 13
    CP   C                  ; 4
    JP   NZ,pk_beep_1       ; 10
    XOR  A
    OUT  (82H),A            ; quiet
    RET
    ENDIF
