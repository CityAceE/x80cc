; lviv_start.asm -- what runs before main, on the ПК-01 «Львов».
;
; A program for this machine is a binary file of the tape's BLOAD format (.lvt): loaded at its
; start address and run at it by BLOAD"name",R from BASIC, with BASIC still in memory. The image
; starts at 1800h, above BASIC's interpreter (0006h-1722h), which the loading must not overwrite
; while it is loading; it may go up to 7FFFh, which is RAM while the screen is closed.
;
; 8000h-AEFFh holds the rest: the objects that start as zeros at its top, the stack below them,
; and at 8000h the routines that work with the screen open -- the screen is at 4000h-7FFFh then,
; and 0000h-3FFFh shows 8000h-BFFFh, so what runs and what it reads then must be up there. They
; are assembled for 8000h (DISP) and copied there here. B000h-BFFFh is the system's, left alone.
;
; There is no interrupt: time is what the program counts. Assembled before the compiler's output
; and before the runtime, so that this is what the image starts with.

    device NOSLOT64K
    IFDEF X80_ORG
    org X80_ORG
    ELSE
    org 0x1800
    ENDIF

    DEFINE X80_EXIT_DEFINED     ; __x80_exit below is how exit() ends here too

    IFDEF X80_BSS_TOP
__x80_bss_top EQU X80_BSS_TOP
    ELSE
__x80_bss_top EQU 0xAF00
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

HIGH_AT EQU 0x8000

__x80_entry:
__x80_boot:
    DI
    LD   A,03H              ; PC1 set: the screen closed, RAM at 4000h-7FFFh
    OUT  (0C3H),A
    LD   A,8AH              ; the keyboard's PPI: A out, B in, C's low half out, its high half in
    OUT  (0D3H),A
    IFDEF X80_BSS_AFTER_IMAGE
    LD   SP,__x80_stack_top & 0FFFFH
    LD   HL,(__x80_bss_top-__x80_bss_size) & 0FFFFH
    ELSE
    LD   HL,(__x80_bss_top-__x80_bss_size) & 0FFFFH
    LD   SP,HL              ; the stack below the zeroed objects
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
    LD   HL,__lviv_high     ; the screen's routines to 8000h
    LD   DE,HIGH_AT
    LD   BC,__lviv_high_end-__lviv_high
    IFDEF X80_Z80_BLOCK
    LDIR                    ; -mcpu=z80: the whole loop
    ELSE
__x80_copy:
    LD   A,(HL)
    LD   (DE),A
    INC  HL
    INC  DE
    DEC  BC
    LD   A,B
    OR   C
    JP   NZ,__x80_copy
    ENDIF
    LD   HL,0               ; argc: no arguments
    LD   DE,__x80_argv      ; argv: argv[argc], argv[0] here, is the null pointer C requires
    CALL _main
    IFUSED _atexit
    JP   _exit              ; returning from main is exit(its value): what atexit registered runs
    ENDIF
__x80_exit:
    JP   __x80_exit         ; nothing to return to

; void lv_glyph_rows(uint8_t mask, const uint8_t *shape): the eight rows of an 8 by 8 shape (a
; dot a bit, high bit left) as a cell of lv_cell_buf, two bytes a row. A byte of the screen is
; four dots, the high halves of the colour codes in its high nibble and the low halves in its low
; one: so the row's left four dots are their nibble twice, and the right four theirs, masked with
; `mask` -- F0h for the high half of the colour's code, 0Fh for the low. With s the row's nibbles
; swapped, ((d ^ s) & F0h) ^ s is the left nibble twice and ((d ^ s) & 0Fh) ^ s the right.
_lv_glyph_rows:
    LD   C,A                ; the mask
    LD   DE,_lv_cell_buf
    LD   B,8
glyph_1:
    LD   A,(HL)             ; d
    INC  HL
    PUSH HL
    LD   L,A
    RRCA
    RRCA
    RRCA
    RRCA
    LD   H,A                ; s
    XOR  L
    LD   L,A                ; d ^ s
    AND  0F0H
    XOR  H
    AND  C
    LD   (DE),A
    INC  DE
    LD   A,L
    AND  0FH
    XOR  H
    AND  C
    LD   (DE),A
    INC  DE
    POP  HL
    DEC  B
    JP   NZ,glyph_1
    RET

; ---------------------------------------------------------------------------------------------
; The routines at 8000h. PC1 of the first PPI, through its control word: 02h clears it and opens
; the screen, 03h sets it and closes it. Nothing here touches the stack while the screen is open.
; ---------------------------------------------------------------------------------------------

__lviv_high:
    DISP HIGH_AT

; void lv_fill_screen(void): the 16 KB of the screen zeroed -- colour code 0 everywhere.
_lv_fill_screen:
    LD   A,02H
    OUT  (0C3H),A
    LD   HL,4000H
    LD   BC,4000H
fill_1:
    XOR  A
    LD   (HL),A
    INC  HL
    DEC  BC
    LD   A,B
    OR   C
    JP   NZ,fill_1
    LD   A,03H
    OUT  (0C3H),A
    RET

; void lv_put_cell(uint16_t at, const uint8_t *src): eight rows of two bytes from src (at 8000h
; or above) to the screen at `at`, a row being 64 bytes on.
_lv_put_cell:
    LD   A,02H
    OUT  (0C3H),A
    LD   C,8
cell_1:
    LD   A,(DE)
    LD   (HL),A
    INC  DE
    INC  HL
    LD   A,(DE)
    LD   (HL),A
    INC  DE
    LD   A,L                ; 63 on: the next row's first byte
    ADD  A,63
    LD   L,A
    JP   NC,cell_2
    INC  H
cell_2:
    DEC  C
    JP   NZ,cell_1
    LD   A,03H
    OUT  (0C3H),A
    RET

    ENT
__lviv_high_end:
