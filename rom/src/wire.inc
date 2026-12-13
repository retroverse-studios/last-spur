; wire.inc: M4 — The Wire & The Law Engine (SL_WIRE = 12).
;
; Pure-6507 exact match to ../model/wire.py and ../model/game.py:
;   - WireConnectedMask  : 7-town BFS over intact 8-bit telegraph spans
;   - WireTownHasLive    : checks if town has >= 1 live overhead telegraph span
;   - WireCutSpan        : Cutters ($01) cut span -> rep_range+1, rep_iron-1, repair in 5 days
;   - WireMendSpan       : Splicer ($02) mend span -> +$25, +10 XP, rep_iron+1
;   - WireToggleSpan     : Cut if live, Mend if cut (Depot Wire Spur menu)
;   - WireCheckRepairs   : Syndicate linemen auto-repair cut spans after LINEMAN_DAYS (5)
;   - WireReportCrime    : In town -> propagate wire heat over live circuit ONLY;
;                          Off-wire -> bump heat_range & spawn physical WitnessRider!
;   - WireTickWitnesses  : Advance all in-flight WitnessRiders by A steps (Manhattan X then Y)
;   - WirePayTownFine    : Pay BOUNTY_FINE ($30), reduce heat_wire & connected circuit heat

        EMIT_WIRE_DATA

; ------------------------------------------------------------------ WireConnectedMask
; In:  A = start_town_id (0..6)
; Out: A = 7-bit bitmask of towns reachable over `intact` spans.
; Uses: r0 (mask), r1 (prev mask). ~3x faster via precomputed WrEdgeMask!
        SUBROUTINE
WireConnectedMask
        tax
        lda WrBit,x
        sta r0                  ; reachable mask
.pass   lda r0
        sta r1                  ; save previous mask
        ldx #SPAN_COUNT-1
.edge   lda intact
        and WrBit,x
        beq .next
        lda WrEdgeMask,x
        and r0
        beq .next
        lda r0
        ora WrEdgeMask,x
        sta r0
.next   dex
        bpl .edge
        lda r0
        cmp r1
        bne .pass               ; repeat until fixed point (<= 4 passes)
        rts

; ------------------------------------------------------------------ WireTownHasLive
; In:  A = town_id (0..6)
; Out: A = 1 if >= 1 intact span touches this town, else 0.
        SUBROUTINE
WireTownHasLive
        sta r0
        ldx #SPAN_COUNT-1
.l      lda intact
        and WrBit,x
        beq .n
        lda WrSpanA,x
        cmp r0
        beq .yes
        lda WrSpanB,x
        cmp r0
        beq .yes
.n      dex
        bpl .l
        lda #0
        rts
.yes    lda #1
        rts

; ------------------------------------------------------------------ WireCutSpan
; In:  A = span_id (0..7)
; Out: A = bg_msg code (9=WIRE CUT!, 10=NEED CUTTERS, 3=UNAVAILABLE)
        SUBROUTINE
WireCutSpan
        sta mb                  ; span_id
        tax
        lda intact
        and WrBit,x
        bne .is_live
        lda #3                  ; already cut
        rts
.is_live
        ldy #ST_TOOLS
        jsr StReadByte
        and #$01                ; Cutters?
        bne .has_cut
        lda #10                 ; NEED CUTTERS!
        rts
.has_cut
        ldx mb
        lda WrBit,x
        eor #$FF
        and intact
        sta intact              ; clear span bit!
        ; Schedule Syndicate lineman repair in LINEMAN_DAYS (5) days
        lda day
        clc
        adc #LINEMAN_DAYS
        bcc .rd_ok
        lda #$FF
.rd_ok  pha
        lda mb
        clc
        adc #ST_REPAIR
        tay
        pla
        jsr StWriteByte
        ; rep_range = min(3, rep_range + 1), rep_iron = max(0, rep_iron - 1)
        ldy #ST_REP
        jsr StReadByte
        sta r0
        and #$0F
        beq .ir0
        sec
        sbc #1
