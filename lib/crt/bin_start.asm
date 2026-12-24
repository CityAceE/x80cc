;; bin_start.asm -- what runs before main in a bare binary (--target=bin): no machine, no ROM, nothing
;; but the 8080.
;
; The image goes where --org says (X80_ORG, 0 by default) and starts there. The objects that start
; as zeros go just below --stack-top (X80_BSS_TOP, which the driver insists on: there is no machine
; to take it from), the stack below them. main is called as a subroutine: the stack pointer it was
; started with is kept, and main's return, exit, _Exit and abort go back to whoever started the
; image -- with a CALL, a monitor's G directive -- on its own stack, the status in HL. There is no
; putchar: a program that prints defines its own, and printf and puts use it.
;
; With --no-startup (X80_NO_STARTUP) none of that runs: the image starts with a jump to main, which
; runs on the stack it was started with and returns to its caller; the objects that start as zeros
; are zeros in the image, at its end (X80_BSS_IN_IMAGE, lib/crt/runtime.asm), so that nothing has
; to clear them -- or, with --stack-top as well, below that, where the caller clears them: code in
; ROM, its variables in RAM. exit, _Exit and abort halt; main's return does not run what atexit
; registered.
;
;   x80cc --target=bin --org=0x4000 --stack-top=0x7600 -o prog.bin prog.c
;
; With --ram=ADDR (X80_ROM_DATA, X80_RAM) the image is in ROM and the RAM starts at ADDR. A
; variable with an initial value then has its place in RAM among the zeros (codegen.c,
; gen_data_object), and its bytes stay in the image after a link of a chain -- the link before,
; the length, the place -- that the startup goes along, copying, once the zeros are cleared. The
; heap starts at ADDR (lib/crt/runtime.asm).
;
;   x80cc --target=bin --org=0 --ram=0xC000 --stack-top=0xDFF0 -o prog.bin prog.c

;
; With --page-window=ADDR:SIZE (X80_PAGE_WINDOW, X80_PAGE_SIZE) the machine has pages of memory in a
; window there: [[x80::bank(n)]], lib/crt/banked_far.asm. The program's own banked_select switches
; them; the startup has it switch the first one in before main. The assembler's device memory keeps
; the pages apart as in banked_start.asm: 0 to 255 in the slot of 16 KB that the window is in, one
; each whatever its size, 256 to 259 the common memory.
;
;   x80cc --target=bin --org=0x100 --stack-top=0xE000 --page-window=0xE000:0x2000 -o prog.bin prog.c
;
; With --data-window=ADDR as well (X80_DATA_WINDOW) the objects in pages have a window of their own,
; switched by banked_select_data, and __x80_data_page is the page there.

    IFDEF X80_PAGE_WINDOW
    device ZXSPECTRUM8192
    MMU 0 3,256
__x80_window EQU X80_PAGE_WINDOW
__x80_window_slot EQU X80_PAGE_WINDOW >> 14
__x80_window_home EQU 256 + __x80_window_slot
    DEFINE X80_FAR_PORT         ; how the runtime's __x80_far_* switch the page (runtime.asm):
    DEFINE X80_FAR_OWN          ; by banked_select
    IFDEF X80_DATA_WINDOW
__x80_data_window EQU X80_DATA_WINDOW ; or by banked_select_data, in a window of their own
    ENDIF
    ELSE
    device NOSLOT64K
    ENDIF
    IFDEF X80_ORG
    org X80_ORG
    ELSE
    org 0x0000
    ENDIF
    IFDEF X80_PAGE_WINDOW
__x80_entry:                ; where the image is saved from (link.c, write_pages_asm)
    ENDIF

__x80_bss_off = 0
__x80_xlat_head = 0         ; the chain of the program's function -> interrupt copy tables
__x80_data_link = 0         ; the chain of the variables' values, --ram
    IFDEF X80_PAGE_WINDOW
__x80_bss_off = __x80_bss_off + 1
__x80_page EQU __x80_bss_top - 1 ; the page in the window: the port, whatever it is, is not read back
    IFDEF X80_DATA_WINDOW
__x80_bss_off = __x80_bss_off + 1
__x80_data_page EQU __x80_bss_top - 2 ; and in the data's
    ENDIF
    ENDIF

    IFDEF X80_NO_STARTUP

    IFDEF X80_BSS_TOP
__x80_bss_top EQU X80_BSS_TOP
    ELSE
__x80_bss_top EQU __x80_bss_image + __x80_bss_size
    ENDIF

__x80_bin_start:
    JP   _main

    ELSE

    DEFINE X80_EXIT_DEFINED     ; so that the runtime leaves __x80_exit to this file

__x80_bss_top EQU X80_BSS_TOP
    IFDEF X80_BSS_AFTER_IMAGE   ; --zeros=after: the zeros right after the image, the stack from the top
    IFDEF X80_STACK_TOP
__x80_stack_top EQU X80_STACK_TOP
    ELSE
__x80_stack_top EQU __x80_bss_top
    ENDIF
    ENDIF
__x80_bss_off = __x80_bss_off + 2
__x80_bin_sp EQU __x80_bss_top - __x80_bss_off ; the stack pointer the image was started with

__x80_bin_start:
    LD   HL,0
    ADD  HL,SP
    EX   DE,HL              ; the caller's stack pointer, kept in DE while the zeros are cleared
    IFDEF X80_BSS_AFTER_IMAGE
    LD   SP,__x80_stack_top & 0FFFFH
    LD   HL,(__x80_bss_top-__x80_bss_size) & 0FFFFH
    ELSE
    LD   HL,(__x80_bss_top-__x80_bss_size) & 0FFFFH
    LD   SP,HL              ; the stack below them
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
    PUSH DE                 ; the caller's stack pointer, kept
    LD   D,H
    LD   E,L
    INC  DE
    LDIR
    POP  DE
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
    IFDEF X80_ROM_DATA
    PUSH DE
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
    INC  HL                 ; the place in RAM; the bytes follow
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
    POP  DE
    ENDIF
    EX   DE,HL
    LD   (__x80_bin_sp),HL
    IFDEF X80_PAGE_WINDOW
    LD   A,X80_PAGE_FIRST
    LD   (__x80_page),A
    CALL _banked_select
    IFDEF X80_DATA_WINDOW
    LD   A,X80_PAGE_FIRST
    LD   (__x80_data_page),A
    CALL _banked_select_data
    ENDIF
    ENDIF
    LD   HL,0               ; argc: no arguments
    LD   DE,__x80_argv      ; argv: argv[argc], argv[0] here, is the null pointer C requires
    CALL _main
    IFUSED _atexit
    JP   _exit              ; returning from main is exit(its value): what atexit registered runs
    ENDIF
__x80_exit:
    EX   DE,HL              ; the status
    LD   HL,(__x80_bin_sp)
    LD   SP,HL              ; the caller's stack, its return address on top
    EX   DE,HL
    RET

    ENDIF
