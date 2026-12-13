; street_logic.inc: Room 4 Logic, 48px Dynamic Banner & M3 Town Economy (SL_STREET_LOGIC).

        EMIT_TOWN_DATA
        EMIT_STREET_PTR_TABLES

; ------------------------------------------------------------------ StreetInitImpl
        SUBROUTINE
StreetInitImpl
        ; Compute st_tod from live tick (0..11=Day, 12..15=Sunset, 16..23=Night)
        jsr CalcStreetTod

        ; Restore Street X (bit 7 = returning from building on foot!)
        ldy #ST_STREET_X
        jsr StReadByte
        pha
        and #$7F
        cmp #14
        bcs .xlo
        lda #14
.xlo    cmp #134
        bcc .xok
        lda #134
.xok    sta st_hx
        sta st_rx
        pla
        bmi .on_foot
        lda #1                  ; mounted when riding in from Horizon Ride / Rail
        bne .set_m
.on_foot
        lda #0                  ; on foot outside the door just exited
.set_m  sta st_mnt

        lda #0
        sta st_hdir
        sta st_rdir
        sta st_anim
        sta st_mov
        sta st_ndoor
        sta st_nhrs
        lda #$FF
        sta st_bmode
        ; Bit 0 = rebuild banner; bit 7 = overhead telegraph wire live for this town!
        ldy #ST_TOWN_ID
        jsr StReadByte
        FAR_A SL_WIRE, WireTownHasLive
        beq .no_w
        lda #$81
        bne .set_bd
.no_w   lda #$01
.set_bd sta st_bdirty

        jsr CheckStreetProx
        jmp StreetPrepPtrs

        SUBROUTINE
CalcStreetTod
        lda tick
        cmp #12
        bcc .day
        cmp #16
        bcc .sun
        lda #2                  ; Night (16..23)
        bne .set
.sun    lda #1                  ; Sunset (12..15)
        bne .set
.day    lda #0                  ; Day (0..11)
.set    sta st_tod
        rts

; ------------------------------------------------------------------ StreetWorkImpl
        SUBROUTINE
StreetWorkImpl
        cmp #0
        beq .part0
        ; Overscan (part 1): rebuild 48px solid banner if bit 0 of st_bdirty is set!
        lda st_bdirty
        and #$01
        beq .os_done
        TIME_LEFT 27
        bcc .os_done
        jmp BuildStreetBan
.os_done
        rts

.part0  jsr SyncDisplay
        jsr CalcStreetTod

        ; RESET -> Western Title Screen
        lda btnNew
        and #$01
        beq .chk_sel
        lda #ROOM_TITLE
        sta nextroom
        rts

.chk_sel
        ; SELECT -> Colour Territory Map (save px/py as cursor!)
        lda px
        ldy #ST_CURX
        jsr StWriteByte
        lda py
        ldy #ST_CURY
        jsr StWriteByte
        lda btnNew
        and #$02
        beq .chk_up
        lda #ROOM_MAP
        sta nextroom
        rts

.chk_up ; UP (fresh press) when on foot in front of a lit doorway -> enter Building!
        lda joyNew
        and #$10
        beq .chk_fire
        lda st_mnt
        bne .chk_fire
        lda st_ndoor
        beq .chk_fire
        sec
        sbc #1                  ; 0=Saloon, 1=Depot, 2=Sheriff, 3=Livery
        ldy #ST_BLDG_ID
        jsr StWriteByte
        lda st_rx
        ora #$80                ; bit 7 = return on foot outside this door!
        ldy #ST_STREET_X
        jsr StWriteByte
        lda #ROOM_BLDG
        sta nextroom
        rts

.chk_fire
        ; FIRE (fresh press): dismount/hitch horse, OR mount hitched horse!
        lda btnNew
        and #$80
        beq .chk_move
        lda st_mnt
        beq .try_mnt
        ; Mounted -> dismount & hitch right here
        lda #0
        sta st_mnt
        jmp .chk_move
.try_mnt
        lda st_nhrs
        beq .chk_move
        lda #1
        sta st_mnt
        lda st_hx
        sta st_rx
        lda st_hdir
        sta st_rdir

.chk_move
        lda #0
        sta st_mov
        lda joy
        and #$80                ; RIGHT
        beq .chk_l
        lda #1
        sta st_mov
        lda #0
        sta st_rdir
        lda st_mnt
        beq .walk_r
        sta st_hdir             ; 0 = face right (note A=1? Fix below!)
        lda #0
        sta st_hdir
        inc st_hx
        lda st_hx
        sta st_rx
        inc st_anim
        inc st_anim
        cmp #137
        bcs .leave_town
        jmp .after_mv