.ir0    sta r1
        lda r0
        lsr
        lsr
        lsr
        lsr
        cmp #3
        bcs .rg3
        clc
        adc #1
.rg3    asl
        asl
        asl
        asl
        ora r1
        ldy #ST_REP
        jsr StWriteByte
        lda #9                  ; WIRE CUT!
        rts

; ------------------------------------------------------------------ WireMendSpan
; In:  A = span_id (0..7)
; Out: A = bg_msg code (11=MENDED! +$25, 12=NEED SPLICER, 3=UNAVAILABLE)
        SUBROUTINE
WireMendSpan
        sta mb
        tax
        lda intact
        and WrBit,x
        beq .is_cut
        lda #3                  ; already live
        rts
.is_cut ldy #ST_TOOLS
        jsr StReadByte
        and #$02                ; Splicer?
        bne .has_spl
        lda #12                 ; NEED SPLICER!
        rts
.has_spl
        ldx mb
        lda intact
        ora WrBit,x
        sta intact              ; restore span bit!
        lda mb
        clc
        adc #ST_REPAIR
        tay
        lda #0
        jsr StWriteByte
        ; rep_iron = min(3, rep_iron + 1)
        ldy #ST_REP
        jsr StReadByte
        pha
        and #$0F
        cmp #3
        bcs .irok
        pla
        clc
        adc #1
        jmp .irst
.irok   pla
.irst   ldy #ST_REP
        jsr StWriteByte
        lda #25                 ; +$25 Syndicate pay
        FAR_A SL_BASIN, BasinAddCash
        lda #10                 ; +10 XP
        FAR_A SL_BASIN, BasinAddXP
        lda #11                 ; MENDED! +$25
        rts

; ------------------------------------------------------------------ WireToggleSpan
; In: A = span_id (0..7) -> cuts if intact, mends if cut!
        SUBROUTINE
WireToggleSpan
        tax
        lda intact
        and WrBit,x
        beq .mend
        txa
        jmp WireCutSpan
.mend   txa
        jmp WireMendSpan

; ------------------------------------------------------------------ WireCheckRepairs
; Called whenever `day` advances: mends any cut span whose repair_due <= day.
        SUBROUTINE
WireCheckRepairs
        ldx #SPAN_COUNT-1
.lp     lda intact
        and WrBit,x
        bne .nx
        txa
        clc
        adc #ST_REPAIR
        tay
        jsr StReadByte
        beq .nx                 ; 0 = not scheduled
        cmp day
        beq .fix
        bcs .nx                 ; day < repair_due -> still cut!
.fix    lda intact
        ora WrBit,x
        sta intact
        txa
        clc
        adc #ST_REPAIR
        tay
        lda #0
        jsr StWriteByte
.nx     dex
        bpl .lp
        rts

; ------------------------------------------------------------------ WirePropagateTown
; Local helper: A = origin_town_id (0..6), mw = heat_val (1..3).
; Sets ST_TOWN_HEAT[t] = max(ST_TOWN_HEAT[t], mw) for all towns in live circuit!
        SUBROUTINE
WirePropagateTown
        jsr WireConnectedMask   ; A = 7-bit reachable mask
        sta mw+1
        ldx #LM_TOWNS-1
.lp     lda mw+1
        and WrBit,x
        beq .nx
        txa
        clc
        adc #ST_TOWN_HEAT
        tay
        jsr StReadByte
        cmp mw
        bcs .nx
        lda mw
        jsr StWriteByte
.nx     dex
        bpl .lp
        rts

; ------------------------------------------------------------------ WireReportCrime
; In: A = heat_delta (typically 1). Exact match to model/game.py:report_crime!
        SUBROUTINE
