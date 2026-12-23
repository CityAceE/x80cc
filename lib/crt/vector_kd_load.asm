; vector_kd_load.asm -- the Вектор-06Ц's pages (--target=vector-kd) from the .rom into the quasi-disk.
;
; Assembled after the end of the image and put in the .rom between it and the pages (link.c,
; write_pages_asm and write_vector_kd): it is no part of the program, only of what is loaded, and is
; gone under the zeros, the stack or the screen once main runs. The startup jumps here with
; interrupts disabled, before it clears anything; it goes back to __x80_kd_done. Its stack is below
; 0100h, free until then.
;
; The pages are compressed by x80cc as it links. After this code, for each page: the port's byte that has
; it in the window A000h-DFFFh, 20H to 23H, then its bytes; then 0. The window has to be off to read
; the .rom, which may be under it, and on to write the page and to copy from it. In registers: BC
; what is read, DE where to, HL a length, A the bits read ahead, the next at the top, a 1 after the
; last. The form is ZX0's (Einar Saukas), but for the offsets:
;
;   bytes as they are: their count, then they
;   0  the same offset as before: the count
;   1  another: (offset - 1) / 128 + 1, 129 for the end of the page; then a byte, the low seven bits
;      of (offset - 1) inverted over the first bit of the count less 1
;
; After bytes as they are, 0 or 1 of these; after a copy, 0 is bytes as they are. A count is a number
; from 1, a bit at a time from the one below its top one, each with a 0 before it, and a 1 at the end.
__x80_kd_load:
    LD   SP,0100H
    LD   BC,.pages
.page:
    LD   A,(BC)
    INC  BC
    OR   A
    JP   Z,__x80_kd_done
    LD   (.on_bytes+1),A
    LD   (.on_copy+1),A
    LD   HL,-1
    LD   (.offset+1),HL
    LD   DE,0A000H
    LD   A,80H
.bytes:
    CALL .count
    PUSH AF
.byte:
    XOR  A
    OUT  (10H),A
    LD   A,(BC)
    INC  BC
    LD   (.value+1),A
.on_bytes:
    LD   A,20H
    OUT  (10H),A
.value:
    LD   A,0
    LD   (DE),A
    INC  DE
    DEC  HL
    LD   A,H
    OR   L
    JP   NZ,.byte
    OUT  (10H),A
    POP  AF
    ADD  A,A
    CALL Z,.more
    JP   C,.new
    CALL .count
.copy:
    PUSH AF
    PUSH BC
    LD   B,H
    LD   C,L
.on_copy:
    LD   A,20H
    OUT  (10H),A
.offset:
    LD   HL,-1
    ADD  HL,DE
.copied:
    LD   A,(HL)
    LD   (DE),A
    INC  HL
    INC  DE
    DEC  BC
    LD   A,B
    OR   C
    JP   NZ,.copied
    OUT  (10H),A
    POP  BC
    POP  AF
    ADD  A,A
    CALL Z,.more
    JP   NC,.bytes
.new:
    CALL .count
    DEC  L
    JP   M,.page
    PUSH AF
    LD   A,L                ; HL = -offset, which is ~(offset - 1)
    CPL
    SCF
    RRA
    LD   H,A
    LD   A,(BC)
    INC  BC
    RRA
    LD   L,A
    LD   (.offset+1),HL
    LD   HL,1
    JP   C,.two
    POP  AF
    CALL .bit
    INC  HL
    JP   .copy
.two:
    POP  AF
    INC  HL
    JP   .copy
.count:
    LD   HL,1
.next:
    ADD  A,A
    CALL Z,.more
    RET  C
.bit:
    ADD  HL,HL
    ADD  A,A
    CALL Z,.more
    JP   NC,.next
    INC  L
    JP   .next
.more:
    LD   A,(BC)
    INC  BC
    RLA
    RET
.pages:
