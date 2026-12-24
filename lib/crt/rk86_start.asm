;; rk86_start.asm -- what runs before main on the "Радио-86РК" and its kin: the Радио-86РК of
;; 16K, the "Микроша", the "Криста", the "Апогей БК-01", the "Партнёр-01.01".
;
; The program is loaded from tape (or by an emulator) where its file says, 0 unless --org says
; otherwise, and started there by the monitor's G directive. The RAM a program has is below the
; monitor's variables and the screen: X80_BSS_TOP, which the driver gives for each machine (7600h;
; 3600h on the 16K, E100h on the Апогей) or --stack-top. The objects that start as zeros go just
; below it, the stack below them. main's return, exit, _Exit and abort go back to the monitor's
; prompt through rk_monitor (lib/bsp/rk86.c), which knows each machine's warm start -- or the one
; -DRK_MONITOR=ADDR names. The console is the monitor's, through its entry points at F800h.
;
;   x80cc --target=rk86 -o prog.rkr prog.c

    device NOSLOT64K
    IFDEF X80_ORG
    org X80_ORG
    ELSE
    org 0x0000
    ENDIF

    DEFINE X80_EXIT_DEFINED     ; so that the runtime leaves __x80_exit to this file

    IFDEF X80_BSS_TOP
__x80_bss_top EQU X80_BSS_TOP
    ELSE
__x80_bss_top EQU 0x7600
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

__x80_rk86_start:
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
    JP   _rk_monitor        ; the monitor's warm start: its prompt again

; void rk_buzz(uint8_t until, uint16_t loops): the Радио-86РК's speaker, its INTE, flipped by EI
; and DI, each half of the wave 81 + 24 * loops T-states, until the low byte of the frames counted
; (lib/bsp/rk86.c, rk_frames: the display controller's interrupt request, bit 5 of its status at
; C001h) is `until`. Only the Радио-86РК's package declares it. Loops 1 or more.
    IFUSED _rk_buzz
_rk_buzz:
    LD   C,A                ; until
    LD   B,0                ; the half: 0 DI, 1 EI
rk_buzz_1:
    LD   A,B                ; 5
    XOR  1                  ; 7
    LD   B,A                ; 5
    JP   Z,rk_buzz_di       ; 10
    EI                      ; 4
    JP   rk_buzz_2          ; 10
rk_buzz_di:
    DI                      ; 4
    JP   rk_buzz_2          ; 10
rk_buzz_2:
    LD   D,H                ; 5
    LD   E,L                ; 5
rk_buzz_3:
    DEC  DE                 ; 5
    LD   A,D                ; 5
    OR   E                  ; 4
    JP   NZ,rk_buzz_3       ; 10
    LD   A,(0C001H)         ; 13
    AND  20H                ; 7
    JP   Z,rk_buzz_1        ; 10
    PUSH HL                 ; a frame: counted
    LD   HL,(_rk_count_frames)
    INC  HL
    LD   (_rk_count_frames),HL
    LD   A,L
    POP  HL
    CP   C
    JP   NZ,rk_buzz_1
    DI                      ; the speaker low
    RET
    ENDIF