WireReportCrime
        sta mw                  ; heat_delta
        lda sec_lm
        cmp #LM_TOWNS
        bcs .off_wire

        ; --- In Iron Line town: bump heat_wire (max 3) & wire to live circuit ONLY! ---
        ldy #ST_HEAT
        jsr StReadByte
        sta mb                  ; save full byte
        and #$0F
        clc
        adc mw
        cmp #4
        bcc .hw_ok
        lda #3
.hw_ok  sta mw                  ; new heat_wire (0..3)
        lda mb
        and #$F0
        ora mw
        ldy #ST_HEAT
        jsr StWriteByte
        lda sec_lm
        jmp WirePropagateTown

.off_wire
        ; --- Off-wire (Open Range): bump heat_range (max 3) & spawn physical WitnessRider! ---
        ldy #ST_HEAT
        jsr StReadByte
        sta mb
        lsr
        lsr
        lsr
        lsr
        clc
        adc mw
        cmp #4
        bcc .hr_ok
        lda #3
.hr_ok  asl
        asl
        asl
        asl
        sta r0
        lda mb
        and #$0F
        ora r0
        ldy #ST_HEAT
        jsr StWriteByte

        ; Spawn WitnessRider if ST_WIT_CNT < 4!
        ldy #ST_WIT_CNT
        jsr StReadByte
        cmp #4
        bcs .w_full
        sta mb                  ; slot index (0..3)
        clc
        adc #1
        ldy #ST_WIT_CNT
        jsr StWriteByte
        ; Target = NearestTown from (px, py)
        jsr WrNearestTown       ; X = target town id (0..6)
        txa
        pha
        lda mb
        clc
        adc #ST_WIT_DST
        tay
        pla
        jsr StWriteByte
        lda mb
        clc
        adc #ST_WIT_X
        tay
        lda px
        jsr StWriteByte
        lda mb
        clc
        adc #ST_WIT_Y
        tay
        lda py
        jsr StWriteByte
        lda mb
        clc
        adc #ST_WIT_TTL
        tay
        lda #16                 ; ttl = 16 (matching model/game.py:379!)
        jsr StWriteByte
.w_full rts

; Local NearestTown (0..6) by Manhattan distance from (px, py) -> X = best town id.
        SUBROUTINE
WrNearestTown
        lda #$FF
        sta r0
        lda #0
        sta r1
        ldx #LM_TOWNS-1
.lp     lda px
        sec
        sbc WrTownX,x
        bpl .dx
        eor #$FF
        clc
        adc #1
.dx     sta r2
        lda py
        sec
        sbc WrTownY,x
        bpl .dy
        eor #$FF
        clc
        adc #1
.dy     clc
        adc r2
        cmp r0
        bcs .nx
        sta r0
        stx r1
.nx     dex
        bpl .lp
        ldx r1
        rts

; ------------------------------------------------------------------ WireTickWitnesses
; In: A = number of Manhattan steps to advance every active WitnessRider.
; Exact match to model/wire.py:advance_witnesses!
        SUBROUTINE
WireTickWitnesses
        sta fsave               ; step count (safe: FarCall already finished entry!)
        ldy #ST_WIT_CNT
        jsr StReadByte
        bne .has_w
        rts
.has_w  sta mb                  ; active count (1..4), walk backwards mb-1..0!
        dec mb
.w_lp   lda mb
        clc
        adc #ST_WIT_X
        tay
        jsr StReadByte
        sta r0                  ; wx
        lda mb
        clc
        adc #ST_WIT_Y
        tay
        jsr StReadByte
        sta r1                  ; wy
        lda mb
        clc
        adc #ST_WIT_DST
        tay
        jsr StReadByte
        sta r2                  ; dst town (0..6)
        lda mb
        clc
        adc #ST_WIT_TTL
        tay
        jsr StReadByte
        sta t0                  ; ttl
        lda fsave
        sta mw                  ; remaining steps for this witness

.step_l ldx r2
        lda r0
        cmp WrTownX,x
        bne .mv_x
        lda r1
        cmp WrTownY,x
        beq .arrived
        bcc .inc_y
        dec r1
        jmp .did_st
