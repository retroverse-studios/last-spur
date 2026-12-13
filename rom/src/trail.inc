; trail.inc: Room 9 — 80-Bit / 25-Digit Trail Log Save & Restore Engine (SL_TRAIL).
;
; Bit-for-bit compatible with ../model/log.py (80-bit payload + rotl-xor checksum
; encoded as 25 decimal digits in 5 groups of 5: XXXXX XXXXX XXXXX XXXXX XXXXX).
;
; Modes (ST_LOG_MODE in RAM_STATE):
;   0 = SAVE (display 25-digit code from current camped game state)
;   1 = LOAD (enter 25 digits via joystick, verify checksum & bounds, restore at dawn)
;
; Phases (tl_phase):
;   0 = incremental 80-bit -> 25-digit division (2 x 40-bit halves/phase, 25 frames)
;   1 = interactive display / digit entry (96x80 screen)
;   2 = incremental 25-digit -> 80-bit Mul10+d decode (2 digits/phase, 7 frames)
;   3 = incremental LFSR seek to restored (px, py) -> ROOM_RIDE at dawn
;   4 = settle any in-flight WitnessRiders before packing Save code (<= 4 frames)

        SUBROUTINE
TrailInit
        lda #$FF
        sta cur                 ; hide hardware ball cursor (text draws '^' caret)
        ldy #ST_LOG_MODE
        jsr StReadByte
        and #3
        sta tl_mode
        ldy #ST_LOG_RET
        jsr StReadByte
        sta tl_ret
        lda #0
        sta tl_step
        sta tl_pos
        sta tl_msg
        sta tl_half
        sta tl_rem
        sta tl_ovf

        lda tl_mode
        beq .init_csav
        cmp #1
        beq .init_load
        cmp #2
        beq .init_sksav
        ; --- Mode 3: SAVEKEY LOAD ---
        lda #0
        sta tl_di
        lda #9                  ; Phase 9: Read 16 x 8-byte blocks from Port 2 EEPROM
        sta tl_phase
        lda #7                  ; "LOADING SAVEKEY..."
        sta tl_msg
        rts

.init_sksav
        ; --- Mode 2: SAVEKEY SAVE (settle WitnessRiders first if any!) ---
        ldy #ST_WIT_CNT
        jsr StReadByte
        beq .sk_pack_now
        lda #4
        sta tl_phase
        rts
.sk_pack_now
        lda #0
        sta tl_di
        lda #7                  ; Phase 7: Pack 8 x 16-byte chunks into ST_SK_PAGE
        sta tl_phase
        lda #4                  ; "SAVING TO SAVEKEY..."
        sta tl_msg
        rts

.init_csav
        ; --- Mode 0: 25-DIGIT CODE SAVE ---
        ; If any WitnessRiders are still riding, settle them first (tl_phase = 4)
        ldy #ST_WIT_CNT
        jsr StReadByte
        beq .pack_now
        lda #4
        sta tl_phase
        rts
.pack_now
        jsr TlPackState
        lda #24
        sta tl_di
        lda #0
        sta tl_half
        sta tl_phase            ; begin incremental 80-bit -> 25-digit encode
        lda #1                  ; "TRAIL LOG READY!"
        sta tl_msg
        rts

.init_load
        ; --- LOAD MODE: zero 25 digits in RAM_STATE (via fixed-slice StWriteByte!) ---
        ldy #ST_LOG_DIG+24
.zdig   lda #0
        jsr StWriteByte
        dey
        cpy #ST_LOG_DIG-1
        bne .zdig
        lda #1
        sta tl_phase            ; interactive digit entry immediately
        rts

; ------------------------------------------------------------------ TrailWork
; A = 0 (VBLANK, fresh input) or 1 (Overscan).
        SUBROUTINE
TrailWork
        pha
        cmp #0
        bne .no_sw
        jsr SyncDisplay
