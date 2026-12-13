; show_logic.inc: Room 6 — High Noon Showdown State Machine, TIA Audio & RPG Outcomes (SL_SHOW_LOGIC).
;
; Integrates M0-3's reaction-timed duel & 2-channel TIA sound directly into Last Spur:
;   - Heavy Iron tool (+$110) widens reaction window by +6 frames (+100ms)
;   - Each Rank tier widens reaction window by +2 frames
;   - CLEAN DRAW / LIGHTNING!: cash + XP + Rank + faction rep (+10/+6 Lightning bonus!)
;   - SHOT FIRST!: cash + XP, BUT triggers WireReportCrime(1) (live wire or WitnessRider!)
;   - TOO SLOW...: exact collapse (-$25 doctor loss, next dawn at nearest town!)

        EMIT_SHOW_PTR_TABLES

SH_P_STANCE     = 0
SH_P_BLUFF      = 1
SH_P_TWITCH     = 2
SH_P_FIRE       = 3
SH_P_DOWN       = 4

; ------------------------------------------------------------------ ShowInitImpl
        SUBROUTINE
ShowInitImpl
        ldy #ST_DUEL_DIFF
        jsr StReadByte
        cmp #3
        bcc .d_ok
        lda #0
.d_ok   sta sh_diff
        ldy #ST_DUEL_TYPE
        jsr StReadByte
        sta sh_type
        ldy #ST_DUEL_RET
        jsr StReadByte
        sta sh_ret
        lda #0
        ldy #ST_DUEL_RES
        jsr StWriteByte

        ; Seed non-zero 8-bit duel RNG from seed + frame + pos
        lda seed
        eor frame
        eor px
        eor py
        ora #$01
        sta sh_rng
        lda #24
        sta sh_tumb
        lda #SH_ST_READY
        sta sh_state
        lda #SH_P_STANCE
        sta sh_p0p
        sta sh_p1p
        lda #0
        sta sh_bluff_at
        sta sh_bluff_cnt
        sta sh_react
        sta sh_sfx
        sta sh_buldir
        sta sh_flash
        sta sh_out
        lda #60
        sta sh_bulx
        lda #$1E
        sta sh_bcol
        lda #1
        sta sh_bdirty
        jmp PrepShowPtrs

; ------------------------------------------------------------------ ShowStepRNG
        SUBROUTINE
ShowStepRNG
        lda sh_rng
        lsr
        bcc .nx
        eor #$B8
.nx     sta sh_rng
        rts

; ------------------------------------------------------------------ ShowWorkImpl
; A = 0 (VBLANK) or 1 (Overscan).
        SUBROUTINE
ShowWorkImpl
        cmp #0
        beq .part0
        ; Overscan (part 1): rebuild 48px solid banner if bit 0 set!
        lda sh_bdirty
        and #$01
        beq .os_done
        TIME_LEFT 27
        bcc .os_done
        jmp BuildShowBan
.os_done
        rts

.part0  ; Deferred RPG outcome (runs in its own clean VBLANK -> 262-line lock even on Collapse!)
        bit sh_bdirty
        bpl .p0_go
        lda sh_bdirty
        and #$7F
        sta sh_bdirty
        jmp ApplyShowOutcome
.p0_go  jsr SyncDisplay
        jsr ShowStepRNG

        ; RESET -> Western Title
        lda btnNew
        and #$01
        beq .not_rst
        lda #ROOM_TITLE
        sta nextroom
        rts

.not_rst
        jsr UpdateDuel
        jsr UpdateShowAudio
        jmp PrepShowPtrs

; ------------------------------------------------------------------ UpdateDuel
        SUBROUTINE
UpdateDuel
        ; Roll horizon tumbleweed
        lda frame
        and #$03
        bne .tw_ok
        inc sh_tumb
        lda sh_tumb
        cmp #150
        bcc .tw_ok
        lda #10
        sta sh_tumb
.tw_ok
        ; Advance bullet tracer if flying
        lda sh_buldir
        beq .bul_ok
        cmp #1
        beq .bul_r
        lda sh_bulx
        sec
        sbc #8
        cmp #SH_PLAYER_X+8
        bcc .bul_st
        sta sh_bulx
        jmp .bul_ok
.bul_r  lda sh_bulx
        clc
        adc #8
        cmp #SH_OPP_X
        bcs .bul_st
        sta sh_bulx
        jmp .bul_ok
.bul_st lda #0
        sta sh_buldir
.bul_ok
        ; Decay gunshot SFX & 2-frame sky glare muzzle flash
        lda #0
        sta sh_flash
        lda sh_sfx
        beq .sfx_ok
        dec sh_sfx
        cmp #19
        bcc .sfx_ok
        lda #$0E
        sta sh_flash
