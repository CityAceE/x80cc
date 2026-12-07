;; msx_start.asm -- what runs before main on the MSX: the program is a cartridge.
;
; The image is the cartridge's ROM from 4000h (lib/bsp/msx.h). It starts with the header the
; BIOS looks for in every slot as the machine starts: the letters AB and the address of INIT,
; which the BIOS calls -- this startup, which never returns: the machine is the program's from
; then on, BASIC is not started. Up to 16 K the ROM is page 1, 4000h-7FFFh, where the BIOS found
; it; a longer image, up to 32 K, is pages 1 and 2, and the second is turned on here, at 8000h,
; through the BIOS's ENASLT in the same slot as the first. The driver fills the file up to 16 or
; 32 K (link.c, write_msx_rom).
;
;   the pages     a program bigger than that is a MegaROM for the ASCII16 mapper: the image page
;                 0, 16 K at 4000h, and more of 16 K at 8000h, the page's number written to 7000h,
;                 1 to 255, page p at p * 16 K in the file (link.c, write_msx_rom). The compiler
;                 places its functions and their constant data there when it does not fit
;                 (driver/pages.c), or [[x80::bank(n)]] does; calls into them go through
;                 lib/crt/msx_far.asm. Page 1 is at 8000h at the start; the driver says X80_PAGES
;                 when the program has pages.
;   the memory    the ROM of the BIOS in page 0, 0000h-3FFFh, as the machine has it; the RAM of
;                 page 3, C000h-FFFFh, the BIOS's work area at F380h and above. The variables are
;                 below F380h -- those with initial values too, which are copied here from the ROM
;                 (X80_ROM_DATA, as --target=bin --ram has them: lib/crt/bin_start.asm) -- the
;                 stack below them, and the heap from C000h. Any MSX with 16 K of RAM or more.
;   the screen    text, 40 by 24 (SCREEN 0, WIDTH 40), white on blue, which putchar writes with
;                 the BIOS's CHPUT (lib/bsp/msx.c).
;   the interrupt the BIOS's, at the frame: it counts JIFFY, reads the keyboard, and the program
;                 runs with it on.
;   F1..F10       type 81h..8Ah: the function keys' strings, which BASIC would have set, are
;                 each one character.
;
; main's return, exit, _Exit and abort silence the sound chip and stop: the screen stays as it is,
; until the machine is reset.
;
;   x80cc --target=msx -o prog.rom prog.c

    ; The assembler's device memory keeps the pages apart: ZXSPECTRUM8192's pages 256 to 259 the
    ; machine's 64 K, slots 0, 1 and 3, and the cartridge's pages in slot 2.
    device ZXSPECTRUM8192
    MMU 0 3,256
__x80_window EQU 8000H      ; where the pages are, for the compiler's code (codegen.c, open_page)
__x80_window_slot EQU 2
    DEFINE X80_FAR_MSX          ; how the runtime's __x80_far_* switch the page (runtime.asm)
    org 0x4000

    DEFINE X80_EXIT_DEFINED     ; so that the runtime leaves __x80_exit to this file

    IFDEF X80_BSS_TOP
__x80_ram_top EQU X80_BSS_TOP
    ELSE
__x80_ram_top EQU 0xF380    ; the BIOS's work area above
    ENDIF
    IFDEF X80_PAGES
__x80_page EQU __x80_ram_top - 1 ; the page at 8000h, as the mapper is not read back
__x80_bss_top EQU __x80_page
    ELSE
__x80_bss_top EQU __x80_ram_top
    ENDIF
__x80_bss_off = 0
__x80_xlat_head = 0         ; the chain of the program's function -> interrupt copy tables
__x80_data_link = 0         ; the chain of the variables' values

ENASLT EQU 0024H            ; A the slot, H the page's high byte: that slot's memory there
CHGCLR EQU 0062H            ; the colours of FORCLR, BAKCLR and BDRCLR to the screen
INITXT EQU 006CH            ; SCREEN 0, cleared
GICINI EQU 0090H            ; the sound chip quiet
RSLREG EQU 0138H            ; A the primary slots of the four pages
LINL40 EQU 0F3AEH           ; SCREEN 0's width
CRTCNT EQU 0F3B1H           ; the lines of the screen
CNSDFG EQU 0F3DEH           ; whether the function keys are shown on the last
FORCLR EQU 0F3E9H           ; the ink, then BAKCLR the paper, BDRCLR the border
FNKSTR EQU 0F87FH           ; the ten function keys' strings, 16 bytes each
EXPTBL EQU 0FCC1H           ; for each primary slot, bit 7: whether it is expanded
SLTTBL EQU 0FCC5H           ; for each, its secondary slots' register