.no_sw  lda tl_phase
        bne .chk_ph1
        jmp .ph_enc
.chk_ph1
        cmp #1
        bne .chk_ph2
        jmp .ph_ui
.chk_ph2
        cmp #2
        bne .chk_ph3
        jmp .ph_dec
.chk_ph3
        cmp #3
        bne .chk_ph4
        jmp .ph_seek
.chk_ph4
        cmp #4
        bne .chk_ph5
        jmp .ph_wit
.chk_ph5
        cmp #5
        bne .chk_ph6
        ; --- Phase 5: StClear + unpack scalar fields (clean VBLANK!) ---
        pla
        cmp #0
        bne .p5_ret
        jsr TlApplyRestoreA
        lda #6
        sta tl_phase
.p5_ret rts
.chk_ph6
        cmp #6
        bne .chk_sk
        ; --- Phase 6: chart towns, story landmarks & GalSeed -> Phase 3! ---
        pla
        cmp #0
        bne .p6_ret
        jsr TlApplyRestoreB
        lda #3
        sta tl_phase            ; seek LFSR to restored (px, py)
.p6_ret rts
.chk_sk jmp TrailSaveKeyPhase
.ph_wit
        ; --- Phase 4: settle WitnessRiders before packing Save code / SaveKey ---
        pla
        cmp #0
        bne .p4_ret             ; VBLANK only so WireTickWitnesses has full time
        TIME_LEFT 42
        bcc .p4_ret
        lda #4
        FAR_A SL_WIRE, WireTickWitnesses
        ldy #ST_WIT_CNT
        jsr StReadByte
        bne .p4_ret
        lda tl_mode
        cmp #2
        bne .p4_code
        lda #0
        sta tl_di
        lda #7                  ; SaveKey Pack phase
        sta tl_phase
        lda #4
        sta tl_msg
        rts
.p4_code
        jsr TlPackState
        lda #24
        sta tl_di
        lda #0
        sta tl_half
        sta tl_phase
        lda #1
        sta tl_msg
.p4_ret rts

; --- Phase 0: incremental 2 x 40-bit Div10 (both VBLANK & Overscan!) ---
.ph_enc pla
        TIME_LEFT 34
        bcc .p0_ret
        jsr TlDiv10Half
.p0_ret rts

; --- Phase 1: Interactive Save / Load UI ---
.ph_ui  pla
        cmp #0
        beq .ui_in
        jmp .draw
.ui_in
        ; RESET -> Western Title
        lda btnNew
        and #$01
        beq .chk_sel
        lda #ROOM_TITLE
        sta nextroom
        rts

.chk_sel
        ; SELECT -> return to caller room (Camp / Options)
        lda btnNew
        and #$02
        beq .chk_mode
        lda tl_ret
        sta nextroom
        rts

.chk_mode
        lda tl_mode
        cmp #1
        beq .load_in
        ; --- Save mode (0) or SaveKey result screen (2/3): FIRE returns to caller ---
        lda btnNew
        and #$80
        beq .to_draw
        lda tl_ret
        sta nextroom
        rts
.to_draw
        jmp .draw

.load_in
        ; --- Load mode input: LEFT/RIGHT pos, UP/DOWN digit, FIRE decode ---
        lda joyNew
        and #$40                ; LEFT
        beq .chk_r
        lda tl_pos
        bne .dec_p
        lda #25
.dec_p  sec
        sbc #1
        sta tl_pos
        jsr TlDirtyEdit
        rts
.chk_r  lda joyNew
        and #$80                ; RIGHT
        beq .chk_u
        inc tl_pos
        lda tl_pos
        cmp #25
        bcc .r_ok
        lda #0
        sta tl_pos
.r_ok   jsr TlDirtyEdit
        rts
.chk_u  lda joyNew
        and #$10                ; UP -> digit + 1 (mod 10)
        beq .chk_d
        lda tl_pos
        clc
        adc #ST_LOG_DIG
        tay
        jsr StReadByte
        clc
        adc #1
        cmp #10
        bcc .u_ok
        lda #0