.sfx_ok
        ; State machine dispatch
        lda sh_state
        beq .do_ready
        cmp #SH_ST_WAIT
        beq .do_wait
        cmp #SH_ST_TWITCH
        bne .go_res
        jmp .do_twitch
.go_res jmp .do_result

; --- SH_ST_READY: press Fire to start standoff ---
.do_ready
        lda btnNew
        and #$80
        beq .ret0
        lda #SH_ST_WAIT
        sta sh_state
        lda #SH_P_STANCE
        sta sh_p0p
        sta sh_p1p
        lda #0
        sta sh_bluff_cnt
        sta sh_react
        lda #50
        sta sh_hb
        lda #1
        sta sh_bdirty
        ; Random standoff wait: 96..223 frames (~1.6 to 3.7 seconds)
        jsr ShowStepRNG
        lda sh_rng
        and #$7F
        clc
        adc #96
        sta sh_wait
        ; Drifter (0) never bluffs; Gunhand (1) / Deadeye (2) ~50% bluff chance
        lda sh_diff
        beq .no_bl
        jsr ShowStepRNG
        lda sh_rng
        and #$01
        beq .no_bl
        lda sh_wait
        lsr
        clc
        adc #10
        sta sh_bluff_at
        rts
.no_bl  lda #0
        sta sh_bluff_at
.ret0   rts

; --- SH_ST_WAIT: tension builds; drawing early = SHOT FIRST! ---
.do_wait
        lda btnNew
        and #$80
        beq .wait_tk
        lda #2                  ; outcome = SHOT FIRST! (dishonourable win)
        sta sh_out
        lda #SH_P_FIRE
        sta sh_p0p
        lda #SH_P_DOWN
        sta sh_p1p
        lda #1
        sta sh_buldir
        lda #SH_PLAYER_X+14
        sta sh_bulx
        jmp .enter_res

.wait_tk
        lda sh_bluff_cnt
        beq .chk_bl
        dec sh_bluff_cnt
        bne .w_dec
        lda #SH_P_STANCE
        sta sh_p1p
        jmp .w_dec
.chk_bl lda sh_bluff_at
        beq .w_dec
        cmp sh_wait
        bne .w_dec
        lda #0
        sta sh_bluff_at
        lda #14
        sta sh_bluff_cnt
        lda #SH_P_BLUFF
        sta sh_p1p

.w_dec  dec sh_wait
        bne .ret0
        ; REAL TWITCH TELL!
        lda #SH_ST_TWITCH
        sta sh_state
        lda #SH_P_TWITCH
        sta sh_p1p
        lda #SH_OPP_X-6
        sta sh_bulx
        lda #0
        sta sh_react
        sta sh_bluff_cnt
        rts

; --- SH_ST_TWITCH: reaction window open! ---
.do_twitch
        lda btnNew
        and #$80
        beq .tw_tk
        ; Player drew cleanly! Check Lightning (<= 12 frames, or <= 15 with Heavy Iron)
        ldx #13
        ldy #ST_TOOLS
        jsr StReadByte
        and #$08                ; heavy_iron?
        beq .chk_lt
        ldx #16
.chk_lt stx r0
        lda #0                  ; CLEAN DRAW!
        ldx sh_react
        cpx r0
        bcs .cl_set
        lda #1                  ; LIGHTNING!
.cl_set sta sh_out
        lda #SH_P_FIRE
        sta sh_p0p
        lda #SH_P_DOWN
        sta sh_p1p
        lda #1
        sta sh_buldir
        lda #SH_PLAYER_X+14
        sta sh_bulx
        jmp .enter_res

.tw_tk  inc sh_react
        ; Effective window = ShOppWinL[sh_diff] + rank*2 + (6 if heavy_iron else 0)
        ldx sh_diff
        lda ShOppWinL,x
        sta r0
        ldy #ST_RANK
        jsr StReadByte
        asl                     ; rank * 2
        clc
        adc r0
        sta r0
        ldy #ST_TOOLS
        jsr StReadByte
        and #$08                ; heavy_iron (+6 frames = +100ms!)
        beq .win_ok
        lda r0
        clc
        adc #6
        sta r0
.win_ok lda sh_react
        cmp r0
        bcc .ret1
        ; TOO SLOW! Opponent shoots first!
        lda #3                  ; outcome = TOO SLOW
        sta sh_out
        lda #SH_P_DOWN
        sta sh_p0p
        lda #SH_P_FIRE
        sta sh_p1p
        lda #2
        sta sh_buldir
        lda #SH_OPP_X-4
        sta sh_bulx

.enter_res
        lda #20
        sta sh_sfx
        lda #40
        sta sh_res_tmr
        lda #SH_ST_RESULT
        sta sh_state
        lda #$81                ; bit 7 = ApplyShowOutcome in Overscan, bit 0 = rebuild banner!
        sta sh_bdirty
        rts

