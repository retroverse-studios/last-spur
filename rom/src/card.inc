; card.inc: Room 7 — 96x80 Warm Ivory-Gold People, Faction, Camp & Trail Cards (SL_CARD).
;
; Card IDs (stored in ST_CARD_ID):
;   0 = CARD_MARSHAL   : Marshal Harlan Contract (Saloon)
;   1 = CARD_RUMOR     : Frontier Rumor / Chart Reveal + Drifter Duel (Saloon)
;   2 = CARD_OUTLAW    : Open Range Smuggler + Deadeye Duel (Saloon)
;   3 = CARD_AMBUSH    : Open Range Trail Ambush (Horizon Ride encounter)
;   4 = CARD_HUNTER    : Bounty Hunter Ambush (Hot Range / Rail fallback)
;   5 = CARD_CAMP      : Outlaw Camp (Cool Bounty $45 / Outlaw Duel / Camp)
;   6 = CARD_LANDMARK  : Open Range Landmark Discovery (Search / Camp / Ride)

CARD_MARSHAL    = 0
CARD_RUMOR      = 1
CARD_OUTLAW     = 2
CARD_AMBUSH     = 3
CARD_HUNTER     = 4
CARD_CAMP       = 5
CARD_LANDMARK   = 6
CARD_CAMP_MENU  = 7

; OpenCampMenu: called via FAR from SL_RIDE_LOGIC when pressing DOWN while camped!
        SUBROUTINE
OpenCampMenu
        lda #CARD_CAMP_MENU
        ldy #ST_CARD_ID
        jsr StWriteByte
        lda #ROOM_RIDE
        ldy #ST_CARD_RET
        jsr StWriteByte
        lda #0
        ldy #ST_CARD_PAR
        jsr StWriteByte
        lda #ROOM_CARD
        sta nextroom
        rts

        SUBROUTINE
CardInit
        ldy #ST_CARD_ID
        jsr StReadByte
        cmp #8
        bcc .id_ok
        lda #0
.id_ok  sta cd_id
        tax
        lda CardMaxTab,x
        sta cd_max
        ldy #ST_CARD_RET
        jsr StReadByte
        sta cd_ret
        ldy #ST_CARD_PAR
        jsr StReadByte
        sta cd_par
        lda #0
        sta cd_sel
        sta cd_step
        sta cd_msg
        sta cd_done
        lda #$FF
        sta cur                 ; hide hardware ball cursor (text uses '>' cursor)
        rts

CardMaxTab .byte 2, 2, 3, 3, 2, 3, 3, 3

; ------------------------------------------------------------------ CardWork
        SUBROUTINE
CardWork
        cmp #0
        beq .is_vbl
        jmp .draw
.is_vbl jsr SyncDisplay

        ; RESET -> Western Title
        lda btnNew
        and #$01
        beq .chk_sel
        lda #ROOM_TITLE
        sta nextroom
        rts

.chk_sel
        ; SELECT -> exit card back to cd_ret (blocked only during forced ambush/hunter unless resolved!)
        lda btnNew
        and #$02
        beq .chk_up
        lda cd_done
        bne .exit_c
        lda cd_id
        cmp #CARD_AMBUSH
        beq .chk_up             ; must resolve trail ambush!
        cmp #CARD_HUNTER
        beq .chk_up             ; must resolve bounty hunter!
.exit_c lda cd_ret
        sta nextroom
        rts

.chk_up lda cd_done
        bne .chk_fire_done
        lda joyNew
        and #$10                ; UP
        beq .chk_dn
        lda cd_sel
        beq .chk_dn
        dec cd_sel
        lda #0
        sta cd_step
        rts

.chk_dn lda joyNew
        and #$20                ; DOWN
        beq .chk_fire
        lda cd_sel
        clc
        adc #1
        cmp cd_max
        bcs .chk_fire
        sta cd_sel
        lda #0
        sta cd_step
        rts

.chk_fire_done
        lda btnNew
        and #$80
        bne .fd_go
        jmp .draw
.fd_go  lda cd_ret
        sta nextroom
        rts

.chk_fire
        lda btnNew
        and #$80
        bne .cf_go
        jmp .draw
.cf_go  ; Execute selected choice for cd_id!
        lda cd_id
        beq .act_marshal
        cmp #CARD_RUMOR
        beq .act_rumor
        cmp #CARD_OUTLAW
        beq .act_outlaw
        cmp #CARD_AMBUSH
        bne .na1
        jmp .act_ambush
.na1    cmp #CARD_HUNTER
        bne .na2
        jmp .act_hunter
