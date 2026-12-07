; banked_far.asm -- the calls into the pages of x80run's machine with pages (--target=banked): those
; of zx128_far.asm, with the page switched by OUT (10h),A, the 8080's own, and kept in __x80_page,
; as the port is not read back. Assembled after the runtime and the program, so that whatever names
; these routines comes before them; __x80_enterN, one for each page a trampoline names, the driver
; writes just before this file (link.c, write_pages_asm):
;
;     __x80_enterN: PUSH AF / LD A,N / JP __x80_enter
;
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

__x80_page_port EQU 10H

; uint8_t banked_page(uint8_t page) (<banked.h>): page `page` at C000h, and the one that was there
; returned.
    IFUSED _banked_page
_banked_page:
    LD   HL,__x80_page
    LD   E,(HL)             ; what was there
    LD   (HL),A             ; before the port: an interrupt in between sees the new page
    OUT  (__x80_page_port),A
    LD   A,E
    RET
    ENDIF

; uint8_t banked_now(void) (<banked.h>): the page at C000h.
    IFUSED _banked_now
_banked_now:
    LD   A,(__x80_page)
    RET
    ENDIF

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
    OUT  (__x80_page_port),A
    POP  BC
    POP  AF
    RET
    ENDIF

; The stack: the page that was at C000h, the caller's return address.
    IFUSED __x80_leave
__x80_leave:
    EX   (SP),HL            ; L: the page
    PUSH AF
    LD   A,L
    LD   (__x80_page),A
    OUT  (__x80_page_port),A
    POP  AF
    POP  HL
    RET
    ENDIF

; Page A at C000h, noted where the trampolines find it: a jump from one piece of a function cut
; into pages to another goes through this (backend/pagesplit.c). A changed.
    IFUSED __x80_switch
__x80_switch:
    LD   (__x80_page),A
    OUT  (__x80_page_port),A
    RET
    ENDIF

; The page at C000h: page 0 at the start, as x80run starts.
    IFUSED __x80_page
__x80_page:
    DB   0
    ENDIF
