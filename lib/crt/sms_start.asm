;; sms_start.asm -- what runs before main on the Sega Master System: the program is a cartridge.
;
; The image is the cartridge's ROM from 0000h, 32 K with no mapper, and the console starts it at
; 0000h: there is no ROM of routines, only the chips (lib/bsp/sms.h). The driver fills the file up
; to 32 K and puts the header the BIOS checks at 7FF0h (link.c, write_sms). From here:
;
;   0000h         DI, IM 1, and on to the setup below
;   0038h         the frame interrupt: the video chip's, at the end of each picture -- sms_isr
;                 (lib/bsp/sms.c), which counts sms_frames and calls the program's sms_on_frame
;   0066h         the Pause button, an NMI: sms_paused set, for the program to see
;   the pages     a program bigger than the 32 K has more of the cartridge's ROM in pages of
;                 16 K at 8000h, through Sega's mapper -- the page's number written to FFFFh --
;                 2 to 255, page p at p * 16 K in the file (link.c, write_sms). The compiler
;                 places its functions and their constant data there when it does not fit
;                 (driver/pages.c), or [[x80::bank(n)]] does; calls into them go through
;                 lib/crt/sms_far.asm. The driver says X80_PAGES when the program has pages;
;                 the mapper is then set as the console starts it, page 2 at 8000h.
;   the memory    the RAM is C000h-DFFFh. The variables are below DFF0h -- those with initial
;                 values too, which are copied here from the ROM (X80_ROM_DATA, as --target=bin
;                 --ram has them: lib/crt/bin_start.asm) -- the stack below them, the heap from
;                 C000h. The bytes from DFFCh are the mapper's registers' copies; left alone.
;   the video     mode 4: the cells' names at 3800h, the sprites' table at 3F00h, none shown;
;                 the video memory cleared, the palette sms.h's sixteen colours (for the sprites
;                 too), the picture on and its interrupt.
;   the sound     the four channels of the SN76489 quiet.
;
; main's return, exit, _Exit and abort silence the sound and stop: the picture stays, the frames
; go on, until the console is reset.
;
; The Z80's own instructions -- IM 1, RETN -- are bytes here: x80cc assembles for the 8080.
;
;   x80cc --target=sms -o prog.sms prog.c

    ; The assembler's device memory keeps the pages apart: ZXSPECTRUM8192's pages 256 to 259 the
    ; cartridge's first 32 K and the RAM, slots 0, 1 and 3, and the cartridge's pages in slot 2.
    device ZXSPECTRUM8192
    MMU 0 3,256
__x80_window EQU 8000H      ; where the pages are, for the compiler's code (codegen.c, open_page)
__x80_window_slot EQU 2
    DEFINE X80_FAR_SMS          ; how the runtime's __x80_far_* switch the page (runtime.asm)
    org 0x0000

    DEFINE X80_EXIT_DEFINED     ; so that the runtime leaves __x80_exit to this file

    IFDEF X80_BSS_TOP
__x80_bss_top EQU X80_BSS_TOP
    ELSE
__x80_bss_top EQU 0xDFF0
    ENDIF
__x80_bss_off = 0
__x80_xlat_head = 0         ; the chain of the program's function -> interrupt copy tables
__x80_data_link = 0         ; the chain of the variables' values

; sms_paused (sms.h): set by the Pause button's NMI below. Among the zeros.
__x80_bss_off = __x80_bss_off + 1
_sms_paused EQU __x80_bss_top - __x80_bss_off

VDP_DATA EQU 0BEH
VDP_CTL EQU 0BFH
PSG EQU 7FH

__x80_entry:
__x80_sms_entry:
    DI
    DB   0EDH, 56H          ; IM 1
    JP   __x80_sms_start
    DS   38H - $, 0FFH
    JP   _sms_isr           ; 0038h: the frame
    DS   66H - $, 0FFH
    PUSH AF                 ; 0066h: the Pause button
    LD   A,1
    LD   (_sms_paused),A
    POP  AF
    DB   0EDH, 45H          ; RETN

