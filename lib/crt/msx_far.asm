; msx_far.asm -- the calls into the pages of the MSX's cartridge (--target=msx): those of
; banked_far.asm, with the page at 8000h switched by the ASCII16 mapper -- its number written to
; 7000h. The mapper is not read back, so the page is kept in __x80_page as well, a byte of the RAM
; above the variables (msx_start.asm). Assembled after the runtime and the program, so that whatever
; names these routines comes before them; __x80_enterN, one for each page a trampoline names, the
; driver writes just before this file (link.c, write_pages_asm):
;
;     __x80_enterN: PUSH AF / LD A,N / JP __x80_enter
;
; A function in a page is called through its trampoline in common memory, which the compiler
; writes:
;
;     NAME: PUSH HL / CALL __x80_enterN / CALL NAME__b / JP __x80_leave
;
; __x80_enterN takes the slot of HL for the page that was at 8000h, switches page n in, and gives
; HL back; the body then sees its return address, that page and the caller's return address, its
; arguments on the stack after them. __x80_leave switches the page back. Both keep every register
; and the flags: the arguments and the result go through as they are. Only the stack is used, so the
; BIOS's interrupt -- which keeps to page 0 and the RAM -- finds the pages as they are.

__x80_mapper EQU 7000H      ; ASCII16's register of 8000h-BFFFh

; The stack: AF, the trampoline's return address, HL, the caller's; A the page.
    IFUSED __x80_enter
__x80_enter:
    PUSH BC
    LD   B,A                ; the page
    LD   HL,6
    ADD  HL,SP              ; where HL is
    LD   A,(__x80_page)
    LD   C,(HL)
    LD   (HL),A             ; the page that was there
    INC  HL
    LD   H,(HL)
    LD   L,C                ; HL as it came
    LD   A,B
    LD   (__x80_page),A
    LD   (__x80_mapper),A
    POP  BC
    POP  AF
    RET
    ENDIF

; The stack: the page that was at 8000h, the caller's return address.
    IFUSED __x80_leave
__x80_leave:
    EX   (SP),HL            ; L: the page
    PUSH AF
    LD   A,L
    LD   (__x80_page),A
    LD   (__x80_mapper),A
    POP  AF
    POP  HL
    RET
    ENDIF

; Page A at 8000h, noted where the trampolines find it: a jump from one piece of a function cut
; into pages to another goes through this (backend/pagesplit.c).
    IFUSED __x80_switch
__x80_switch:
    LD   (__x80_page),A
    LD   (__x80_mapper),A
    RET
    ENDIF
