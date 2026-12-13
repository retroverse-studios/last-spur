; bldg.inc: Room 5 — 96x80 Warm Ivory-Gold Town Building Interiors (SL_BLDG).
;
; Handles all 4 town buildings (0=Saloon, 1=Depot, 2=Sheriff, 3=Livery)
; across all 7 Iron Line towns, plus the Depot Rail Destination submenu!
; Calls SL_STREET_LOGIC for all economy mutations and SL_BLDG_TXT for 96x80 rendering.

        SUBROUTINE
BldgInit
        ldy #ST_BLDG_ID
        jsr StReadByte
        sta bg_bldg
        ldy #ST_TOWN_ID
        jsr StReadByte
        sta bg_town
        lda #0
        sta bg_sub
        sta bg_sel
        sta bg_step
        sta bg_msg
        sta bg_seek
        sta bg_tmp              ; selected tool index (0..3) in Livery
        jsr CalcBldgMax
        lda #$FF
        sta cur                 ; hide hardware ball cursor (text uses '>' cursor)
        rts

        SUBROUTINE
CalcBldgMax
        lda bg_sub
        beq .main
        cmp #1
        beq .rail
        ; bg_sub == 2: Wire Spur menu = WireTownSpanCount(bg_town) + 1 (BACK)
        lda bg_town
        FAR_A SL_WIRE, WireTownSpanCount
        clc
        adc #1
        sta bg_max
        rts
.rail   lda #5                  ; Rail picker: 4 rail towns + CANCEL
        sta bg_max
        rts
.main   ldx bg_bldg
        lda BldgMaxTab,x
        sta bg_max
        rts

BldgMaxTab .byte 5, 5, 3, 5     ; Saloon=5, Depot=5, Sheriff=3, Livery=5

; ------------------------------------------------------------------ BldgWork
        SUBROUTINE
BldgWork
        ; --- Rail travel: bg_seek=2 runs WireRailCheck, bg_seek=1 seeks LFSR -> Street ---
        ldx bg_seek
        beq .not_seek
        cpx #2
        bne .do_seek
        TIME_LEFT 40
        bcc .ret_w
        FAR SL_WIRE, WireRailCheck      ; A = ROOM_STREET or ROOM_SHOW (if bounty showdown!)
        sta bg_tmp+1
        lda #1
        sta bg_seek
        rts
.do_seek
        TIME_LEFT 40
        bcc .ret_w
        lda py
        asl
        asl
        asl
        asl
        ora px
        pha
        FAR_A SL_BASIN, GalSeekStep
        pla
        bcc .ret_w
        FAR_A SL_BASIN, DecodeSector
        lda #0
        sta bg_seek
        lda bg_tmp+1
        sta nextroom
.ret_w  rts

.not_seek
        cmp #0
        beq .is_vbl
        jmp .draw               ; Overscan -> draw text half-lines!
.is_vbl jsr SyncDisplay

        ; RESET -> Western Title
        lda btnNew
        and #$01
        beq .chk_sel
        lda #ROOM_TITLE
        sta nextroom
        rts

.chk_sel
        ; SELECT -> back out of submenu or leave building to Town Street!
        lda btnNew
        and #$02
        beq .chk_up
        lda bg_sub
        beq .exit_st
        lda #0
        sta bg_sub
        sta bg_sel
        sta bg_step
        jsr CalcBldgMax
        jmp .draw
.exit_st
        lda #ROOM_STREET
        sta nextroom
        rts

.chk_up lda joyNew
        and #$10                ; UP
        beq .chk_dn
        lda bg_sel
        beq .up_w
        dec bg_sel
        jmp .up_ok
.up_w   ldx bg_max
        dex
        stx bg_sel
.up_ok  lda #0
        sta bg_step
        jmp .draw

.chk_dn lda joyNew
        and #$20                ; DOWN
        beq .chk_lr
        inc bg_sel
        lda bg_sel
        cmp bg_max
        bcc .dn_ok
        lda #0
        sta bg_sel
.dn_ok  lda #0
        sta bg_step
        jmp .draw

.chk_lr ; LEFT/RIGHT on Livery row 2 cycles Tool (0..3), OR Saloon row 3 cycles Talk Card (0..2)!
        lda bg_sub
        bne .chk_fire
        lda bg_bldg
        beq .lr_sal
        cmp #3                  ; Livery?
        bne .chk_fire
        lda bg_sel
        cmp #2                  ; Tools row?
        bne .chk_fire
        lda #$03                ; wrap mod 4
        bne .lr_go
.lr_sal lda bg_sel
        cmp #3                  ; Talk/Contracts row?
        bne .chk_fire
        lda #$02                ; wrap 0..2
.lr_go  sta r2
        lda joyNew
        and #$80                ; RIGHT
        beq .chk_l
        inc bg_tmp
        lda bg_tmp
        cmp r2
        bcc .lr_red
        beq .lr_red
        lda #0
        sta bg_tmp
.lr_red lda #0
        sta bg_step
        rts
.chk_l  lda joyNew
        and #$40                ; LEFT
        beq .chk_fire
        dec bg_tmp
        bpl .lr_red
        lda r2
        sta bg_tmp
        jmp .lr_red

.chk_fire
        lda btnNew
        and #$80                ; FIRE -> execute selected action!
        bne .do_act
        jmp .draw

.do_act lda bg_sub
        beq .act_main
        cmp #1
        beq .act_rail
        jmp .act_wire