; --- SH_ST_RESULT: wait settle timer, then Fire returns to the world! ---
.do_result
        lda sh_res_tmr
        beq .res_rdy
        dec sh_res_tmr
        rts
.res_rdy
        lda btnNew
        and #$80
        beq .ret1
        lda sh_ret
        sta nextroom
.ret1   rts

; ------------------------------------------------------------------ ApplyShowOutcome
; Applies real RPG rewards/penalties once on shot resolution!
        SUBROUTINE
ApplyShowOutcome
        lda sh_out
        clc
        adc #1                  ; 1=clean, 2=lightning, 3=shot_first, 4=too_slow
        ldy #ST_DUEL_RES
        jsr StWriteByte

        lda sh_out
        cmp #3
        bne .player_won
        ; --- TOO SLOW: collapse (-$25 doctor loss, wake at nearest town next dawn!) ---
        FAR SL_BASIN, BasinCollapse
        lda #ROOM_RIDE
        sta sh_ret
        rts

.player_won
        ; Increment ST_SHOWS_WON
        ldy #ST_SHOWS_WON
        jsr StReadByte
        clc
        adc #1
        bcc .sw_ok
        lda #$FF
.sw_ok  jsr StWriteByte

        lda sh_out
        cmp #2
        beq .shot_first

        ; --- CLEAN DRAW (0) or LIGHTNING (1) ---
        ; Cash (if sh_type != 2 bounty fight): 20 + diff*10 + (10 if lightning)
        lda sh_type
        cmp #2
        beq .no_cash
        ldx sh_diff
        lda ShCashTab,x
        ldx sh_out
        beq .add_c
        clc
        adc #10                 ; Lightning bonus +$10!
.add_c  FAR_A SL_BASIN, BasinAddCash
.no_cash
        ; XP: 12 + diff*6 + (6 if lightning)
        ldx sh_diff
        lda ShXpTab,x
        ldx sh_out
        beq .add_x
        clc
        adc #6                  ; Lightning bonus +6 XP!
.add_x  FAR_A SL_BASIN, BasinAddXP

        ; Rep bump: sh_type==0 (Marshal/Town) -> rep_iron+1; sh_type==1 (Trail) -> rep_range+1
        lda sh_type
        cmp #2
        bcs .rep_done
        ldy #ST_REP
        jsr StReadByte
        sta r0
        lda sh_type
        bne .rep_rng
        lda r0
        and #$0F
        cmp #3
        bcs .rep_done
        inc r0
        jmp .rep_wr
.rep_rng
        lda r0
        lsr
        lsr
        lsr
        lsr
        cmp #3
        bcs .rep_done
        lda r0
        clc
        adc #$10
        sta r0
.rep_wr lda r0
        ldy #ST_REP
        jsr StWriteByte
.rep_done
        rts

.shot_first
        ; Dishonourable win: smaller cash ($15) & XP (8), PLUS WireReportCrime(1)!
        lda sh_type
        cmp #2
        beq .sf_xp
        lda #15
        FAR_A SL_BASIN, BasinAddCash
.sf_xp  lda #8
        FAR_A SL_BASIN, BasinAddXP
        lda #1
        FAR_A SL_WIRE, WireReportCrime
        rts

ShCashTab .byte 20, 30, 40
ShXpTab   .byte 12, 18, 24

; ------------------------------------------------------------------ UpdateShowAudio
; Exact M0-3 2-channel TIA sound design (wind, heartbeat, bluff, hammer-cock, gunshot!)
        SUBROUTINE
UpdateShowAudio
        lda sh_sfx
        beq .no_shot
        lda #$08
        sta AUDC0
        lda #22
        sec
        sbc sh_sfx
        sta AUDF0
        lda sh_sfx
        lsr
        sta AUDV0
        lda sh_sfx
        cmp #8
        bcc .c1_off
        lda #$07
        sta AUDC1
        lda #$1A
        sta AUDF1
        lda sh_sfx
        lsr
        sta AUDV1
        rts
.c1_off lda #0
        sta AUDV1
        rts

.no_shot
        lda sh_state
        cmp #SH_ST_TWITCH
        bne .wind
        lda #0
        sta AUDV0               ; wind cuts dead on real twitch!
        lda sh_react
        cmp #7
        bcs .tw_q
        cmp #3
        bcc .tw_clk
        lda #$08                ; crisp leather draw slap
        sta AUDC1
        lda #$04
        sta AUDF1
        lda #6
        sta AUDV1
        rts
.tw_clk lda #$0C                ; sharp metallic hammer click!
        sta AUDC1
        lda #$02
        sta AUDF1
        lda #7
        sta AUDV1
        rts
