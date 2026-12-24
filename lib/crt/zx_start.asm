; zx_start.asm -- what runs before main, on the ZX Spectrum 48.
;
; A program for this machine is a block of code on tape: the loader, a line of BASIC,
; CLEAR 32767: LOAD "" CODE: RANDOMIZE USR 32768, loads it at 8000h and calls it there (the
; tape's file is build_zx.py's). 8000h and up is the RAM the screen does not slow down: below it,
; 4000h-7FFFh, the processor waits for the screen whenever they both want the memory. The image
; goes up from 8000h; the objects that start as zeros are at the top, below FF58h, where BASIC
; keeps the shapes of its user-defined characters, which nothing here uses; the stack below them.
;
; The ROM's frame interrupt stays on, and is the program's clock (FRAMES, 5C78h): it runs on the
; program's stack, and needs IY as BASIC left it, which 8080 code does not touch. So the setup
; is only the stack and the zeros. All of this is 8080 code, which the Z80 runs as it is.
;
; The end of main, and exit, return to BASIC, as a routine called by USR does: the value main
; returned in BC, which is what USR gives (PRINT USR 32768 prints it), on BASIC's own stack, kept
; here before the program's took its place. H'L', which the ROM's calculator wants back as it was,
; is kept and put back too -- 8080 code never touches it, an assembly insert might; IY, which the
; ROM's interrupt needs, C code does not touch either. The interrupt mode is left as the program
; leaves it: an IM 2 routine that ends in the ROM's may go on running under BASIC, a clock on the
; screen say (ParadigmShifter, Spectrum Computing). On the 128 the page and the ROM BASIC had
; (BANKM) come back. EXX is the Z80's, written as a byte, as the code is the 8080's.
;
; Assembled before the compiler's output and before the runtime, so that this is what the image
; starts with.

    IFDEF X80_ZX128
    ; The assembler's device memory keeps the pages apart, as on the machine with pages
    ; (banked_start.asm): ZXSPECTRUM8192's pages 0 to 7 the 128's, in slot 3 at C000h, and 256 to
    ; 258 the common memory below, slots 0 to 2 -- so that the map of what is where (link.c,
    ; write_map) tells a page's names from the rest.
    device ZXSPECTRUM8192
    MMU 0 2,256
__x80_window EQU 0C000H     ; where the pages are, for the compiler's code (codegen.c, open_page)
__x80_window_slot EQU 3
    DEFINE X80_FAR_ZX128        ; how the runtime's __x80_far_* switch the page (runtime.asm)
    ELSE
    device NOSLOT64K
    ENDIF
    IFDEF X80_ORG
    org X80_ORG
    ELSE
    IFDEF X80_ZX128
    org 0x6100            ; CLEAR 24831: the lowest TR-DOS still has room below, all pages loaded
    ELSE
    org 0x8000
    ENDIF
    ENDIF

    DEFINE X80_EXIT_DEFINED     ; __x80_exit below is how exit() ends here too

    IFDEF X80_BSS_TOP
__x80_bss_top EQU X80_BSS_TOP
    ELSE
    IFDEF X80_ZX128
__x80_bss_top EQU 0xC000
    ELSE
__x80_bss_top EQU 0xFF58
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

FRAMES EQU 5C78H

    IFDEF X80_ZX128
; The pages at C000h: how many bytes of each the objects declared [[x80::bank(n)]] take, counted up
; as each is assembled there, and saved by the driver at the end of the assembly.
__x80_bank0_off = 0
__x80_bank1_off = 0
__x80_bank2_off = 0
__x80_bank3_off = 0
__x80_bank4_off = 0
__x80_bank5_off = 0
__x80_bank6_off = 0
__x80_bank7_off = 0
    ENDIF

__x80_entry:
__x80_boot:
    LD   HL,0
    ADD  HL,SP
    LD   (__x80_basic_sp),HL ; BASIC's stack, into the LD SP,nn of the return
    DB   0D9H               ; EXX
    LD   (__x80_basic_hl2),HL ; BASIC's H'L'
    DB   0D9H               ; EXX
    IFDEF X80_ZX128
    LD   A,(BANKM)
    LD   (__x80_basic_bank),A ; and the page and the ROM it had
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
    EI                      ; as BASIC had it: the frames counted
    LD   HL,0               ; argc: no arguments
    LD   DE,__x80_argv      ; argv: argv[argc], argv[0] here, is the null pointer C requires
    CALL _main
    IFUSED _atexit
    JP   _exit              ; returning from main is exit(its value): what atexit registered runs
    ENDIF
