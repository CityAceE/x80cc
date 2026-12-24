;; test_start.asm -- what runs before main on the test machine of x80run.
;
; The program is assembled at 0x100 after this, the stack starts at the top of memory, and how the
; program ended goes to port 3, which x80run turns into its exit status: main's return value, or
; what exit, _Exit or abort were given (they call __x80_exit, which this file defines, so the
; runtime's halting one is not assembled).
;
;   sjasmplus --i8080 --raw=t.bin lib/crt/test_start.asm t.s <libraries> lib/crt/testio.asm \
;             lib/crt/runtime.asm
;   x80run --org=0x100 t.bin

    IFNDEF X80_BANKED          ; banked_start.asm has its device, with the pages
    device NOSLOT64K
    ENDIF
    org 0x0100

    DEFINE X80_EXIT_DEFINED     ; so that the runtime leaves __x80_exit to this file

    IFDEF X80_BSS_TOP
__x80_bss_top EQU X80_BSS_TOP
    ELSE
    IFDEF X80_BANKED
__x80_bss_top EQU 0xC000    ; below the window of the pages
    ELSE
__x80_bss_top EQU 0xFFFE    ; the objects that start as zeros: at the top of memory, short of
                            ; it, so that a pointer just past the last of them is not 0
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

__x80_entry:
__x80_test_start:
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
    LD   A,L
    OUT  (3),A
    LD   A,H
    OUT  (3),A
    HALT
    JP   __x80_exit
