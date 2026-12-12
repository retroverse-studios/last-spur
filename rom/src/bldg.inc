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
        lda #5                  ; Rail picker: 4 rail towns + CANCEL
        sta bg_max
        rts
.main   ldx bg_bldg
        lda BldgMaxTab,x
        sta bg_max
        rts

BldgMaxTab .byte 3, 3, 3, 5     ; Saloon=3, Depot=3, Sheriff=3, Livery=5

; ------------------------------------------------------------------ BldgWork
        SUBROUTINE
BldgWork
        ; --- Rail travel LFSR seek before arriving on destination Town Street ---
        ldx bg_seek
        beq .not_seek
        TIME_LEFT 26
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
        lda #ROOM_STREET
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

.chk_lr ; LEFT/RIGHT on Livery row 2 cycles which Tool (0..3) to buy!
        lda bg_sub
        bne .chk_fire
        lda bg_bldg
        cmp #3                  ; Livery?
        bne .chk_fire
        lda bg_sel
        cmp #2                  ; Tools row?
        bne .chk_fire
        lda joyNew
        and #$80                ; RIGHT
        beq .chk_l
        lda bg_tmp
        clc
        adc #1
        and #$03
        sta bg_tmp
        lda #0
        sta bg_step
        jmp .draw
.chk_l  lda joyNew
        and #$40                ; LEFT
        beq .chk_fire
        lda bg_tmp
        sec
        sbc #1
        and #$03
        sta bg_tmp
        lda #0
        sta bg_step
        jmp .draw

.chk_fire
        lda btnNew
        and #$80                ; FIRE -> execute selected action!
        bne .do_act
        jmp .draw

.do_act lda bg_sub
        bne .act_rail
        lda bg_bldg
        beq .act_saloon
        cmp #1
        beq .act_depot
        cmp #2
        beq .act_sheriff
        jmp .act_livery

; --- Rail Destination Picker (bg_sub == 1) ---
.act_rail
        lda bg_sel
        cmp #4                  ; CANCEL?
        bne .rail_go
        lda #0
        sta bg_sub
        sta bg_sel
        sta bg_step
        jsr CalcBldgMax
        jmp .draw
.rail_go
        FAR_A SL_STREET_LOGIC, EconTakeRail
        bcs .rail_ok
        sta bg_msg
        lda #0
        sta bg_step
        jmp .draw
.rail_ok
        lda #1
        sta bg_seek             ; incrementally seek LFSR -> ROOM_STREET at destination!
        rts

; --- Building 0: SALOON (0=Delivery, 1=Rest, 2=Leave) ---
.act_saloon
        lda bg_sel
        beq .do_deliv
        cmp #1
        beq .do_rest
        jmp .exit_st

; --- Building 1: TELEGRAPH DEPOT (0=Rail, 1=Delivery, 2=Leave) ---
.act_depot
        lda bg_sel
        beq .open_rail
        cmp #1
        beq .do_deliv
        jmp .exit_st
.open_rail
        ; Only towns 0..3 have rail tracks!
        lda bg_town
        cmp #4
        bcc .rail_menu
        lda #3                  ; no rail tracks here
        sta bg_msg
        lda #0
        sta bg_step
        jmp .draw
.rail_menu
        lda #1
        sta bg_sub
        lda #0
        sta bg_sel
        sta bg_msg
        sta bg_step
        jsr CalcBldgMax
        jmp .draw

; --- Building 2: SHERIFF (0=Delivery/Patrol, 1=Pay Fine, 2=Leave) ---
.act_sheriff
        lda bg_sel
        beq .do_deliv
        cmp #1
        beq .do_fine
        jmp .exit_st

.do_deliv
        FAR SL_STREET_LOGIC, EconDelivery
        sta bg_msg
        lda #0
        sta bg_step
        jmp .draw
.do_rest
        FAR SL_STREET_LOGIC, EconRestTown
        sta bg_msg
        lda #0
        sta bg_step
        jmp .draw
.do_fine
        FAR SL_STREET_LOGIC, EconPayFine
        sta bg_msg
        lda #0
        sta bg_step
        jmp .draw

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
        sta bg_msg
        lda #0
        sta bg_step
        jmp .draw
.buy_c  FAR SL_STREET_LOGIC, EconBuyCanteen
        sta bg_msg
        lda #0
        sta bg_step
        jmp .draw
.buy_t  lda bg_tmp
        FAR_A SL_STREET_LOGIC, EconBuyTool
        sta bg_msg
        lda #0
        sta bg_step
        jmp .draw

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
