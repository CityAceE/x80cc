; vector_far.asm -- the calls into the pages of the Вектор-06Ц's quasi-disk (--target=vector-kd):
; those of banked_far.asm, with the window A000h-DFFFh switched by the quasi-disk's port 10h -- 20h +
; the page on, 0 off -- and kept in _vc_kd_port (lib/bsp/vector06c.c), as the port is not read back.
; Assembled after the runtime and the program, so that whatever names these routines comes before
; them; __x80_enterN, one for each page a trampoline names, the driver writes just before this file
; (link.c, write_pages_asm):
;
;     __x80_enterN: PUSH AF / LD A,N / JP __x80_enter
;
; A function in a page, [[x80::bank(n)]], is called through its trampoline in common memory, which
; the compiler writes:
;
;     NAME: PUSH HL / CALL __x80_enterN / CALL NAME__b / JP __x80_leave
;
; __x80_enterN takes the slot of HL for the port's byte as it was -- the window off, or onto another
; page -- switches page n in, and gives HL back; the body then sees its return address, that byte
; and the caller's return address, its arguments on the stack after them. __x80_leave puts the byte
; back. Both keep every register and the flags: the arguments and the result go through as they
; are. Only the stack is used, so a handler of the interrupt may call such a function too.

; The stack: AF, the trampoline's return address, HL, the caller's; A the page.
    IFUSED __x80_enter
__x80_enter:
    PUSH BC
    OR   20H                ; the window on
    LD   B,A
    LD   HL,6
    ADD  HL,SP              ; where HL is
    LD   A,(_vc_kd_port)
    LD   C,(HL)
    LD   (HL),A             ; the port's byte as it was
    INC  HL
    LD   H,(HL)
    LD   L,C                ; HL as it came
    LD   A,B
    LD   (_vc_kd_port),A    ; before the port: an interrupt in between sees the new page
    OUT  (10H),A
    POP  BC
    POP  AF
    RET
    ENDIF

; The stack: the port's byte as it was, the caller's return address.
    IFUSED __x80_leave
__x80_leave:
    EX   (SP),HL            ; L: the byte
    PUSH AF
    LD   A,L
    LD   (_vc_kd_port),A
    OUT  (10H),A
    POP  AF
    POP  HL
    RET
    ENDIF

; Page A in the window, noted where the trampolines find it: a jump from one piece of a function
; cut into pages to another goes through this (backend/pagesplit.c). A changed.
    IFUSED __x80_switch
__x80_switch:
    OR   20H
    LD   (_vc_kd_port),A
    OUT  (10H),A
    RET
    ENDIF