.inc_y  inc r1
        jmp .did_st
.mv_x   bcc .inc_x
        dec r0
        jmp .did_st
.inc_x  inc r0
.did_st dec t0
        ; Check arrival after step
        lda r0
        cmp WrTownX,x
        bne .chk_t
        lda r1
        cmp WrTownY,x
        beq .arrived
.chk_t  lda t0
        beq .remove             ; TTL expired -> witness gave up!
        dec mw
        bne .step_l

        ; Still in flight -> write back updated (wx, wy, ttl)
        lda mb
        clc
        adc #ST_WIT_X
        tay
        lda r0
        jsr StWriteByte
        lda mb
        clc
        adc #ST_WIT_Y
        tay
        lda r1
        jsr StWriteByte
        lda mb
        clc
        adc #ST_WIT_TTL
        tay
        lda t0
        jsr StWriteByte
        jmp .next_w

.arrived
        ; Witness reached depot! Bump heat_wire (max 3) & wire to dst's live circuit!
        ldy #ST_HEAT
        jsr StReadByte
        pha
        and #$0F
        cmp #3
        bcs .hw3
        clc
        adc #1
.hw3    sta mw                  ; new heat_wire
        pla
        and #$F0
        ora mw
        ldy #ST_HEAT
        jsr StWriteByte
        lda r2                  ; dst town id
        jsr WirePropagateTown

.remove ; Remove witness slot `mb` by swapping last slot into `mb`
        ldy #ST_WIT_CNT
        jsr StReadByte
        sec
        sbc #1
        ldy #ST_WIT_CNT
        jsr StWriteByte
        cmp mb
        beq .next_w             ; removed slot was already the last slot!
        sta r0                  ; last slot index
        ; Copy X, Y, DST, TTL from slot r0 -> slot mb
        ldx #0
.cp_s   lda WitBase,x
        clc
        adc r0
        tay
        jsr StReadByte
        pha
        lda WitBase,x
        clc
        adc mb
        tay
        pla
        jsr StWriteByte
        inx
        cpx #4
        bne .cp_s

.next_w dec mb
        bmi .done
        jmp .w_lp
.done   rts

WitBase .byte ST_WIT_X, ST_WIT_Y, ST_WIT_DST, ST_WIT_TTL

; ------------------------------------------------------------------ WirePayTownFine
; Exact fine payment at Sheriff or Rail Deputy: deducts $30, cools wire heat by 1,
; updates ST_TOWN_HEAT[town] = heat_wire! Out: A = 7 (PAID FINE), 2 (NO CASH), 3 (CLEAN).
        SUBROUTINE
WirePayTownFine
        sta mb                  ; town id
        lda mb
        clc
        adc #ST_TOWN_HEAT
        tay
        jsr StReadByte
        bne .wanted
        lda #3                  ; clean at this town!
        rts
.wanted ; Inline 16-bit ST_CASH - BOUNTY_FINE (0 extra FAR stack -> stack >= $F4!)
        ldy #ST_CASH_LO
        jsr StReadByte
        sec
        sbc #BOUNTY_FINE
        sta r0
        ldy #ST_CASH_HI
        jsr StReadByte
        sbc #0
        bcs .paid_c
        lda #2                  ; NO CASH
        rts
.paid_c ldy #ST_CASH_HI
        jsr StWriteByte
        lda r0
        ldy #ST_CASH_LO
        jsr StWriteByte
.paid   ldy #ST_HEAT
        jsr StReadByte
        sta r0
        and #$0F
        beq .hw0
        sec
        sbc #1
.hw0    sta r1                  ; new heat_wire
        lda r0
        and #$F0
        ora r1
        ldy #ST_HEAT
        jsr StWriteByte
        lda mb
        clc
        adc #ST_TOWN_HEAT
        tay
        lda r1
        jsr StWriteByte
        lda #7                  ; PAID FINE!
        rts