.na2    cmp #CARD_CAMP
        bne .na3
        jmp .act_camp
.na3    cmp #CARD_LANDMARK
        bne .na4
        jmp .act_landmark
.na4    jmp .act_camp_menu

; --- Card 0: MARSHAL CONTRACT (0=Gunhand Duel, 1=Pass) ---
.act_marshal
        lda cd_sel
        bne .exit_c
        lda #1                  ; Gunhand diff
        ldx #0                  ; Contract type (+$30, +18 XP, +1 Iron Rep)
        jmp LaunchShowdown

; --- Card 1: FRONTIER RUMOR (0=Mark Chart +8 XP, 1=Drifter Duel) ---
.act_rumor
        lda cd_sel
        bne .rum_duel
        ; Reveal first unknown landmark (7..22) on Territory Map!
        ldx #7
.rlp    stx r2
        jsr StKnownLm
        beq .found_lm
        ldx r2
        inx
        cpx #23
        bne .rlp
        ; All landmarks already known -> still grant +8 XP!
        lda #8
        FAR_A SL_BASIN, BasinAddXP
        lda #2                  ; "ALL SITES KNOWN! +8 XP"
        jmp .show_msg_done
.found_lm
        ldx r2
        jsr StSetKnownLm
        lda #8
        FAR_A SL_BASIN, BasinAddXP
        lda #1                  ; "SITE MARKED ON MAP!"
        jmp .show_msg_done
.rum_duel
        lda #0                  ; Drifter diff
        ldx #0                  ; Purse duel (+$20, +12 XP)
        jmp LaunchShowdown

; --- Card 2: OUTLAW SMUGGLER (0=Take $30 Hot, 1=Deadeye Duel, 2=Walk Away) ---
.act_outlaw
        lda cd_sel
        beq .out_pay
        cmp #1
        beq .out_duel
        jmp .exit_c
.out_pay
        lda #30
        FAR_A SL_BASIN, BasinAddCash
        lda #10
        FAR_A SL_BASIN, BasinAddXP
        ; rep_range+1
        ldy #ST_REP
        jsr StReadByte
        sta r0
        and #$F0
        cmp #$30
        bcs .or_ok
        lda r0
        clc
        adc #$10
        ldy #ST_REP
        jsr StWriteByte
.or_ok  ldy #ST_TOWN_ID
        jsr StReadByte
        sta sec_lm
        lda #1
        FAR_A SL_WIRE, WireReportCrime
        lda #3                  ; "PAID $30! WIRE IS HOT!"
        jmp .show_msg_done
.out_duel
        lda #2                  ; Deadeye diff ($40 purse!)
        ldx #1                  ; Range duel
        jmp LaunchShowdown

; --- Card 3: TRAIL AMBUSH (0=Draw Iron, 1=Ride Away, 2=Parley/Bribe) ---
.act_ambush
        lda cd_sel
        beq .amb_duel
        cmp #1
        beq .amb_ride
        ; Choice 2: PARLEY (Rank >= 2 OR rep_range >= 2 -> +4 XP free; else $20 bribe; else duel!)
        ldy #ST_RANK
        jsr StReadByte
        cmp #2
        bcs .parley_ok
        ldy #ST_REP
        jsr StReadByte
        lsr
        lsr
        lsr
        lsr
        cmp #2
        bcs .parley_ok
        ; Try $20 bribe
        lda #20
        ldx #0
        FAR_A SL_BASIN, BasinSubCash
        bcs .bribe_ok
        lda #0                  ; no cash & low rank -> forced Drifter showdown!
        ldx #1
        jmp LaunchShowdown
.bribe_ok
        lda #5                  ; "PAID $20 TOLL. CLEAR!"
        jmp .show_msg_done
.parley_ok
        lda #4                  ; +4 XP (exact model/game.py:418!)
        FAR_A SL_BASIN, BasinAddXP
        lda #4                  ; "PARLEY WORKED! +4 XP"
        jmp .show_msg_done
.amb_ride
        ; Horse Tier >= 2 escapes cleanly (matching model/game.py:414!)
        lda gear
        and #$03
        cmp #2
        bcc .amb_duel
        lda #6                  ; "OUTRAN THEM CLEANLY!"
        jmp .show_msg_done
.amb_duel
        lda #0                  ; Drifter (or Gunhand if heat_range >= 2)
        ldy #ST_HEAT
        jsr StReadByte
        lsr
        lsr
        lsr
        lsr
        cmp #2
        bcc .ad_go
        lda #1
.ad_go  ldx #1                  ; Trail encounter type
        jmp LaunchShowdown