.walk_r lda frame
        and #1
        bne .after_mv
        inc st_rx
        inc st_anim
        inc st_anim
        lda st_rx
        cmp #138
        bcs .leave_town
        jmp .after_mv

.chk_l  lda joy
        and #$40                ; LEFT
        beq .after_mv
        lda #1
        sta st_mov
        lda #8                  ; REFPx bit 3 = face left!
        sta st_rdir
        lda st_mnt
        beq .walk_l
        sta st_hdir
        dec st_hx
        lda st_hx
        sta st_rx
        inc st_anim
        inc st_anim
        cmp #12
        bcc .leave_town
        jmp .after_mv
.walk_l lda frame
        and #1
        bne .after_mv
        dec st_rx
        inc st_anim
        inc st_anim
        lda st_rx
        cmp #11
        bcc .leave_town
        jmp .after_mv

.leave_town
        lda #ROOM_RIDE
        sta nextroom
        rts

.after_mv
        FAR SL_AUDIO, AudioStreetTick
        jsr CheckStreetProx
        jmp StreetPrepPtrs

; ------------------------------------------------------------------ StreetPrepPtrs
        SUBROUTINE
StreetPrepPtrs
        ldx st_tod
        lda StBldCLLo,x
        sta st_bcl
        lda StBldCLHi,x
        sta st_bcl+1
        lda StBldCRLo,x
        sta st_bcr
        lda StBldCRHi,x
        sta st_bcr+1
        lda StBldBkLo,x
        sta st_bbk
        lda StBldBkHi,x
        sta st_bbk+1

        lda st_tod
        beq .lamp_off
        lda frame
        lsr
        lsr
        and #$3F
        tax
        lda StMorseLamp,x
        beq .lamp_off
        lda #<StLampOn38
        sta st_lptr
        lda #>StLampOn38
        sta st_lptr+1
        jmp .door_p
.lamp_off
        lda #<StBlank38
        sta st_lptr
        lda #>StBlank38
        sta st_lptr+1

.door_p lda #<StBlank38
        sta st_dptr
        lda #>StBlank38
        sta st_dptr+1
        lda #16
        sta st_doorx
        ldx st_ndoor
        beq .spr_p
        dex
        lda StDoorPos,x
        sta st_doorx
        lda st_mnt
        bne .spr_p
        lda #<StDoorOn38
        sta st_dptr
        lda #>StDoorOn38
        sta st_dptr+1

.spr_p  lda st_tod
        cmp #2
        beq .h_ngt
        lda #<StHorseColDay
        sta st_p0c
        lda #>StHorseColDay
        sta st_p0c+1
        jmp .h_gfx
.h_ngt  lda #<StHorseColNgt
        sta st_p0c
        lda #>StHorseColNgt
        sta st_p0c+1

.h_gfx  lda st_mnt
        beq .h_hitched
        lda st_mov
        beq .h_still
        lda st_anim
        lsr
        lsr
        lsr
        and #$03
        tax
        lda StTrotLo,x
        sta st_p0g
        lda StTrotHi,x
        sta st_p0g+1
        jmp .r_spr
.h_hitched
        lda frame
        and #$20
        bne .h_still
        lda #<StHorseIdle1
        sta st_p0g
        lda #>StHorseIdle1
        sta st_p0g+1
        jmp .r_spr
.h_still
        lda #<StHorseIdle0
        sta st_p0g
        lda #>StHorseIdle0
        sta st_p0g+1

.r_spr  lda st_mnt
        beq .r_foot
        lda #<StRiderMnt
        sta st_p1g
        lda #>StRiderMnt
        sta st_p1g+1
        lda st_tod
        cmp #2
        beq .rm_n
        lda #<StRiderMntCD
        sta st_p1c
        lda #>StRiderMntCD
        sta st_p1c+1
        rts
.rm_n   lda #<StRiderMntCN
        sta st_p1c
        lda #>StRiderMntCN
        sta st_p1c+1
        rts

.r_foot lda st_tod
        cmp #2
        beq .rf_n
        lda #<StWalkColDay
        sta st_p1c
        lda #>StWalkColDay
        sta st_p1c+1
        jmp .rf_g
.rf_n   lda #<StWalkColNgt
        sta st_p1c
        lda #>StWalkColNgt
        sta st_p1c+1
.rf_g   lda st_mov
        beq .rf_st
        lda st_anim
        lsr
        lsr
        lsr
        and #$03
        tax
        lda StWalkLo,x
        sta st_p1g
        lda StWalkHi,x
        sta st_p1g+1
        rts
