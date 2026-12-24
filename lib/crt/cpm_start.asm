;; cpm_start.asm -- what runs before main in a CP/M 2.2 program (a .COM file).
;
; CP/M loads the program at 0x100 and calls it with the BDOS's entry at 5; the program may use
; memory up to the BDOS, whose address is at 6. The objects that start as zeros go right after
; the image, and are not in the file: x80cc assembles the program twice, the second time with
; X80_BSS_TOP the image's end and their size (X80_BSS_AFTER_IMAGE says so); the stack starts
; below the BDOS, wherever this CP/M has it -- at CC00h on a Корвет, E400h on a usual 64 KB one. If the
; BDOS is below the zeros' end and a page for the stack, the program goes straight back to the
; CCP. With --stack-top the zeros go just below it, and the stack below them.
; main's return, exit, _Exit and abort end in a warm boot (JP 0). putchar writes a character with
; BDOS function 2, a newline as CR LF, as CP/M's console wants; getchar reads one with function 1.
;
;   x80cc -S -O2 --no-startup -o prog.s prog.c
;   sjasmplus --i8080 --raw=prog.com lib/crt/cpm_start.asm prog.s <libraries> \
;             lib/crt/runtime.asm lib/crt/runtime32.asm

    device NOSLOT64K
    org 0x0100

    DEFINE X80_EXIT_DEFINED     ; so that the runtime leaves __x80_exit to this file

    IFDEF X80_BSS_TOP
__x80_bss_top EQU X80_BSS_TOP
    ELSE
__x80_bss_top EQU 0xD000
    ENDIF
__x80_bss_off = 0
__x80_xlat_head = 0         ; the chain of the program's function -> interrupt copy tables

__x80_cpm_start:
    IFDEF X80_STACK_TOP
    LD   SP,X80_STACK_TOP & 0FFFFH ; --stack-top and --zeros=after: the zeros after the image all the same
    LD   HL,(__x80_bss_top-__x80_bss_size) & 0FFFFH
    ELSE
    IFDEF X80_BSS_AFTER_IMAGE
    ; The BDOS's page above the zeros' end and a page for the stack -- or straight back to the CCP,
    ; by its own stack, which is still this one, before anything is touched. How high the BDOS
    ; must be x80cc says when it builds the program.
    LD   A,(7)
    CP   HIGH (__x80_bss_top + 0FFH) + 1
    RET  C
    LD   H,A            ; the stack from the BDOS's page down: its entry, at 6, is six bytes into it,
    LD   L,0            ; past the serial number CP/M 2.2 has there (Error404, zx-pk.ru)
    LD   SP,HL
    LD   HL,(__x80_bss_top-__x80_bss_size) & 0FFFFH
    ELSE
    LD   HL,(__x80_bss_top-__x80_bss_size) & 0FFFFH
    LD   SP,HL          ; the stack below them
    ENDIF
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
    ; calls with that RST, from __x80_rst_table. CP/M leaves 08H..37H to the program.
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
    IF EXIST __x80_main_args
    CALL __x80_cpm_args     ; HL = argc, DE = argv: the command line's words (runtime.asm)
    ELSE
    LD   HL,0               ; argc: no arguments
    LD   DE,__x80_argv      ; argv: argv[argc], argv[0] here, is the null pointer C requires
    ENDIF
    CALL _main
    IFUSED _atexit
    JP   _exit              ; returning from main is exit(its value): what atexit registered runs
    ENDIF
__x80_exit:
    JP   0                  ; a warm boot: back to CP/M

; int putchar(int c): the character in L, given back in HL.
_putchar:
    PUSH HL
    LD   A,L
    CP   10
    JP   NZ,__x80_putc
    LD   E,13               ; a newline is CR LF on CP/M's console
    LD   C,2
    CALL 5
    POP  HL
    PUSH HL
__x80_putc:
    LD   E,L
    LD   C,2
    CALL 5
    POP  HL
    RET

; int getchar(void): a character from the console with BDOS function 1, which echoes it; ^Z,
; CP/M's end of a text, is EOF.
_getchar:
    LD   C,1
    CALL 5
    LD   L,A
    LD   H,0
    CP   1AH
    RET  NZ
    LD   HL,-1
    RET

    IFDEF X80_RST_CALLS
__x80_rst_table:            ; -mrst-calls: what the jumps at 08H..30H go to (the program defines them)
    DW   __x80_rst08,__x80_rst10,__x80_rst18,__x80_rst20,__x80_rst28,__x80_rst30
    ENDIF