; --- Card 4: BOUNTY HUNTER (0=Draw Iron Gunhand, 1=Pay $30 Bribe) ---
.act_hunter
        lda cd_sel
        beq .hun_duel
        lda #30
        ldx #0
        FAR_A SL_BASIN, BasinSubCash
        bcc .hun_duel           ; short on cash -> must draw!
        ; Cool heat_range by 1
        ldy #ST_HEAT
        jsr StReadByte
        sta r0
        and #$F0
        beq .h_cool_ok
        lda r0
        sec
        sbc #$10
        ldy #ST_HEAT
        jsr StWriteByte
.h_cool_ok
        lda #7                  ; "HUNTER BOUGHT OFF (-$30)"
        jmp .show_msg_done
.hun_duel
        lda #1                  ; Gunhand diff
        ldx #2                  ; Bounty fight (no purse)
        jmp LaunchShowdown

; --- Card 5: OUTLAW CAMP (0=Cool Bounty $45, 1=Outlaw Duel Deadeye, 2=Make Camp) ---
.act_camp
        lda cd_sel
        beq .do_cool
        cmp #1
        beq .camp_duel
        ; Choice 2: Make Camp until Dawn!
        FAR SL_BASIN, MakeCamp
        lda #ROOM_RIDE
        sta nextroom
        rts
.camp_duel
        lda #2                  ; Deadeye ($40 purse!)
        ldx #1
        jmp LaunchShowdown
.do_cool
        FAR SL_WIRE, WireCoolBounty
        jmp .show_msg_stay      ; A = 8 (BOUNTY COOLED!) or 9 (NEED $45 CASH!)

; --- Card 6: OPEN RANGE LANDMARK (0=Search +$25, 1=Make Camp, 2=Ride On) ---
.act_landmark
        lda cd_sel
        beq .do_search
        cmp #1
        beq .lm_camp
        jmp .exit_c
.lm_camp
        FAR SL_BASIN, MakeCamp
        lda #ROOM_RIDE
        sta nextroom
        rts
.do_search
        lda cd_par              ; landmark id (7..23) -> bit = (id - 7) & 7
        sec
        sbc #7
        and #7
        tax
        lda CdBit,x
        sta r2
        ldy #ST_SIDE_BITS
        jsr StReadByte
        and r2
        bne .already
        ldy #ST_SIDE_BITS
        jsr StReadByte
        ora r2
        jsr StWriteByte
        lda #25
        FAR_A SL_BASIN, BasinAddCash
        lda #12
        FAR_A SL_BASIN, BasinAddXP
        lda #10                 ; "FOUND $25 CACHE! +12 XP"
        jmp .show_msg_done
.already
        lda #11                 ; "SITE ALREADY SEARCHED"
        jmp .show_msg_stay

; --- Card 7: CAMP & TRAIL LOG MENU (0=Save Code, 1=SaveKey P2, 2=Options) ---
.act_camp_menu
        lda cd_sel
        beq .cm_save
        cmp #1
        beq .cm_sk
        ; Choice 2: Open Room 1 Options (has RESUME GAME!)
        lda #ROOM_OPTS
        sta nextroom
        rts
.cm_save
        lda #0                  ; Save / Display 25-digit Trail Log
        beq .cm_go_tl
.cm_sk  lda #2                  ; Save full 128-byte state to Port 2 SaveKey!
.cm_go_tl
        ldy #ST_LOG_MODE
        jsr StWriteByte
        lda #ROOM_RIDE
        ldy #ST_LOG_RET
        jsr StWriteByte
        lda #ROOM_TRAIL
        sta nextroom
        rts

CdBit   .byte $01,$02,$04,$08,$10,$20,$40,$80

.show_msg_done
        sta cd_msg
        lda #1
        sta cd_done
        lda #0
        sta cd_step
        rts

.show_msg_stay
        sta cd_msg
        lda #0
        sta cd_step
        rts

; LaunchShowdown: A = diff (0..2), X = type (0..2), returns to cd_ret!
LaunchShowdown
        ldy #ST_DUEL_DIFF
        jsr StWriteByte
        txa
        ldy #ST_DUEL_TYPE
        jsr StWriteByte
        lda cd_ret
        ldy #ST_DUEL_RET
        jsr StWriteByte
        lda #ROOM_SHOW
        sta nextroom
        rts

; --- Incremental 96x80 card drawer (18 half-lines: 0..17) ---
.draw   lda cd_step
        cmp #18
        bcs .d_ret
        TIME_LEFT 54
        bcc .d_ret
        lda cd_step
        inc cd_step
        FAR_A SL_CARD_TXT, TxtDrawCard
.d_ret  rts