; The cartridge's header: AB, INIT, and no BASIC statement, device or program.
__x80_entry:
    DB   "AB"
    DW   __x80_msx_start
    DW   0, 0, 0
    DB   0, 0, 0, 0, 0, 0

__x80_msx_start:
    DI
    LD   HL,(__x80_bss_top-__x80_bss_size) & 0FFFFH
    LD   SP,HL              ; the stack below the variables
    ; Page 2 the cartridge's too, when the image reaches 8000h or it has pages: the slot of page
    ; 1, which RSLREG gives in bits 2 and 3 -- and if that slot is expanded, its secondary slot
    ; from SLTTBL -- as ENASLT wants it, 1000SSPP or 000000PP.
    IFNDEF X80_PAGES
    LD   A,HIGH (__x80_rom_end - 1)
    CP   80H
    JP   C,__x80_one_page
    ENDIF
    CALL RSLREG
    RRCA
    RRCA
    AND  3
    LD   C,A
    LD   B,0
    LD   HL,EXPTBL
    ADD  HL,BC
    LD   A,(HL)
    AND  80H
    OR   C
    JP   P,__x80_slot       ; not expanded: the primary slot alone
    LD   C,A
    INC  HL
    INC  HL
    INC  HL
    INC  HL                 ; SLTTBL, four bytes on, for the same slot
    LD   A,(HL)
    AND  0CH                ; page 1's secondary slot, in the bits ENASLT wants it in
    OR   C
__x80_slot:
    LD   H,80H
    CALL ENASLT
    DI
    IFDEF X80_PAGES
    ; ASCII16: page 0 at 4000h, as it starts, and page 1 at 8000h.
    XOR  A
    LD   (6000H),A
    INC  A
    LD   (7000H),A
    LD   (__x80_page),A
    ENDIF
__x80_one_page:
    ; The variables that start as zeros.
    LD   HL,(__x80_bss_top-__x80_bss_size) & 0FFFFH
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
    ; And those with values, from the chain of their links in the image: the link before, the
    ; length, the place in RAM, then the bytes.
    LD   HL,__x80_data_chain
__x80_copy_next:
    LD   A,H
    OR   L
    JP   Z,__x80_copied
    LD   E,(HL)
    INC  HL
    LD   D,(HL)
    INC  HL
    PUSH DE                 ; the link before
    LD   C,(HL)
    INC  HL
    LD   B,(HL)
    INC  HL                 ; the length
    LD   E,(HL)
    INC  HL
    LD   D,(HL)
    INC  HL                 ; the place
    IFDEF X80_Z80_BLOCK
    LDIR                    ; -mcpu=z80: the whole loop
    ELSE
__x80_copy_byte:
    LD   A,(HL)
    LD   (DE),A
    INC  HL
    INC  DE
    DEC  BC
    LD   A,B
    OR   C
    JP   NZ,__x80_copy_byte
    ENDIF
    POP  HL
    JP   __x80_copy_next
__x80_copied:
    ; The function keys: F1..F10 (F6..F10 with SHIFT) each the one character 81h..8Ah.
    LD   HL,FNKSTR
    LD   DE,16
    LD   A,81H
__x80_fkey:
    LD   (HL),A
    INC  HL
    LD   (HL),0
    DEC  HL
    ADD  HL,DE
    INC  A
    CP   8BH
    JP   NZ,__x80_fkey
    ; The screen: SCREEN 0, 40 by 24, white on blue, the function keys not shown.
    LD   A,40
    LD   (LINL40),A
    LD   A,24
    LD   (CRTCNT),A
    XOR  A
    LD   (CNSDFG),A
    LD   HL,FORCLR
    LD   (HL),15
    INC  HL
    LD   (HL),4
    INC  HL
    LD   (HL),4
    CALL INITXT
    CALL CHGCLR
    EI
    LD   HL,0               ; argc: no arguments
    LD   DE,__x80_argv      ; argv: argv[argc], argv[0] here, is the null pointer C requires
    CALL _main
    IFUSED _atexit
    JP   _exit              ; returning from main is exit(its value): what atexit registered runs
    ENDIF
__x80_exit:
    CALL GICINI             ; the sound off
    EI
__x80_stop:
    HALT                    ; the frames go on, the screen stays
    JP   __x80_stop