.act_main
        lda bg_bldg
        bne .am_1
        jmp .act_saloon
.am_1   cmp #1
        bne .am_2
        jmp .act_depot
.am_2   cmp #2
        bne .am_3
        jmp .act_sheriff
.am_3   jmp .act_livery

; --- Wire Spur Cut/Mend Submenu (bg_sub == 2) ---
.act_wire
        lda bg_sel
        clc
        adc #1
        cmp bg_max              ; last item = BACK?
        bne .wire_tog
        lda #0
        sta bg_sub
        sta bg_sel
        sta bg_step
        jsr CalcBldgMax
        jmp .draw
.wire_tog
        ldx bg_town
        lda bg_sel
        FAR_A SL_WIRE, WireGetNthSpan   ; A = span_id (0..7)
        FAR_A SL_WIRE, WireToggleSpan   ; Cut or Mend -> A = bg_msg!
        jmp .msg_done

; --- Rail Destination Picker (bg_sub == 1) ---
.act_rail
        lda bg_sel
        cmp #4                  ; CANCEL?
        bne .rail_go
        lda #0
        sta bg_sub
        sta bg_sel
        sta bg_step
        jmp CalcBldgMax
.rail_go
        FAR_A SL_STREET_LOGIC, EconTakeRail
        bcs .rail_ok
        jmp .msg_done
.rail_ok
        lda #2                  ; 2 = run WireRailCheck next VBLANK, then seek LFSR -> Street!
        sta bg_seek
        rts

; --- Building 0: SALOON (0=Delivery, 1=Rest, 2=Outlaw Heist, 3=Talk/Contracts, 4=Leave) ---
.act_saloon
        lda bg_sel
        bne .as_1
        jmp .do_deliv
.as_1   cmp #1
        bne .as_2
        jmp .do_rest
.as_2   cmp #2
        beq .do_raid
        cmp #3
        beq .do_talk
        jmp .exit_st
.do_talk
        lda bg_tmp              ; 0=Marshal Duel, 1=Saloon Rumor, 2=Range Smuggler
        cmp #3
        bcc .tk_ok
        lda #0
.tk_ok  ldy #ST_CARD_ID
        jsr StWriteByte
        lda #ROOM_BLDG
        ldy #ST_CARD_RET
        jsr StWriteByte
        lda bg_town
        ldy #ST_CARD_PAR
        jsr StWriteByte
        lda #ROOM_CARD
        sta nextroom
        rts
.do_raid
        FAR SL_STREET_LOGIC, EconOutlawRaid
        pha
        lda #1
        FAR_A SL_WIRE, WireReportCrime  ; max 1 FAR deep -> stack >= $F3!
        pla
        jmp .msg_done

; --- Building 1: TELEGRAPH DEPOT (0=Rail, 1=Delivery, 2=Wire Spurs, 3=Ghost Dispatch, 4=Leave) ---
.act_depot
        lda bg_sel
        beq .open_rail
        cmp #1
        beq .do_deliv
        cmp #2
        beq .open_wire
        cmp #3
        beq .do_story
        jmp .exit_st
.do_story
        FAR SL_STORY, StoryTryBldg
        beq .st_launched
        jmp .msg_done
.st_launched
        rts
.open_wire
        lda #2
        sta bg_sub
        lda #0
        sta bg_sel
        sta bg_msg
        sta bg_step
        jmp CalcBldgMax
.open_rail
        ; Only towns 0..3 have rail tracks!
        lda bg_town
        cmp #4
        bcc .rail_menu
        lda #3                  ; no rail tracks here
        jmp .msg_done
.rail_menu
        lda #1
        sta bg_sub
        lda #0
        sta bg_sel
        sta bg_msg
        sta bg_step
        jmp CalcBldgMax

; --- Building 2: SHERIFF (0=Delivery/Patrol, 1=Pay Fine, 2=Leave) ---
.act_sheriff
        lda bg_sel
        beq .do_deliv
        cmp #1
        beq .do_fine
        jmp .exit_st

.do_deliv
        FAR SL_STREET_LOGIC, EconDelivery
        jmp .msg_done
.do_rest
        FAR SL_STREET_LOGIC, EconRestTown
        jmp .msg_done
.do_fine
        lda bg_town
        FAR_A SL_WIRE, WirePayTownFine
        jmp .msg_done

; --- Building 3: LIVERY & STORE (0=Horse, 1=Canteen, 2=Tool, 3=Rest, 4=Leave) ---
.act_livery
        lda bg_sel
        beq .buy_h
        cmp #1
        beq .buy_c
        cmp #2
        beq .buy_t
        cmp #3
        beq .do_rest
        jmp .exit_st
.buy_h  FAR SL_STREET_LOGIC, EconBuyHorse
        jmp .msg_done
.buy_c  FAR SL_STREET_LOGIC, EconBuyCanteen
        jmp .msg_done
.buy_t  lda bg_tmp
        FAR_A SL_STREET_LOGIC, EconBuyTool
.msg_done
        sta bg_msg
        lda #0
        sta bg_step
        rts

; --- Incremental 96x80 screen drawer (18 half-lines: 0..17, runs cleanly in VBLANK!) ---
.draw   lda bg_step
        cmp #18
        bcs .done
        TIME_LEFT 54
        bcc .done
        lda bg_step
        inc bg_step
        FAR_A SL_BLDG_TXT, TxtDrawBldg
.done   rts