__x80_exit:                 ; the status in HL: main's value, or exit's
    DI
    IFDEF X80_ZX128
    LD   A,(__x80_basic_bank)
    LD   (BANKM),A
    LD   BC,7FFDH
    DB   0EDH,79H           ; OUT (C),A: BASIC's page and ROM again
    ENDIF
    LD   B,H                ; what USR gives BASIC
    LD   C,L
    DB   0D9H               ; EXX: BC, the status, kept in BC' meanwhile
    LD   HL,(__x80_basic_hl2)
    DB   0D9H               ; EXX
    EI
__x80_basic_sp EQU $+1      ; in the image: the zeros are cleared after it is written
    LD   SP,0               ; BASIC's stack
    RET
__x80_basic_hl2:
    DW   0
    IFDEF X80_ZX128
__x80_basic_bank:
    DB   0
    ENDIF

; void zx_beep(uint8_t until, uint16_t loops): a square wave on the speaker, bit 4 of port FEh
; (the border's bits, 0 to 2, black), each half 61 + 24 * loops T-states -- the frame interrupt
; aside -- until FRAMES's low byte is `until`. Loops 1 or more. The Z80's T-states: the loop is
; the 8080's instructions, which the Z80 times as it does.
_zx_beep:
    LD   C,A                ; until
    LD   B,0                ; what port FEh gets: the speaker's bit, flipped each half
beep_1:
    LD   A,B                ; 4
    XOR  10H                ; 7
    LD   B,A                ; 4
    OUT  (0FEH),A           ; 11
    LD   D,H                ; 4
    LD   E,L                ; 4
beep_2:
    DEC  DE                 ; 6
    LD   A,D                ; 4
    OR   E                  ; 4
    JP   NZ,beep_2          ; 10
    LD   A,(FRAMES)         ; 13
    CP   C                  ; 4
    JP   NZ,beep_1          ; 10
    RET

    IFDEF X80_ZX128
BANKM EQU 5B5CH

; uint8_t zx_bank(uint8_t page): page `page` at C000h, and the one that was there returned. Bits 0
; to 2 of port 7FFDh, the rest as BANKM, 5B5Ch, has them -- the 48's ROM at 0000h, the screen of
; page 5 -- and BANKM kept with the port, as the 128's ROM wants. The port's address is sixteen bits,
; which only the Z80's OUT (C),A puts out whole: the 8080's OUT (n),A puts A on the high half, and
; the +2A, the +3 and the Scorpion would read 1FFDh for some pages.
    IFUSED _zx_bank
_zx_bank:
    LD   E,A                ; the page
    LD   A,(BANKM)
    LD   D,A                ; what was there
    AND  0F8H
    OR   E
    LD   (BANKM),A
    LD   BC,7FFDH
    DB   0EDH,79H           ; OUT (C),A
    LD   A,D
    AND  7
    RET
    ENDIF
    ENDIF

; The AY-3-8910 sound chip of the 128, the Pentagon, and the 48's AY interfaces: FFFDh selects a
; register and reads it, BFFDh writes it -- sixteen-bit addresses again, so the Z80's OUT (C),r
; and IN A,(C), as zx_bank's. With no chip nothing answers, and nothing happens.
; void zx_ay_write(uint8_t reg, uint8_t value): the register in A, the value in L.
    IFUSED _zx_ay_write
_zx_ay_write:
    LD   BC,0FFFDH
    DB   0EDH,79H           ; OUT (C),A: the register
    LD   B,0BFH
    DB   0EDH,69H           ; OUT (C),L: its value
    RET
    ENDIF

; uint8_t zx_ay_read(uint8_t reg): what register `reg` holds.
    IFUSED _zx_ay_read
_zx_ay_read:
    LD   BC,0FFFDH
    DB   0EDH,79H           ; OUT (C),A: the register
    DB   0EDH,78H           ; IN A,(C)
    RET
    ENDIF