__x80_sms_start:
    LD   HL,(__x80_bss_top-__x80_bss_size) & 0FFFFH
    LD   SP,HL              ; the stack below the variables
    IFDEF X80_PAGES
    ; Sega's mapper as the console starts it: pages 0, 1 and 2 at 0000h, 4000h and 8000h, the
    ; cartridge's ROM. Its registers at FFFCh-FFFFh are written into the RAM too, at DFFCh-DFFFh,
    ; where they are read back.
    XOR  A
    LD   (0FFFCH),A
    LD   (0FFFDH),A
    INC  A
    LD   (0FFFEH),A
    INC  A
    LD   (0FFFFH),A
    ENDIF
    ; The video chip: its status read, so that a write to the control port is a first byte; its
    ; registers, the picture off; then all its memory cleared, sixteen K of zeros.
    IN   A,(VDP_CTL)
    LD   HL,__x80_vdp_regs
    LD   B,80H
__x80_vdp_reg:
    LD   A,(HL)
    OUT  (VDP_CTL),A
    LD   A,B
    OUT  (VDP_CTL),A
    INC  HL
    INC  B
    LD   A,B
    CP   80H + 11
    JP   NZ,__x80_vdp_reg
    XOR  A
    OUT  (VDP_CTL),A
    LD   A,40H
    OUT  (VDP_CTL),A        ; writing from 0000h
    LD   BC,4000H
__x80_vram:
    XOR  A
    OUT  (VDP_DATA),A
    DEC  BC
    LD   A,B
    OR   C
    JP   NZ,__x80_vram
    XOR  A
    OUT  (VDP_CTL),A
    LD   A,3FH | 40H
    OUT  (VDP_CTL),A        ; 3F00h, the sprites' table
    LD   A,0D0H
    OUT  (VDP_DATA),A       ; the first sprite's line D0h: the table ends before it
    XOR  A
    OUT  (VDP_CTL),A
    LD   A,0C0H
    OUT  (VDP_CTL),A        ; the palette from colour 0
    LD   C,2
__x80_cram_twice:           ; the background's sixteen, then the sprites'
    LD   HL,__x80_sms_palette
    LD   B,16
__x80_cram:
    LD   A,(HL)
    OUT  (VDP_DATA),A
    INC  HL
    DEC  B
    JP   NZ,__x80_cram
    DEC  C
    JP   NZ,__x80_cram_twice
    CALL __x80_sms_quiet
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
    ; The picture on, and its interrupt.
    LD   A,60H
    OUT  (VDP_CTL),A
    LD   A,81H
    OUT  (VDP_CTL),A
    EI
    LD   HL,0               ; argc: no arguments
    LD   DE,__x80_argv      ; argv: argv[argc], argv[0] here, is the null pointer C requires
    CALL _main
    IFUSED _atexit
    JP   _exit              ; returning from main is exit(its value): what atexit registered runs
    ENDIF
__x80_exit:
    CALL __x80_sms_quiet
    EI
__x80_stop:
    HALT                    ; the frames go on, the picture stays
    JP   __x80_stop

; The four channels of the sound chip at their quietest: the volume of each 15, silence.
__x80_sms_quiet:
    LD   A,9FH
    OUT  (PSG),A
    LD   A,0BFH
    OUT  (PSG),A
    LD   A,0DFH
    OUT  (PSG),A
    LD   A,0FFH
    OUT  (PSG),A
    RET

; The video chip's registers 0 to 10: mode 4; the picture off, no interrupt (set on above);
; the names at 3800h; two that must be all ones; the sprites' table at 3F00h, their tiles from
; 0000h; the border colour 0; no scrolling; no line interrupt.
__x80_vdp_regs:
    DB   04H, 00H, 0FFH, 0FFH, 0FFH, 0FFH, 0FBH, 00H, 00H, 00H, 0FFH

; The palette, two bits each of blue, green and red (00BBGGRR): sms.h's SMS_BLACK..SMS_WHITE,
; then the same darker, grey for black, and light grey for white.
__x80_sms_palette:
    DB   00H, 30H, 0CH, 3CH, 03H, 33H, 0FH, 3FH
    DB   15H, 20H, 08H, 28H, 02H, 22H, 0AH, 2AH