.rf_st  lda #<StWalkF0
        sta st_p1g
        lda #>StWalkF0
        sta st_p1g+1
        rts

; ------------------------------------------------------------------ CheckStreetProx
        SUBROUTINE
CheckStreetProx
        ; Check near hitched horse (|st_rx - st_hx| <= 18)
        lda #0
        sta st_nhrs
        lda st_mnt
        bne .chk_d
        lda st_rx
        sec
        sbc st_hx
        bpl .nha
        eor #$FF
        clc
        adc #1
.nha    cmp #19
        bcs .chk_d
        lda #1
        sta st_nhrs

.chk_d  ; Check doorways (16, 56, 96, 136): |(st_rx + 4) - DoorX[i]| <= 10
        lda #0
        sta st_ndoor
        ldx #0
.dl     lda st_rx
        clc
        adc #4
        sec
        sbc StDoorPos,x
        bpl .da
        eor #$FF
        clc
        adc #1
.da     cmp #11
        bcc .dhit
        inx
        cpx #4
        bne .dl
        jmp .mode
.dhit   inx
        stx st_ndoor

.mode   ; Compute banner mode:
        ;   0 = Town Name + Cash ("REDWATR $035")
        ;   1..4 = On foot at door ("UP: SALOON  " .. "UP: LIVERY  ")
        ;   5 = On foot near horse ("FIRE: MOUNT ")
        ;   6 = Mounted at door ("FIRE: HITCH ")
        lda st_mnt
        bne .m_mnt
        lda st_ndoor
        bne .m_set
        lda st_nhrs
        beq .m_zero
        lda #5
        bne .m_set
.m_mnt  lda st_ndoor
        beq .m_zero
        lda #6
        bne .m_set
.m_zero lda #0
.m_set  cmp st_bmode
        beq .same
        sta st_bmode
        lda st_bdirty
        ora #$01
        sta st_bdirty
.same   rts

StDoorPos .byte 16, 56, 96, 136

; ------------------------------------------------------------------ BuildStreetBan
ST_BSTR = ban_buf + 18

        SUBROUTINE
BuildStreetBan
        lda st_bdirty
        and #$FE
        sta st_bdirty
        lda #' 
        ldx #11
.clr    sta ST_BSTR,x
        dex
        bpl .clr

        lda st_bmode
        bne .static
        ; Mode 0: 7-char Town Name + " $XXX" cash!
        ldy #ST_TOWN_ID
        jsr StReadByte
        tax
        lda TwName7Lo,x
        sta mw
        lda TwName7Hi,x
        sta mw+1
        ldy #6
.tn     lda (mw),y
        sta ST_BSTR,y
        dey
        bpl .tn
        lda #'$
        sta ST_BSTR+8
        ; Convert 16-bit ST_CASH (0..630) to 3 ASCII digits at ST_BSTR+9..11!
        ldy #ST_CASH_LO
        jsr StReadByte
        sta r0
        ldy #ST_CASH_HI
        jsr StReadByte
        sta r1
        ldx #'0
.h100   lda r0
        sec
        sbc #100
        sta t0
        lda r1
        sbc #0
        bcc .d100
        sta r1
        lda t0
        sta r0
        inx
        bne .h100
.d100   stx ST_BSTR+9
        lda r0
        ldx #'0
.h10    cmp #10
        bcc .d10
        sec
        sbc #10
        inx
        bne .h10
.d10    stx ST_BSTR+10
        clc
        adc #'0
        sta ST_BSTR+11
        jmp .pack

.static ; Modes 1..6 -> 12-char static prompt
        tax
        dex
        lda StBanLo,x
        sta mw
        lda StBanHi,x
        sta mw+1
        ldy #11
.cp     lda (mw),y
        sta ST_BSTR,y
        dey
        bpl .cp

.pack   lda #<ST_BSTR
        sta tptr
        lda #>ST_BSTR
        sta tptr+1
        jmp PackBan48

StBanLo .byte <StB1,<StB2,<StB3,<StB4,<StB5,<StB6
StBanHi .byte >StB1,>StB2,>StB3,>StB4,>StB5,>StB6
StB1    .byte "UP: SALOON  "
StB2    .byte "UP: DEPOT   "
StB3    .byte "UP: SHERIFF "
StB4    .byte "UP: LIVERY  "
StB5    .byte "FIRE: MOUNT "
StB6    .byte "FIRE: HITCH "

; ================================================================== M3 Economy Engine
; Message return codes in A (stored into bg_msg by BldgWork):
;   1 = BOUGHT!   2 = NO CASH   3 = MAX/OWNED  4 = RESTED!
;   5 = JOB TAKEN 6 = JOB PAID! 7 = PAID FINE  8 = NEED RANK

