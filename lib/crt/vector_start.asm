; vector_start.asm -- what runs before main, on the Вектор-06Ц.
;
; A program for this machine is a .rom: a binary loaded at 0100h and started there, with the
; boot ROM switched off, interrupts disabled, the registers and the stack undefined
; (Emu80's loader and the machine's own boot ROM both do that). Addresses 0000h to 00FFh are the
; program's to fill: 0038h is where the frame interrupt goes, and the frame interrupt is
; what this machine has instead of a clock.
;
; Memory: 0100h up to 7FFFh is the program's -- code, data and stack -- and 8000h to FFFFh is
; the screen, four planes of 8 KB. The objects that start as zeros are not in the image: they are
; at the top of the program's part, just below 8000h, and the stack is below them (the C
; library's heap is above the image). Assembled before the compiler's output and before the
; runtime, so that this is what lands at 0100h.
;
; The frame interrupt handler, _vc_isr, is the BSP's (lib/bsp/vector06c.c); the jump to it is put
; at 0038h here, and interrupts are enabled by the program itself, in vc_init, once the screen is ready.

    IFDEF X80_VECTOR_KD
; With the quasi-disk's pages (--target=vector-kd, vector_kd_start.asm): the window A000h-DFFFh is
; the upper half of slot 2 of the assembler's ZXSPECTRUM8192 and the lower half of slot 3, and page n
; its pages 2n and 2n + 1 there (MMU __x80_window_slot,2n: codegen.c, x80_mmu_pages); the rest of
; the memory its pages 256 to 259. Its ZXSPECTRUMNEXT, whose slots are 8 KB, is not to be had with
; --i8080.
    device ZXSPECTRUM8192
    MMU 0 3,256
__x80_window EQU 0A000H     ; where the pages are, for the compiler's code (codegen.c, open_page)
    DEFINE __x80_window_slot 2 3
    DEFINE X80_FAR_VECTOR       ; how the runtime's __x80_far_* switch the page (runtime.asm)
    ELSE
    device NOSLOT64K
    ENDIF
    org 0x0100

    DEFINE X80_EXIT_DEFINED     ; __x80_exit below is how exit() ends here too

    IFDEF X80_BSS_TOP
__x80_bss_top EQU X80_BSS_TOP
    ELSE
__x80_bss_top EQU 0x8000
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
__x80_boot:
    DI
    IFDEF X80_VECTOR_KD
; The pages, which the driver put after the image with the code that takes them to the quasi-disk
; (vector_kd_load.asm; link.c, write_vector_kd): before the zeros are cleared, which may be over them.
    JP   __x80_kd_load
__x80_kd_done:
    ENDIF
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
    IFDEF X80_RST_CALLS
    ; -mrst-calls: a jump at each of 08H, 10H .. 30H to the routine the program
    ; calls with that RST, from __x80_rst_table. 0000h-00FFh are the program's.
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
    LD   A,88H              ; the first PPI: A and B out, C's low half out, its high half in
    OUT  (00H),A
    XOR  A
    OUT  (02H),A            ; black border, 256 dots across
    DEC  A
    OUT  (03H),A            ; the screen where it belongs, no keyboard row selected
    LD   A,30H              ; the timer's first counter, mode 0 and no count: silence
    OUT  (08H),A
    LD   A,0C3H             ; JMP _vc_isr at 0038h
    LD   (0038H),A
    LD   HL,_vc_isr
    LD   (0039H),HL
    IFDEF X80_PLATFORM_INIT
    CALL _x80_platform_init ; what the program's platform sets up before main (-DX80_PLATFORM_INIT)
    ENDIF
    LD   HL,0               ; argc: no arguments
    LD   DE,__x80_argv      ; argv: argv[argc], argv[0] here, is the null pointer C requires
    CALL _main
    IFUSED _atexit
    JP   _exit              ; returning from main is exit(its value): what atexit registered runs
    ENDIF
__x80_exit:
    ; A program that returns from main has nothing to return to: it waits, with the interrupt
    ; going, which changes nothing on the screen.
    EI
    HALT
    JP   __x80_exit

    IFDEF X80_RST_CALLS
__x80_rst_table:            ; -mrst-calls: what the jumps at 08H..30H go to (the program defines them)
    DW   __x80_rst08,__x80_rst10,__x80_rst18,__x80_rst20,__x80_rst28,__x80_rst30
    ENDIF
