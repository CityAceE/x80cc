;; okean_start.asm -- what runs before main on the "Океан-240".
;
; The program is a .COM file: CP/M, which the machine starts from its ROM, loads it at 100h and
; runs it -- from a disk, or the emulator's loader (Emu80: "Загрузить и выполнить"). From there
; the program has the machine to itself:
;
;   the memory    port C1h (the second 8255's port B) is 10h: RAM in all 64 K, the ROM of the
;                 monitor and of CP/M switched out. The screen is the RAM at C000h-FFFFh, the
;                 objects that start as zeros and the stack below it; 0000h-00FFh holds the
;                 interrupts' jumps (0004h the keyboard's, 0010h the timer's).
;   the screen    256 by 256 dots in four colours (port E1h, bit 6), the palette 3 -- black, green,
;                 yellow, white -- cleared (lib/bsp/okean.h).
;   the interrupt controller (80h, 81h) calls 0000h + 4 * level: level 1 the keyboard, level 4
;                 counter 0 of the timer (60h-63h), set to 50 a second; both handled in
;                 lib/bsp/okean.c, interrupts on before main.
;
; main's return, exit, _Exit and abort put the ROM back and start the machine from it, CP/M
; afresh (the monitor's cold start at E000h): the program's memory is CP/M's again.
;
;   x80cc --target=okean -o prog.com prog.c

    device NOSLOT64K
    IFDEF X80_ORG
    org X80_ORG
    ELSE
    org 0x0100
    ENDIF

    DEFINE X80_EXIT_DEFINED     ; so that the runtime leaves __x80_exit to this file

    IFDEF X80_BSS_TOP
__x80_bss_top EQU X80_BSS_TOP
    ELSE
__x80_bss_top EQU 0xC000    ; the screen is C000h-FFFFh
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

__x80_okean_start:
    DI
    LD   A,10H
    OUT  (0C1H),A           ; RAM everywhere, the screen at C000h
    LD   A,40H + 3
    OUT  (0E1H),A           ; 256 by 256 in four colours, the palette 3, page 0, no background
    XOR  A
    OUT  (0C0H),A           ; no vertical scroll
    LD   A,7
    OUT  (0C2H),A           ; nor horizontal: 7 is the screen in its place, as CP/M has it
    ; The screen cleared, from its end down, with no stack yet.
    LD   HL,0
__x80_cls:
    DEC  HL
    LD   (HL),0
    LD   A,H
    CP   0C0H
    JP   NC,__x80_cls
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
    ; calls with that RST, from __x80_rst_table. 10H too, the timer's level 4, which the jumps below take back: the driver gives that
    ; vector no routine.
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
    ; The interrupts: a jump at 0000h + 4 * level for the keyboard's and the timer's; the
    ; controller for the 8080 (16h: interval 4, alone, no fourth word; the table at 0000h), all
    ; levels masked but 1 and 4; the timer's counter 0 a rate of 1 500 000 / 30 000, 50 a second.
    LD   A,0C3H
    LD   (0004H),A
    LD   HL,_ok_isr_key
    LD   (0005H),HL
    LD   (0010H),A
    LD   HL,_ok_isr_tick
    LD   (0011H),HL
    LD   A,16H
    OUT  (80H),A
    XOR  A
    OUT  (81H),A
    LD   A,0EDH
    OUT  (81H),A
    LD   A,34H
    OUT  (63H),A            ; counter 0, low byte then high, mode 2
    LD   A,LOW 30000
    OUT  (60H),A
    LD   A,HIGH 30000
    OUT  (60H),A
    EI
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
    DI
    XOR  A
    OUT  (0C1H),A           ; the ROM back at C000h-FFFFh
    JP   0E000H             ; the monitor's cold start: CP/M afresh

; void ok_beep(uint8_t until, uint16_t loops): a square wave on the speaker, bit 3 of the third
; 8255's port C, set and cleared through its control word (E3h: 07h, 06h), each half 64 + 24 *
; loops T-states -- the interrupts aside -- until the low byte of ok_frames is `until`
; (lib/bsp/okean.c). Loops 1 or more. Written here, as the other machines' beepers are, because
; its length in T-states is what it is for.
    IFUSED _ok_beep
_ok_beep:
    LD   C,A                ; until
    LD   B,6                ; the control word: 06h clears the bit, 07h sets it
ok_beep_1:
    LD   A,B                ; 5
    XOR  1                  ; 7
    LD   B,A                ; 5
    OUT  (0E3H),A           ; 10
    LD   D,H                ; 5
    LD   E,L                ; 5
ok_beep_2:
    DEC  DE                 ; 5
    LD   A,D                ; 5
    OR   E                  ; 4
    JP   NZ,ok_beep_2       ; 10
    LD   A,(_ok_frames)     ; 13
    CP   C                  ; 4
    JP   NZ,ok_beep_1       ; 10
    LD   A,6
    OUT  (0E3H),A           ; quiet
    RET
    ENDIF

    IFDEF X80_RST_CALLS
__x80_rst_table:            ; -mrst-calls: what the jumps at 08H..30H go to (the program defines them)
    DW   __x80_rst08,__x80_rst10,__x80_rst18,__x80_rst20,__x80_rst28,__x80_rst30
    ENDIF