.tw_q   lda #0
        sta AUDV1
        rts

.wind   lda #$08
        sta AUDC0
        lda frame
        lsr
        lsr
        lsr
        and #$0F
        cmp #8
        bcc .w_up
        eor #$0F
.w_up   clc
        adc #$17
        sta AUDF0
        lda sh_state
        cmp #SH_ST_WAIT
        beq .w_tns
        lda #1
        sta AUDV0
        lda #0
        sta AUDV1
        rts
.w_tns  lda frame
        lsr
        lsr
        lsr
        lsr
        and #$01
        clc
        adc #1
        sta AUDV0

        lda sh_bluff_cnt
        cmp #11
        bcc .hb
        lda #$08
        sta AUDC1
        lda #$06
        sta AUDF1
        lda #3
        sta AUDV1
        rts
.hb     dec sh_hb
        bne .hb_p
        lda #54
        ldx sh_wait
        cpx #64
        bcs .hb_s
        lda #36
.hb_s   sta sh_hb
.hb_p   lda sh_hb
        cmp #15
        bcs .hb_0
        cmp #10
        bcs .hb_1
        cmp #7
        bcs .hb_0
        cmp #2
        bcs .hb_2
.hb_0   lda #0
        sta AUDV1
        rts
.hb_1   lda #$0C
        sta AUDC1
        lda #$1F
        sta AUDF1
        lda #5
        sta AUDV1
        rts
.hb_2   lda #$0C
        sta AUDC1
        lda #$1B
        sta AUDF1
        lda #6
        sta AUDV1
        rts

; ------------------------------------------------------------------ PrepShowPtrs
        SUBROUTINE
PrepShowPtrs
        ldx sh_p0p
        lda ShPoseLo,x
        sta sh_p0g
        lda ShPoseHi,x
        sta sh_p0g+1
        ldx sh_p1p
        lda ShPoseLo,x
        sta sh_p1g
        lda ShPoseHi,x
        sta sh_p1g+1
        lda #<ShPlayerCol
        sta sh_p0c
        lda #>ShPlayerCol
        sta sh_p0c+1
        lda sh_p1p
        cmp #SH_P_TWITCH
        beq .twc
        lda #<ShOppCol
        sta sh_p1c
        lda #>ShOppCol
        sta sh_p1c+1
        jmp .col
.twc    lda #<ShOppTwCol
        sta sh_p1c
        lda #>ShOppTwCol
        sta sh_p1c+1
.col    lda #$1E
        ldx sh_state
        cpx #SH_ST_RESULT
        bne .c_ok
        ldx sh_out
        cpx #2
        beq .c_er
        cpx #3
        beq .c_sl
        lda #$CE                ; mint-gold win!
        bne .c_ok
.c_er   lda #$3A                ; fiery orange SHOT FIRST!
        bne .c_ok
.c_sl   lda #$48                ; crimson TOO SLOW!
.c_ok   sta sh_bcol
        rts

; ------------------------------------------------------------------ BuildShowBan
; Packs 12-char solid 60fps 48-pixel status banner into ban_buf!
SH_BSTR = ban_buf + 18

        SUBROUTINE
BuildShowBan
        lda sh_bdirty
        and #$FE
        sta sh_bdirty
        lda sh_state
        beq .b_rdy
        cmp #SH_ST_RESULT
        beq .b_res
        lda #3                  ; "HOLD STEADY "
        bne .b_cp
.b_rdy  lda sh_diff             ; 0=DRIFTER, 1=GUNHAND, 2=DEADEYE
        jmp .b_cp
.b_res  lda sh_out
        clc
        adc #4                  ; 4=CLEAN DRAW!, 5=LIGHTNING!, 6=SHOT FIRST!, 7=TOO SLOW...
.b_cp   tax
        lda ShBanLo,x
        sta mw
        lda ShBanHi,x
        sta mw+1
        ldy #11
.lp     lda (mw),y
        sta SH_BSTR,y
        dey
        bpl .lp
        lda #<SH_BSTR
        sta tptr
        lda #>SH_BSTR
        sta tptr+1
        jmp PackBan48

ShBanLo .byte <ShB0,<ShB1,<ShB2,<ShB3,<ShB4,<ShB5,<ShB6,<ShB7
ShBanHi .byte >ShB0,>ShB1,>ShB2,>ShB3,>ShB4,>ShB5,>ShB6,>ShB7
ShB0    .byte "DRIFTER FIRE"
ShB1    .byte "GUNHAND FIRE"
ShB2    .byte "DEADEYE FIRE"
ShB3    .byte "HOLD STEADY "
ShB4    .byte "CLEAN DRAW! "
ShB5    .byte "LIGHTNING!  "
ShB6    .byte "SHOT FIRST! "
ShB7    .byte "TOO SLOW... "