.u_ok   jsr StWriteByte
        jsr TlDirtyEdit
        rts
.chk_d  lda joyNew
        and #$20                ; DOWN -> digit - 1 (mod 10)
        beq .chk_f
        lda tl_pos
        clc
        adc #ST_LOG_DIG
        tay
        jsr StReadByte
        bne .d_dec
        lda #10
.d_dec  sec
        sbc #1
        jsr StWriteByte
        jsr TlDirtyEdit
        rts
.chk_f  lda btnNew
        and #$80                ; FIRE -> begin decode!
        beq .to_draw
        ; Zero tl_b[0..9], tl_di=0, tl_ovf=0, start phase 2
        lda #0
        ldx #9
.zb     sta tl_b,x
        dex
        bpl .zb
        sta tl_di
        sta tl_ovf
        lda #2
        sta tl_phase
        rts

; --- Phase 2: incremental 25-digit -> 80-bit decode (1 digit per work phase) ---
.ph_dec pla
        TIME_LEFT 36
        bcc .p2_ret
        jsr TlMul10Add
        inc tl_di
        lda tl_di
        cmp #25
        bcc .p2_ret
        jsr TlVerify
        bcs .dec_ok
        ; Invalid code -> stay in Load mode with warning!
        lda #2                  ; "INVALID LOG CODE!"
        sta tl_msg
        lda #1
        sta tl_phase
        lda #14                 ; redraw status row (half-lines 14..15)
        sta tl_step
        rts
.dec_ok lda #3                  ; "CODE OK! LOADING..."
        sta tl_msg
        lda #5
        sta tl_phase            ; defer TlApplyRestore to clean VBLANK!
.p2_ret rts

; --- Phase 3: incremental LFSR seek to restored sector -> ROOM_RIDE at dawn ---
.ph_seek
        pla
        TIME_LEFT 36
        bcc .p3_ret
        lda py
        asl
        asl
        asl
        asl
        ora px
        pha
        FAR_A SL_BASIN, GalSeekStep
        pla
        bcc .p3_ret
        FAR_A SL_BASIN, DecodeSector
        ldx sec_lm
        bmi .no_lm
        jsr StSetKnownLm
.no_lm  lda #ROOM_RIDE
        sta nextroom
.p3_ret rts

; --- Incremental 96x80 renderer (18 half-lines: 0..17) ---
.draw   lda tl_step
        cmp #18
        bcs .d_ret
        TIME_LEFT 54
        bcc .d_ret
        lda tl_step
        inc tl_step
        FAR_A SL_TRAIL_TXT, TxtDrawTrail
.d_ret  rts

; TlDirtyEdit: triggers fast redraw of digit + caret + status rows (half-lines 4..15)
        SUBROUTINE
TlDirtyEdit
        lda #0
        sta tl_msg              ; clear any stale INVALID warning
        lda #4
        sta tl_step
        rts

; ================================================================== 80-Bit Pack / Checksum
; TlCheck: computes 8-bit rotl-xor checksum over tl_b[8..0] (matches model/log.py:check_of).
        SUBROUTINE
TlCheck lda #$5A
        ldx #8
.lp     cmp #$80
        rol
        eor tl_b,x
        dex
        bpl .lp
        rts

; TlPackState: packs current game state into 10-byte big-endian tl_b[0..9].
        SUBROUTINE
