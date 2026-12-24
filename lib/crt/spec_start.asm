; spec_start.asm -- what runs before main, on the "Специалист".
;
; The machine starts a loaded program at its start address, and by convention a program is
; assembled at 0x0000 and begins there. So address zero holds a jump to
; the setup, which follows at once -- or, with -mrst-calls, after the RST vectors 08H..30H, each
; a jump to one of the six routines the program calls from the most places: a call of one is
; then RST, a byte instead of three, and four T-states more for the jump. On this machine those
; addresses are the start of the program itself, so they are used only when asked for, and the
; frame interrupt's 0x0038 never.
;
; The objects that start as zeros are not in the image. They are at the top of user RAM, just
; below 0x8FE0, where the ROM's own variables begin, and the stack goes below them. Everything
; from there down to the end of the image is the program's: about 36 kilobytes for code, data
; and stack together, which is the number that makes the cost model care about bytes as much as
; about T-states.
;
; Assembled before the compiler's output and before the runtime, so that this is what lands
; at zero.

    device NOSLOT64K
    IFDEF X80_ORG
    org X80_ORG
    ELSE
    org 0x0000
    ENDIF

    DEFINE X80_EXIT_DEFINED     ; __x80_exit below is how exit() ends here too

    ; The objects that start as zeros are not in the image: they are at the top of user RAM, below
    ; the ROM's variables, handed out downwards by each file as it defines them.
    IFDEF X80_BSS_TOP
__x80_bss_top EQU X80_BSS_TOP
    ELSE
__x80_bss_top EQU 0x8FDE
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

    ; A program that plays the timer's second voice (sp_tone2, the MX2) has sp_tone and sp_quiet
    ; that know of it (specialist.c); one that does not, the plain ones, not a byte more.
    IFUSED _sp_tone2
    DEFINE __X80_DEF_sp_tone
_sp_tone EQU __x80_sp_tone_two
    DEFINE __X80_DEF_sp_quiet
_sp_quiet EQU __x80_sp_quiet_two
    ENDIF

__x80_entry:
    JP   __x80_boot
    ; -mrst-calls, and -DX80_RST_CALLS for the assembler: the six routines the program calls from
    ; the most places, called with RST 08H to 30H, each vector a jump to its routine
    ; Without it the startup code starts right here. RST 38H is the frame
    ; interrupt's, where the machine has one.
    IFDEF X80_RST_CALLS
    DEFS 0x0008 - $
    JP   __x80_rst08
    DEFS 0x0010 - $
    JP   __x80_rst10
    DEFS 0x0018 - $
    JP   __x80_rst18
    DEFS 0x0020 - $
    JP   __x80_rst20
    DEFS 0x0028 - $
    JP   __x80_rst28
    DEFS 0x0030 - $
    JP   __x80_rst30
    ENDIF
    ; A program that turns the frame interrupt on -- sp_frames_start (lib/bsp/specialist.c), whose
    ; handler sp_isr is in the program then -- keeps 0038H free for the jump it puts there.
    IFUSED _sp_isr
    IF $ <= 0x0038
    DEFS 0x003B - $
    ENDIF
    ENDIF

__x80_boot:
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
    ; main's return, exit, _Exit and abort: the monitor in ROM, its prompt again, as a program
    ; of the machine leaves -- through sp_monitor (lib/bsp/specialist.c), C800h or what
    ; -DSP_MONITOR=ADDR names.
    JP   _sp_monitor