; EconBuyHorse: exact match to model/game.py:buy_horse
        SUBROUTINE
EconBuyHorse
        ldy #ST_TOWN_ID
        jsr StReadByte
        tax
        lda TwFlags,x
        and #$04                ; has_livery?
        bne .has_liv
        lda #3                  ; no livery here
        rts
.has_liv
        lda gear
        and #$03                ; current horse tier (0..3)
        cmp #3
        bcc .not_max
        lda #3                  ; MAXED
        rts
.not_max
        clc
        adc #1                  ; nxt = horse + 1 (1..3)
        sta t0
        cmp #3
        bne .chk_cost
        ldy #ST_RANK
        jsr StReadByte
        cmp #2
        bcs .chk_cost
        lda #8                  ; NEED RANK 2 for Tier 3!
        rts
.chk_cost
        ldx t0
        lda TwHCostLo,x
        ldy TwHCostHi,x
        pha
        tya
        tax
        pla
        FAR_A SL_BASIN, BasinSubCash
        bcs .paid
        lda #2                  ; NO CASH
        rts
.paid   lda gear
        and #$FC
        ora t0
        sta gear
        ldx t0
        lda TwHorseStam,x
        sta stamina
        lda #1                  ; BOUGHT!
        rts

; EconBuyCanteen: exact match to model/game.py:buy_canteen
        SUBROUTINE
EconBuyCanteen
        lda gear
        lsr
        lsr
        lsr
        lsr
        and #$03
        cmp #3
        bcc .not_max
        lda #3                  ; MAXED
        rts
.not_max
        clc
        adc #1
        sta t0                  ; nxt (1..3)
        tax
        lda TwCCost,x
        ldx #0
        FAR_A SL_BASIN, BasinSubCash
        bcs .paid
        lda #2                  ; NO CASH
        rts
.paid   lda t0
        asl
        asl
        asl
        asl
        sta r0
        lda gear
        and #$0F
        ora r0
        sta gear
        ldx t0
        lda TwCantCap,x
        sta water
        lda #1                  ; BOUGHT!
        rts

; EconBuyTool: A = tool index (0=cutters, 1=splicer, 2=glasses, 3=heavy_iron)
        SUBROUTINE
EconBuyTool
        sta t0
        tax
        lda ToolBitMask,x
        sta r2
        ldy #ST_TOOLS
        jsr StReadByte
        and r2
        beq .not_own
        lda #3                  ; OWNED
        rts
.not_own
        ldx t0
        lda TwTCost,x
        ldx #0
        FAR_A SL_BASIN, BasinSubCash
        bcs .paid
        lda #2                  ; NO CASH
        rts
.paid   ldy #ST_TOOLS
        jsr StReadByte
        ora r2
        ldy #ST_TOOLS
        jsr StWriteByte
        lda #1                  ; BOUGHT!
        rts

ToolBitMask .byte $01, $02, $04, $08

; EconRestTown: rest in town until dawn, full stamina & full canteen!
        SUBROUTINE
EconRestTown
        lda gear
        and #$03
        tax
        lda TwHorseStam,x
        sta stamina
        lda gear
        lsr
        lsr
        lsr
        lsr
        and #$03
        tax
        lda TwCantCap,x
        sta water
        lda #0
        sta tick
        inc day
        FAR SL_WIRE, WireCheckRepairs
        lda gflags
        and #$7F                ; wake refreshed (not at campfire)
        sta gflags
        lda #4                  ; RESTED!
        rts

; EconTakeRail: A = destination rail town id (0..3).
; Exact match to model/game.py:take_rail! Out: C=1 ok, C=0 failed (A=msg).
        SUBROUTINE
EconTakeRail
        sta t0                  ; dest town id
        ldy #ST_TOWN_ID
        jsr StReadByte
        cmp t0
        bne .diff
        lda #3
        clc
        rts
.diff   tax
        lda TwFlags,x
        and #$01                ; current town has_rail?
        bne .chk_dst
        lda #3
        clc
        rts
.chk_dst
        ldx t0
        lda TwFlags,x
        and #$01                ; dest town has_rail?
        bne .pay
        lda #3
        clc
        rts
.pay    lda #RAIL_FARE
        ldx #0
        FAR_A SL_BASIN, BasinSubCash
        bcs .go
        lda #2                  ; NO CASH
        clc
        rts