; ------------------------------------------------------------------ WireRailCheck
; "The wire beats the train!" (model/game.py:293-300).
; Called from SL_BLDG (bg_seek == 2) right after EconTakeRail moves player to dest town!
; Max 2 FAR levels deep (SL_BLDG -> SL_WIRE -> SL_BASIN) -> stack stays >= $F3!
        SUBROUTINE
WireRailCheck
        ldy #ST_TOWN_ID
        jsr StReadByte
        sta mb                  ; dest town id
        clc
        adc #ST_TOWN_HEAT
        tay
        jsr StReadByte
        beq .clean
        lda mb
        jsr WirePayTownFine
        cmp #7                  ; paid $30 deputy fine?
        beq .clean
        ; Couldn't afford $30 fine -> live Bounty Showdown on the platform!
        lda #1                  ; Gunhand diff
        ldy #ST_DUEL_DIFF
        jsr StWriteByte
        lda #2                  ; Bounty fight (no purse)
        ldy #ST_DUEL_TYPE
        jsr StWriteByte
        lda #ROOM_STREET
        ldy #ST_DUEL_RET
        jsr StWriteByte
        lda #ROOM_SHOW          ; caller switches to Showdown after LFSR seek!
        rts
.clean  lda #ROOM_STREET
        rts

; ------------------------------------------------------------------ WireCoolBounty
; Exact match to model/game.py:cool_bounty (at Outlaw Camp, -$45 cash):
;   heat_wire = max(0, hw - 2), heat_range = max(0, hr - 2),
;   ST_TOWN_HEAT[t] = min(ST_TOWN_HEAT[t], heat_wire) for all 7 towns!
; Out: A = 8 (BOUNTY COOLED!) or 9 (NEED $45 CASH!)
        SUBROUTINE
WireCoolBounty
        ldy #ST_CASH_LO
        jsr StReadByte
        sec
        sbc #COOL_COST
        sta r0
        ldy #ST_CASH_HI
        jsr StReadByte
        sbc #0
        bcs .paid
        lda #9                  ; NEED $45 CASH!
        rts
.paid   ldy #ST_CASH_HI
        jsr StWriteByte
        lda r0
        ldy #ST_CASH_LO
        jsr StWriteByte
        ; Drop heat_wire by 2 (min 0) & heat_range by 2 (min 0)
        ldy #ST_HEAT
        jsr StReadByte
        sta mb
        and #$0F
        sec
        sbc #2
        bcs .hw_ok
        lda #0
.hw_ok  sta r0                  ; new heat_wire
        lda mb
        lsr
        lsr
        lsr
        lsr
        sec
        sbc #2
        bcs .hr_ok
        lda #0
.hr_ok  asl
        asl
        asl
        asl
        ora r0
        ldy #ST_HEAT
        jsr StWriteByte
        ; Cap all 7 towns' known wire heat to <= new heat_wire!
        ldx #LM_TOWNS-1
.tlp    txa
        clc
        adc #ST_TOWN_HEAT
        tay
        jsr StReadByte
        cmp r0
        bcc .tnx
        beq .tnx
        lda r0
        jsr StWriteByte
.tnx    dex
        bpl .tlp
        lda #8                  ; BOUNTY COOLED! (-$45)
        rts

; ------------------------------------------------------------------ WireOpenRangeFire
; Called when player presses Fire on Horizon Ride at sec_lm >= 7!
; Out: A = 1 if Room 7 Card launched (Outlaw Camp or Open Range Site), 0 if should camp.
        SUBROUTINE
WireOpenRangeFire
        lda sec_lm
        cmp #20                 ; Dead Line (20..23) or empty ($FF) -> camp normally
        bcs .no_card
        ; Check if sec_lm is one of the 5 Outlaw Camps (7, 9, 10, 16, 18)
        ldx #4
