; testio.asm -- the output routines of the test machine.
;
; A test program has to be able to say what it computed. Two routines, each writing to an I/O
; port that x80run watches:
;
;   port 0 takes a character, which the runner passes through;
;   port 1 takes the two bytes of a sixteen-bit value, low first, which the runner prints
;   as a signed decimal number on a line of its own.
;
; Printing the number on the target would need the division routine and a buffer, and a
; test that depends on more of the compiler than it is testing is a worse test.
;
; A sixteen-bit argument arrives in HL, so `int` is in HL and its low byte in L.

; A program's own putchar takes the place of this one.
    IFNDEF __X80_DEF_putchar
_putchar:
    ENDIF
    IFNDEF __X80_DEF_putchar__i
_putchar__i:                ; the same for an interrupt's code
    ENDIF
    LD   A,L
    OUT  (0),A
    RET

_trace16:
_trace16__i:
    LD   A,L
    OUT  (1),A
    LD   A,H
    OUT  (1),A
    RET

; A thirty-two-bit value, which after the legaliser arrives as two words: the low one in
; HL and the high one in DE, which is where the compiler passes four bytes. The runner
; puts the four bytes back together and prints them as a signed decimal.
_trace32:
_trace32__i:
    LD   A,L
    OUT  (2),A
    LD   A,H
    OUT  (2),A
    LD   A,E
    OUT  (2),A
    LD   A,D
    OUT  (2),A
    RET

; There is no input: getchar reads end of file at once. A program with a getchar of its own
; keeps it: this one is assembled only when the program defines none.
    IFNDEF __X80_DEF_getchar
_getchar:
    LD   HL,-1
    RET
    ENDIF
    IFNDEF __X80_DEF_getchar__i
_getchar__i:
    LD   HL,-1
    RET
    ENDIF
