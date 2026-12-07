; zx128_far.asm -- the calls into the pages of the ZX Spectrum 128: assembled after the runtime, last
; but the file the compiler writes to save the pages, so that a module's trampoline, wherever in
; the program it is and whatever IFUSED it is in, names these routines before they come.

; A function in a page, [[x80::bank(n)]], is called through its trampoline in common memory, which
; the compiler writes:
;
;     NAME: PUSH HL / CALL __x80_enterN / CALL NAME__b / JP __x80_leave
;
; __x80_enterN takes the slot of HL for the page that was at C000h, switches page n in, and gives
; HL back; the body then sees its return address, that page and the caller's return address, its
; arguments on the stack after them. __x80_leave switches the page back. Both keep every register
; and the flags: the arguments and the result go through as they are. Only the stack is used, so a
; handler of the interrupt may call such a function too.
    IFUSED __x80_enter0
__x80_enter0:
    PUSH AF
    XOR  A
    JP   __x80_enter
    ENDIF
    IFUSED __x80_enter1
__x80_enter1:
    PUSH AF
    LD   A,1
    JP   __x80_enter
    ENDIF
    IFUSED __x80_enter3
__x80_enter3:
    PUSH AF
    LD   A,3
    JP   __x80_enter
    ENDIF
    IFUSED __x80_enter4
__x80_enter4:
    PUSH AF
    LD   A,4
    JP   __x80_enter
    ENDIF
    IFUSED __x80_enter6
__x80_enter6:
    PUSH AF
    LD   A,6
    JP   __x80_enter
    ENDIF
    IFUSED __x80_enter7
__x80_enter7:
    PUSH AF
    LD   A,7
    JP   __x80_enter
    ENDIF

; The stack: AF, the trampoline's return address, HL, the caller's; A the page.
    IFUSED __x80_enter
__x80_enter:
    PUSH BC
    LD   B,A                ; the page
    LD   HL,6
    ADD  HL,SP              ; where HL is
    LD   A,(BANKM)
    LD   C,(HL)
    LD   (HL),A             ; the page that was there, in bits 0 to 2
    INC  HL
    LD   H,(HL)
    LD   L,C                ; HL as it came
    AND  0F8H
    OR   B
    LD   (BANKM),A          ; before the port, as zx_bank: an interrupt in between sees the new page
    LD   BC,7FFDH
    DB   0EDH,79H           ; OUT (C),A
    POP  BC
    POP  AF
    RET
    ENDIF

; Page A at C000h, kept in BANKM as zx_bank keeps it: a jump from one piece of a function cut into
; pages to another goes through this (backend/pagesplit.c). A and the flags changed.
    IFUSED __x80_switch
__x80_switch:
    PUSH BC
    LD   B,A
    LD   A,(BANKM)
    AND  0F8H
    OR   B
    LD   (BANKM),A
    LD   BC,7FFDH
    DB   0EDH,79H           ; OUT (C),A
    POP  BC
    RET
    ENDIF

; The stack: the page that was at C000h, the caller's return address.
    IFUSED __x80_leave
__x80_leave:
    EX   (SP),HL            ; L: the page
    PUSH AF
    PUSH BC
    LD   A,(BANKM)
    XOR  L
    AND  0F8H
    XOR  L                  ; BANKM's bits 3 to 7, the page's 0 to 2
    LD   (BANKM),A
    LD   BC,7FFDH
    DB   0EDH,79H           ; OUT (C),A
    POP  BC
    POP  AF
    POP  HL
    RET
    ENDIF