TlPackState
        ; B[0..1] = seed (big-endian)
        lda seed+1
        sta tl_b+0
        lda seed
        sta tl_b+1

        ; B[2] = (py << 4) | px
        lda py
        asl
        asl
        asl
        asl
        ora px
        sta tl_b+2

        ; cash_step = min(cash // 10, 63) -> X
        ldy #ST_CASH_LO
        jsr StReadByte
        sta r0
        ldy #ST_CASH_HI
        jsr StReadByte
        sta r1
        ldx #0
.div10  lda r0
        sec
        sbc #10
        sta t0
        lda r1
        sbc #0
        bcc .d10_ok
        sta r1
        lda t0
        sta r0
        inx
        cpx #63
        bcc .div10
.d10_ok stx r2                  ; r2 = cash_step (0..63)

        ; day_step = min(day // 2, 63) -> bits 7..2 of B[3]
        lda day
        lsr
        cmp #64
        bcc .ds_ok
        lda #63
.ds_ok  asl
        asl
        sta t0                  ; day_step << 2
        lda r2
        lsr
        lsr
        lsr
        lsr                     ; cash_step >> 4 (0..3)
        ora t0
        sta tl_b+3

        ; B[4] = ((cash_step & $0F) << 4) | (horse << 2) | canteen
        lda r2
        asl
        asl
        asl
        asl
        sta t0
        lda gear
        and #$03                ; horse (0..3)
        asl
        asl
        ora t0
        sta t0
        lda gear
        lsr
        lsr
        lsr
        lsr
        and #$03                ; canteen (0..3)
        ora t0
        sta tl_b+4

        ; B[5] = (tools << 4) | (story & $0F)
        ldy #ST_TOOLS
        jsr StReadByte
        asl
        asl
        asl
        asl
        sta t0
        ldy #ST_STORY
        jsr StReadByte
        and #$0F
        ora t0
        sta tl_b+5

        ; B[6] = intact spans (8 bits)
        lda intact
        sta tl_b+6

        ; B[7] = (rank << 5) | (rep_iron << 3) | (rep_range << 1) | (heat_wire >> 1)
        ldy #ST_RANK
        jsr StReadByte
        asl
        asl
        asl
        asl
        asl
        sta t0
        ldy #ST_REP
        jsr StReadByte
        sta r0                  ; r0 = (rep_range << 4) | rep_iron
        and #$03
        asl
        asl
        asl
        ora t0
        sta t0
        lda r0
        lsr
        lsr
        lsr
        and #$06                ; rep_range << 1
        ora t0
        sta t0
        ldy #ST_HEAT
        jsr StReadByte
        sta r1                  ; r1 = (heat_range << 4) | heat_wire
        lsr
        and #$01                ; heat_wire >> 1
        ora t0
        sta tl_b+7

        ; B[8] = ((heat_wire & 1) << 7) | (heat_range << 5) | (sides & $1F)
        lda r1
        and #$01
        ror                     ; bit 0 -> C -> bit 7
        ror
        and #$80
        sta t0
        lda r1
        asl                     ; (heat_range << 4) << 1 = heat_range << 5 (bits 6..5)
        and #$60
        ora t0
        sta t0
        ldy #ST_SIDE_BITS
        jsr StReadByte
        and #$1F
        ora t0
        sta tl_b+8

        ; B[9] = rotl-xor checksum
        jsr TlCheck
        sta tl_b+9
        rts

; ================================================================== 80-Bit / 10 (2 Halves)
        SUBROUTINE
TlDiv10Half
        lda tl_half
        bne .hi_half
        ; Half 0: bytes 0..4, starting tl_rem = 0
        lda #0
        sta tl_rem
        ldx #0
        lda #5
        sta r0                  ; stop at X = 5
        jsr .div_bytes
        lda #1
        sta tl_half
        rts
.hi_half
        ; Half 1: bytes 5..9, continuing tl_rem -> produces digit tl_di!
        ldx #5
        lda #10
        sta r0                  ; stop at X = 10
        jsr .div_bytes
        ; Store remainder digit into RAM_STATE[ST_LOG_DIG + tl_di]
        lda tl_di
        clc
        adc #ST_LOG_DIG
        tay
        lda tl_rem
        jsr StWriteByte
        lda #0
        sta tl_half
        dec tl_di
        bpl .more
        ; All 25 digits ready!
        lda #1
        sta tl_phase
        lda #0
        sta tl_step
.more   rts

.div_bytes
.blp    ldy #8
.bit    asl tl_b,x
        lda tl_rem
        rol
        cmp #10
        bcc .ns
        sbc #10
        inc tl_b,x
.ns     sta tl_rem
        dey
        bne .bit
        inx
        cpx r0
        bne .blp
        rts

; ================================================================== 80-Bit * 10 + digit
        SUBROUTINE
TlMul10Add
        ; 1. tl_b *= 2
        jsr .shl1
        ; 2. Save tl_b[0..9] (*2) to RAM_STATE[ST_LOG_TMP..+9] via fixed-slice StWriteByte
        ldx #9
        ldy #ST_LOG_TMP+9
.sv     lda tl_b,x
        jsr StWriteByte
        dey
        dex
        bpl .sv
        ; 3. tl_b *= 4 (now *8)
        jsr .shl1
        jsr .shl1
        ; 4. tl_b += ST_LOG_TMP (*2) -> now *10! (StReadByte/dey/dex preserve Carry!)
        clc
        ldx #9
        ldy #ST_LOG_TMP+9
.add2   jsr StReadByte
        adc tl_b,x
        sta tl_b,x
        dey
        dex
        bpl .add2
        bcc .nc1
        inc tl_ovf
.nc1    ; 5. tl_b += digit[tl_di]
        lda tl_di
        clc
        adc #ST_LOG_DIG
        tay
        jsr StReadByte
        clc
        adc tl_b+9
        sta tl_b+9
        ldx #8
.addc   lda tl_b,x
        adc #0
        sta tl_b,x
        dex
        bpl .addc
        bcc .done
        inc tl_ovf
.done   rts

.shl1   clc
        ldx #9
.sl     rol tl_b,x
        dex
        bpl .sl
        bcc .s_ok
        inc tl_ovf
.s_ok   rts

; ================================================================== Verify & Restore
; TlVerify: Carry SET if tl_b[0..9] is valid (exact match to model/log.py:read & possible).
        SUBROUTINE
TlVerify
        lda tl_ovf
        bne .bad
        jsr TlCheck
        cmp tl_b+9
        bne .bad
        lda tl_b+0
        ora tl_b+1
        beq .bad                ; seed == 0 invalid
        lda tl_b+5
        and #$0F
        cmp #10
        bcs .bad                ; story > 9 invalid
        lda tl_b+7
        lsr
        lsr
        lsr
        lsr
        lsr
        cmp #5
        bcs .bad                ; rank >= 5 invalid
        sec
        rts
.bad    clc
        rts

; TlApplyRestoreA: clears RAM_STATE & unpacks validated scalar fields into ZP & RAM_STATE.
        SUBROUTINE
TlApplyRestoreA
        jsr StClear             ; clears $00..$63 (preserves ST_LOG_MODE..ST_LOG_DIG!)

        ; seed (big-endian)
        lda tl_b+0
        sta seed+1
        lda tl_b+1
        sta seed

        ; pos (py<<4 | px)
        lda tl_b+2
        and #$0F
        sta px
        ldy #ST_CURX
        jsr StWriteByte
        lda tl_b+2
        lsr
        lsr
        lsr
        lsr
        sta py
        ldy #ST_CURY
        jsr StWriteByte

        ; day = max(1, day_step * 2), tick = 0 (always wake at dawn!)
        lda tl_b+3
        lsr
        and #$FE
        bne .d_ok
        lda #1
.d_ok   sta day
        lda #0
        sta tick
        sta az
        lda #$FF
        ldy #ST_JOB_DST
        jsr StWriteByte
        lda #36
        ldy #ST_STREET_X
        jsr StWriteByte

        ; cash = cash_step * 10 (16-bit)
        lda tl_b+3
        and #$03
        asl
        asl
        asl
        asl
        sta t0
        lda tl_b+4
        lsr
        lsr
        lsr
        lsr
        ora t0                  ; A = cash_step (0..63)
        sta r0
        lda #0
        sta r1
        asl r0                  ; *2
        lda r0
        sta t0
        asl r0                  ; *4
        asl r0                  ; *8
        rol r1
        lda r0
        clc
        adc t0                  ; *10
        sta r0
        lda r1
        adc #0
        ldy #ST_CASH_HI
        jsr StWriteByte
        lda r0
        ldy #ST_CASH_LO
        jsr StWriteByte

        ; horse & canteen -> gear, full stamina & full water!
        lda tl_b+4
        and #$03                ; canteen (0..3)
        tax
        lda TlCantCap,x
        sta water
        txa
        asl
        asl
        asl
        asl
        sta t0
        lda tl_b+4
        lsr
        lsr
        and #$03                ; horse (0..3)
        tax
        lda TlHorseStam,x
        sta stamina
        txa
        ora t0
        sta gear

        ; tools & story
        lda tl_b+5
        lsr
        lsr
        lsr
        lsr
        ldy #ST_TOOLS
        jsr StWriteByte
        lda tl_b+5
        and #$0F
        ldy #ST_STORY
        jsr StWriteByte

        ; intact telegraph spans
        lda tl_b+6
        sta intact

        ; rank & xp
        lda tl_b+7
        lsr
        lsr
        lsr
        lsr
        lsr
        tax
        ldy #ST_RANK
        jsr StWriteByte
        lda TlRankXP,x
        ldy #ST_XP
        jsr StWriteByte

        ; rep_iron (low nib) | rep_range (high nib)
        lda tl_b+7
        lsr
        lsr
        lsr
        and #$03                ; rep_iron
        sta t0
        lda tl_b+7
        asl
        asl
        asl
        and #$30                ; rep_range << 4
        ora t0
        ldy #ST_REP
        jsr StWriteByte

        ; heat_wire (low nib) | heat_range (high nib)
        lda tl_b+7
        and #$01
        asl
        sta t0
        lda tl_b+8
        rol                     ; bit 7 -> C
        lda #0
        rol                     ; bit 0 = tl_b+8 bit 7
        ora t0
        sta r2                  ; r2 = heat_wire (0..3)
        lda tl_b+8
        lsr
        and #$30                ; heat_range << 4
        ora r2
        ldy #ST_HEAT
        jsr StWriteByte

        ; sides_done (5 bits)
        lda tl_b+8
        and #$1F
        ldy #ST_SIDE_BITS
        jsr StWriteByte

        ; at_camp = 1, game_started = 1
        lda #$C0
        sta gflags
        rts

; TlApplyRestoreB: charts towns/sector, sets town heat, marks story landmarks & seeds LFSR.
        SUBROUTINE
TlApplyRestoreB
        ldy #ST_HEAT
        jsr StReadByte
        and #$03
        sta r2                  ; r2 = heat_wire (0..3)

        ; Chart & mark 7 towns + town heat = heat_wire
        ldx #6
.tlp    stx r0
        lda TlTownPos,x
        tax
        jsr StSetCharted
        ldx r0
        jsr StSetKnownLm
        lda r0
        clc
        adc #ST_TOWN_HEAT
        tay
        lda r2                  ; heat_wire
        jsr StWriteByte
        ldx r0
        dex
        bpl .tlp

        ; Chart current sector (px, py)
        ldx tl_b+2
        jsr StSetCharted

        ; Mark Pole Ten (20) always known (Game.__init__) + story-implied landmarks!
        ldx #POLE_TEN_ID
        jsr StSetKnownLm
        ldy #ST_STORY
        jsr StReadByte
        sta r1                  ; r1 = story stage (0..9)
        ldx #5
.slp    lda r1
        cmp TlStoryReq,x
        bcc .snx
        stx r0
        lda TlStoryLm,x
        tax
        jsr StSetKnownLm
        ldx r0
.snx    dex
        bpl .slp

        ; Reset Galois LFSR to sector 0 for restored seed (Phase 3 seeks to pos!)
        FAR SL_BASIN, GalSeed
        rts

TlHorseStam .byte 8, 12, 16, 20
TlCantCap   .byte 4, 7, 11, 16
TlRankXP    .byte 0, 20, 55, 110, 180
TlTownPos   .byte $C7, $CB, $D3, $DE, $A1, $95, $9C
TlStoryReq  .byte 2, 3, 4, 4, 5, 6
TlStoryLm   .byte 8, 22, 5, 9, 21, 23

; ================================================================== SaveKey Phases (7..11)
; Every phase runs in clean VBLANK (A == 0) <= 2,200 cycles -> 262-line lock!
        SUBROUTINE
TrailSaveKeyPhase
        pla
        cmp #0
        bne .sk_ret             ; VBLANK only (gives >= 16.67ms between EEPROM writes!)
        lda tl_phase
        cmp #7
        beq .sk_pack
        cmp #8
        beq .sk_wr
        cmp #9
        beq .sk_rd
        cmp #10
        bne .sk_unp
        jmp .sk_ver
.sk_unp ; --- Phase 11: Unpack 8 x 16-byte chunks -> GalSeed -> Phase 3 (LFSR seek) ---
        lda tl_di
        FAR_A SL_SAVEKEY, SkUnpackChunk
        inc tl_di
        lda tl_di
        cmp #8
        bcc .sk_ret
        FAR SL_BASIN, GalSeed
        lda #3
        sta tl_phase
.sk_ret rts

.sk_pack
        ; --- Phase 7: Pack 8 x 16-byte chunks into ST_SK_PAGE ---
        lda tl_di
        FAR_A SL_SAVEKEY, SkPackChunk
        inc tl_di
        lda tl_di
        cmp #8
        bcc .sk_ret
        lda #0
        sta tl_di
        lda #8                  ; -> Phase 8: Write 16 x 8-byte blocks!
        sta tl_phase
        rts

.sk_wr  ; --- Phase 8: Write 32 x 4-byte blocks to 24LC256 ($3000..$307F) ---
        lda tl_di
        FAR_A SL_SAVEKEY, SkWriteBlock
        bne .no_sk
        inc tl_di
        lda tl_di
        cmp #32
        bcc .sk_ret
        lda #5                  ; "SAVED TO SAVEKEY!"
        sta tl_msg
        lda #1
        sta tl_phase
        lda #0
        sta tl_step
        rts

.sk_rd  ; --- Phase 9: Read 32 x 4-byte blocks from 24LC256 ($3000..$307F) ---
        lda tl_di
        FAR_A SL_SAVEKEY, SkReadBlock
        bne .no_sk
        inc tl_di
        lda tl_di
        cmp #32
        bcc .sk_ret
        lda #0
        sta tl_di
        lda #10                 ; -> Phase 10: Verify magic & checksum!
        sta tl_phase
        rts

.sk_ver ; --- Phase 10: Verify 8 x 16-byte chunks ("LSP1" + rotl-xor checksum) ---
        lda tl_di
        FAR_A SL_SAVEKEY, SkVerifyChunk
        bne .bad_sk
        inc tl_di
        lda tl_di
        cmp #8
        bcc .sk_vret
        lda #0
        sta tl_di
        lda #11                 ; -> Phase 11: Unpack full 128-byte save!
        sta tl_phase
.sk_vret rts

.no_sk  lda #6                  ; "NO SAVEKEY FOUND!"
        bne .sk_err
.bad_sk lda #8                  ; "NO VALID SAVE DATA!"
.sk_err sta tl_msg
        lda #1
        sta tl_phase
        lda #0
        sta tl_step
        rts