.go     ldx t0
        lda TwX,x
        sta px
        lda TwY,x
        sta py
        txa
        ldy #ST_TOWN_ID
        jsr StWriteByte
        lda #36                 ; mounted on arrival at destination rail town!
        ldy #ST_STREET_X
        jsr StWriteByte
        lda gflags
        and #$7F
        sta gflags
        lda #2                  ; +2 ticks fast rail hop!
        FAR_A SL_BASIN, AdvanceTime
        ; Full water & stamina on rail arrival (matching model/game.py:287-288)
        lda gear
        and #$03
        tax
        lda TwHorseStam,x
        sta stamina
        lda gear
        lsr
        lsr
        lsr
        lsr
        and #$03
        tax
        lda TwCantCap,x
        sta water
        ; Chart destination sector (WireRailCheck runs in SL_BLDG on next VBLANK!)
        lda py
        asl
        asl
        asl
        asl
        ora px
        tax
        jsr StSetCharted
        sec
        rts

; EconDelivery: take or complete a Courier Delivery job (matching model/game.py)!
        SUBROUTINE
EconDelivery
        ldy #ST_TOWN_ID
        jsr StReadByte
        sta t0                  ; cur town (0..6)
        ldy #ST_JOB_DST
        jsr StReadByte
        cmp #$FF
        beq .take_new
        cmp t0
        beq .complete
        lda #3                  ; already have a job for another town!
        rts

.complete
        ldy #ST_JOB_PAY
        jsr StReadByte
        FAR_A SL_BASIN, BasinAddCash
        lda #16                 ; +16 XP (matching model/game.py:515)
        FAR_A SL_BASIN, BasinAddXP
        ; Increment rep_iron (low nibble of ST_REP, max 3)
        ldy #ST_REP
        jsr StReadByte
        pha
        and #$0F
        cmp #3
        bcs .rep_ok
        pla
        clc
        adc #1
        jmp .rep_st
.rep_ok pla
.rep_st ldy #ST_REP
        jsr StWriteByte
        lda #$FF
        ldy #ST_JOB_DST
        jsr StWriteByte
        lda #6                  ; JOB PAID!
        rts

.take_new
        ; Deterministic target town != cur_town: dst = (cur + 1 + ((day ^ seed) % 6)) % 7
        lda day
        eor seed
        and #$07
.m6     cmp #6
        bcc .m6ok
        sec
        sbc #6
        jmp .m6
.m6ok   clc
        adc #1
        adc t0
.m7     cmp #7
        bcc .m7ok
        sec
        sbc #7
        jmp .m7
.m7ok   sta r2                  ; dst town (0..6)
        ldy #ST_JOB_DST
        jsr StWriteByte
        ; Pay = 30 + manhattan_dist(cur, dst) * 4 (exact model/game.py:488!)
        ldx t0
        ldy r2
        lda TwX,x
        sec
        sbc TwX,y
        bpl .dxp
        eor #$FF
        clc
        adc #1
.dxp    sta r0
        lda TwY,x
        sec
        sbc TwY,y
        bpl .dyp
        eor #$FF
        clc
        adc #1
.dyp    clc
        adc r0
        asl
        asl
        clc
        adc #30
        ldy #ST_JOB_PAY
        jsr StWriteByte
        lda #5                  ; JOB TAKEN!
        rts

; EconPayFine: pay BOUNTY_FINE ($30) at Sheriff's Office if wanted at this town!
        SUBROUTINE
EconPayFine
        ldy #ST_TOWN_ID
        jsr StReadByte
        FAR_A SL_WIRE, WirePayTownFine
        rts

; EconOutlawRaid: commit an outlaw heist from the Saloon (+$45, +12 XP, rep_range+1,
; and triggers WireReportCrime(1) -> spreads ONLY over intact telegraph circuit!)
        SUBROUTINE
EconOutlawRaid
        lda #45
        FAR_A SL_BASIN, BasinAddCash
        lda #12
        FAR_A SL_BASIN, BasinAddXP
        ; rep_range = min(3, rep_range + 1)
        ldy #ST_REP
        jsr StReadByte
        sta r0
        lsr
        lsr
        lsr
        lsr
        cmp #3
        bcs .rr_ok
        clc
        adc #1
.rr_ok  asl
        asl
        asl
        asl
        sta r1
        lda r0
        and #$0F
        ora r1
        ldy #ST_REP
        jsr StWriteByte
        ; Report crime town id into sec_lm; SL_BLDG calls SL_WIRE:WireReportCrime (max 1 FAR deep!)
        ldy #ST_TOWN_ID
        jsr StReadByte
        sta sec_lm
        lda #13                 ; "RAID +$45! WIRE HOT!"
        rts
