; beeper_lviv.asm -- beeper.asm for the ПК-01 «Львов»: the same four routines, the same lengths in
; T-states, the speaker where the Lviv has it.
;
; The speaker follows bit 0 of port C of the first PPI (C2h) while bit 7 of port B (C1h, the
; palette's) is 1 -- lv_palette keeps it so. The bit is set and cleared with the PPI's control
; word, C3h: 01h sets it, 00h clears it -- through OUT, where the Specialist's PPI is memory.
; OUT takes 10 T-states as LD (HL),n does; where the Specialist's loop had a byte ready in memory,
; this one has it in a register, and the lengths are made up with the loops' counts.
;
; The lengths are the 8080's T-states, as main.c and sound.c count them: the Lviv makes the
; processor wait on each access to its RAM, and a T-state of theirs is longer by as much there as
; everywhere else (boulder.h, LV_SLOW).
;
; Called as x80cc calls (README.md of x80cc): a byte in A, a 16-bit argument in HL; every register
; is the caller's to save.

SPEAKER EQU 0C3H

; void bp_wait(uint16_t n): silence for 40 * (n + 1) T-states.
_bp_wait:
    LD   DE,-1          ; 10
    LD   DE,-1          ; 10
    ADD  HL,DE          ; 10
    JP   C,_bp_wait     ; 10
    RET

; void bp_spend(uint16_t t): silence for t + 57 - t % 20 T-states, the call and the return
; included: 20 T-states a turn, t / 20 + 1 turns, and 37 around them.
_bp_spend:
    LD   DE,-20         ; 10
spend_1:
    ADD  HL,DE          ; 10  carry while HL was 20 or more
    JP   C,spend_1      ; 10
    RET                 ; 10

; void bp_tone(uint8_t period, uint16_t swings): a square wave, each swing (both halves)
; 30 * period T-states, swings + 1 of them. Period 4 or more.
_bp_tone:
    EX   DE,HL          ; the swings
    LD   H,1            ; the speaker's bit set
    LD   L,0            ; and cleared
    LD   B,A
    DEC  B              ; for the 90 T-states a swing spends outside the two waits
    DEC  B
    DEC  B
tone_1:
    LD   A,H            ; 5
    OUT  (SPEAKER),A    ; 10
    LD   A,B            ; 5
tone_2:
    DEC  A              ; 5
    JP   NZ,tone_2      ; 10
    DEC  DE             ; 5
    LD   A,L            ; 5
    OUT  (SPEAKER),A    ; 10
    LD   A,B            ; 5
tone_3:
    DEC  A
    JP   NZ,tone_3
    LD   C,C            ; 5 each: the swing made up to 90 outside the waits
    LD   C,C
    LD   C,C
    LD   C,C
    LD   C,C
    LD   A,D            ; 5
    INC  A              ; 5   until the swings have gone below zero
    JP   NZ,tone_1      ; 10
    RET

; void bp_noise(uint8_t period, uint16_t steps): `steps` steps of noise (1 or more), each
; 84 + 15 * period T-states whatever the random bit: the bit comes from a Galois shift register
; with no branch in it, so every step takes as long as every other.
_bp_noise:
    EX   DE,HL          ; the steps
    LD   C,A            ; the period
    LD   A,(noise_seed)
    LD   B,A
noise_1:
    LD   A,B            ; 5
    ADD  A,A            ; 4   the top bit into the carry
    LD   B,A            ; 5
    SBC  A,A            ; 4   0 or FFh
    AND  1Dh            ; 7   the feedback taps, or nothing
    XOR  B              ; 4
    LD   B,A            ; 5
    AND  1              ; 7   0 or 1: the bit, as the command that clears or sets it
    OUT  (SPEAKER),A    ; 10
    NOP                 ; 4
    LD   A,C            ; 5
noise_2:
    DEC  A              ; 5
    JP   NZ,noise_2     ; 10
    DEC  DE             ; 5
    LD   A,E            ; 5
    OR   D              ; 4
    JP   NZ,noise_1     ; 10
    LD   A,B
    LD   (noise_seed),A
    XOR  A              ; the speaker left off
    OUT  (SPEAKER),A
    RET

noise_seed:
    DB   0ACh
