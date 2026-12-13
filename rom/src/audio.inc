; audio.inc: M7 TIA Western Title Theme & Frontier Audio SFX (SL_AUDIO).
;
; Pure TIA 2-channel synthesis (called once per VBLANK via FAR SL_AUDIO, ...):
;   AudioTitleTick  : Slow, haunting spaghetti-Western 2-voice motif on Title Screen!
;                     Ch 0 = lonely whistling frontier lead (AUDC0=$0C pure tone)
;                     Ch 1 = warm Western guitar/bass pulse (AUDC1=$06 low gritty bass)
;   AudioRideTick   : Rhythmic horse hoofbeats when riding forward (joy & $10),
;                     or quiet crackling campfire embers when camped (gflags & $80)!
;   AudioStreetTick : Soft hoofbeats (mounted) or bootsteps (on foot) on Town Street!

; ------------------------------------------------------------------ AudioTitleTick
; Runs at 60Hz. Each 16-frame beat steps through a 32-beat Western minor motif
; (A minor / D minor frontier whistle + steady riding bass pulse).
        SUBROUTINE
AudioTitleTick
        lda frame
        lsr
        lsr
        lsr
        lsr                     ; beat = (frame >> 4) & 31 (0..31, ~0.27s/beat)
        and #31
        tax
        lda frame
        and #15
        sta r0                  ; sub-beat phase (0..15)

        ; --- Channel 0: Whistling Western Lead (AUDC0 = $0C) ---
        lda TiLeadFreq,x
        beq .ch0_off
        sta AUDF0
        lda #$0C                ; clean flute/whistle wave
        sta AUDC0
        ; Gentle attack/decay envelope across the 16 frames of each beat
        lda r0
        cmp #12
        bcs .ch0_fade
        lda #5                  ; warm whistling volume
        bne .ch0_v
.ch0_fade
        lda #2
        bne .ch0_v
.ch0_off
        lda #0
.ch0_v  sta AUDV0

        ; --- Channel 1: Low Frontier Bass Pulse (AUDC1 = $06) ---
        lda TiBassFreq,x
        beq .ch1_off
        sta AUDF1
        lda #$06                ; warm bass guitar rumble
        sta AUDC1
        lda r0
        cmp #6
        bcs .ch1_off            ; crisp plucked 6-frame bass pulse
        lda #4
        bne .ch1_v
.ch1_off
        lda #0
.ch1_v  sta AUDV1
        rts

; 32-beat Western whistle motif (AUDC=$0C frequency dividers; 0 = rest):
; Classic slow pentatonic minor call-and-response ("waa-waa-waaa...")
TiLeadFreq
        .byte 24, 18, 24, 18, 28, 28,  0,  0    ; Phrase A: call (A-D-A-D-F#...)
        .byte 24, 18, 24, 18, 20, 20,  0,  0    ; Phrase B: high answer (A-D-A-D-C...)
        .byte 24, 18, 24, 18, 28, 24, 30, 30    ; Phrase C: descent
        .byte  0, 28, 24, 24,  0,  0,  0,  0    ; Phrase D: lingering frontier resolve

; Steady riding bass accompaniment (AUDC=$06 dividers; 0 = rest):
TiBassFreq
        .byte 20,  0, 20,  0, 24,  0, 20,  0
        .byte 20,  0, 20,  0, 18,  0, 20,  0
        .byte 20,  0, 20,  0, 24,  0, 26,  0
        .byte 20,  0, 20,  0, 20,  0,  0,  0

; ------------------------------------------------------------------ AudioRideTick
; Called every VBLANK in Room 3 (Horizon Ride):
;   - Camped (gflags & $80): soft sporadic campfire crackle + gentle night breeze
;   - Riding forward (joy & $10): rhythmic 4-beat horse hoofbeats (clip-clop-clip-clop)
;   - Standing idle: silence!
        SUBROUTINE
AudioRideTick
        bit gflags
        bpl .not_camp

        ; --- Campfire crackle (quiet, atmospheric) ---
        lda #0
        sta AUDV0
        lda frame
        and #$1F
        cmp #$03
        beq .pop1
        cmp #$15
        beq .pop2
        lda #0
        sta AUDV1
        rts
.pop1   lda #$08                ; white noise spark
        sta AUDC1
        lda #2
        sta AUDF1
        lda #2                  ; very soft crackle
        sta AUDV1
        rts
.pop2   lda #$08
        sta AUDC1
        lda #5
        sta AUDF1
        lda #1
        sta AUDV1
        rts

.not_camp
        lda joy
        and #$10                ; riding forward (UP)?
        beq .silence

        ; --- Rhythmic horse hoofbeats ("da-da-DUM... da-da-DUM...") ---
        lda #0
        sta AUDV0
        lda frame
        and #15
        beq .hoof_a
        cmp #4
        beq .hoof_b
        cmp #10
        beq .hoof_a
        lda #0
        sta AUDV1
        rts
.hoof_a lda #$08                ; dusty hoof thud
        sta AUDC1
        lda #18
        sta AUDF1
        lda #3
        sta AUDV1
        rts
.hoof_b lda #$08                ; lighter second hoof tap
        sta AUDC1
        lda #13
        sta AUDF1
        lda #2
        sta AUDV1
        rts

.silence
        lda #0
        sta AUDV0
        sta AUDV1
        rts

; ------------------------------------------------------------------ AudioStreetTick
; Called every VBLANK in Room 4 (Town Street):
;   - st_mov != 0: hoofbeat if mounted (st_mnt != 0) or soft boardwalk step if on foot!
        SUBROUTINE
AudioStreetTick
        lda #0
        sta AUDV0
        lda st_mov
        beq .quiet
        lda st_mnt
        beq .foot
        ; Mounted clip-clop on dirt street
        lda frame
        and #15
        beq .sh1
        cmp #5
        beq .sh2
        bne .quiet
.sh1    lda #$08
        sta AUDC1
        lda #19
        sta AUDF1
        lda #3
        sta AUDV1
        rts
.sh2    lda #$08
        sta AUDC1
        lda #14
        sta AUDF1
        lda #2
        sta AUDV1
        rts
.foot   ; Soft bootstep on timber boardwalk
        lda frame
        and #15
        bne .quiet
        lda #$08
        sta AUDC1
        lda #26
        sta AUDF1
        lda #2
        sta AUDV1
        rts
.quiet  lda #0
        sta AUDV1
        rts