.oc_lp  cmp WrOutlawIds,x
        beq .is_camp
        dex
        bpl .oc_lp
        lda #6                  ; CARD_LANDMARK
        bne .launch
.is_camp
        lda #5                  ; CARD_CAMP (Outlaw Camp: Cool Bounty $45 / Duel / Camp)
.launch ldy #ST_CARD_ID
        jsr StWriteByte
        lda #ROOM_RIDE
        ldy #ST_CARD_RET
        jsr StWriteByte
        lda sec_lm
        ldy #ST_CARD_PAR
        jsr StWriteByte
        lda #ROOM_CARD
        sta nextroom
        lda #1
        rts
.no_card
        lda #0
        rts

WrOutlawIds .byte 7, 9, 10, 16, 18

; ------------------------------------------------------------------ WireCheckAmbush
; Called on Horizon Ride after StepTravel finishes cleanly!
; Triggers Trail Ambush (Card 3) or Bounty Hunter (Card 4) on Open Range sectors.
        SUBROUTINE
WireCheckAmbush
        lda py
        cmp #SALT_REACH_ROWS    ; no ambushes inside northern Salt Reach (rows 0..3)
        bcc .none
        lda sec_lm
        cmp #LM_TOWNS           ; no ambushes inside Iron Line towns (0..6)
        bcc .none
        ; Bounty Hunter check when heat_range >= 2!
        ldy #ST_HEAT
        jsr StReadByte
        lsr
        lsr
        lsr
        lsr
        cmp #2
        bcc .chk_trl
        lda px
        eor py
        eor day
        and #$03
        bne .chk_trl
        lda #4                  ; CARD_HUNTER
        bne .trig
.chk_trl
        ; Open Range Trail Ambush: encounter == 3 (sec_attr & $C0 == $C0) off H-* corridor
        lda sec_attr
        and #$C0
        cmp #$C0
        bne .none
        lda px
        cmp #7                  ; keep Redwater -> Pole Ten spine clear on clean runs
        beq .none
        lda px
        eor py
        eor day
        eor seed
        and #$03
        bne .none
        lda #3                  ; CARD_AMBUSH
.trig   ldy #ST_CARD_ID
        jsr StWriteByte
        lda #ROOM_RIDE
        ldy #ST_CARD_RET
        jsr StWriteByte
        lda #0
        ldy #ST_CARD_PAR
        jsr StWriteByte
        lda #ROOM_CARD
        sta nextroom
.none   rts

; ------------------------------------------------------------------ WireTownSpanCount
; In: A = town_id (0..6). Out: A = number of telegraph spans touching town (1..4).
        SUBROUTINE
WireTownSpanCount
        sta r0
        lda #0
        sta r1
        ldx #SPAN_COUNT-1
.lp     lda WrSpanA,x
        cmp r0
        beq .inc
        lda WrSpanB,x
        cmp r0
        bne .nx
.inc    inc r1
.nx     dex
        bpl .lp
        lda r1
        rts

; ------------------------------------------------------------------ WireGetNthSpan
; In: X = town_id (0..6), A = n (0..3).
; Out: A = span_id (0..7), X = other_town_id (0..6), Carry = 1 if intact else 0.
        SUBROUTINE
WireGetNthSpan
        stx r0                  ; town_id
        sta r1                  ; countdown n
        ldx #0
.lp     lda WrSpanA,x
        cmp r0
        beq .hit_a
        lda WrSpanB,x
        cmp r0
        beq .hit_b
        bne .nx
.hit_a  lda WrSpanB,x
        jmp .chk
.hit_b  lda WrSpanA,x
.chk    sta r2                  ; other_town_id
        lda r1
        beq .found
        dec r1
.nx     inx
        cpx #SPAN_COUNT
        bne .lp
        lda #0
        clc
        rts
.found  lda intact
        and WrBit,x
        beq .is_cut
        txa
        ldx r2
        sec
        rts
.is_cut txa
        ldx r2
        clc
        rts
