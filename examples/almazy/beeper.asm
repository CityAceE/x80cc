; beeper.asm -- the four routines of the game whose meaning is a number of T-states.
;
; The plain Specialist has no timer and no interrupt: nothing in the machine can say how long
; anything took. So the game counts instead. What each piece of its work costs is measured once,
; on the cycle-exact core (an exact emulator), and a tick adds up what it did; what is left of the
; tick's budget is spent here, in loops whose length is known to the T-state -- with the speaker
; going, or not. A loop like that cannot be written in C: its length would be whatever the
; compiler of the day made of it (examples/c8080/timing.asm has the story).
;
; Called as x80cc calls (README.md of x80cc): a byte in A, a 16-bit argument in HL; every register
; is the caller's to save.

PPI_CTL EQU 0FF03h          ; bit set/reset of port C: 0Bh sets PC5, 0Ah clears it
                            ; (0FFE3h on the MX2 in its own modes: sound.c, sound_on_mx2, writes
                            ; the address into the two LD HL below, so that no loop is longer)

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
; 30 * period T-states, swings + 1 of them. Period 3 or more.
_bp_tone:
    EX   DE,HL          ; the swings
_bp_ppi_tone:
    LD   HL,PPI_CTL
    LD   B,A
    DEC  B              ; for the 60 T-states a swing spends outside the two waits
    DEC  B
tone_1:
    LD   (HL),0Bh
    LD   A,B
tone_2:
    DEC  A              ; 5
    JP   NZ,tone_2      ; 10
    DEC  DE
    LD   A,B
    LD   (HL),0Ah
tone_3:
    DEC  A
    JP   NZ,tone_3
    LD   C,D
    LD   C,D
    INC  C              ; until the swings have gone below zero
    JP   NZ,tone_1
    RET

; void bp_noise(uint8_t period, uint16_t steps): `steps` steps of noise (1 or more), each
; 84 + 15 * period T-states whatever the random bit: the bit comes from a Galois shift register
; with no branch in it, so every step takes as long as every other.
_bp_noise:
    EX   DE,HL          ; the steps
_bp_ppi_noise:
    LD   HL,PPI_CTL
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
    AND  1              ; 7
    OR   0Ah            ; 7   0Ah or 0Bh: the bit, as a set/reset command
    LD   (HL),A         ; 7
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
    LD   (HL),0Ah       ; the speaker left off
    RET

noise_seed:
    DB   0ACh
