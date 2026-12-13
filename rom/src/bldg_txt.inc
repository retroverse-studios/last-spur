; bldg_txt.inc: 96x80 Warm-Parchment Building Interior Text Renderer (SL_BLDG_TXT).
;
; Renders 9 text rows (18 half-lines: A = 0..17) for Room 5 (Saloon, Depot,
; Depot Rail Picker, Sheriff, Livery). Calls SL_TEXT:TxtFlush (no font duplication!).

        EMIT_TOWN_NAMES_FULL

        MAC PSTR
        lda #<{1}
        ldx #>{1}
        jsr BtStrAX
        ENDM

        MAC PSTR_FL
        lda #<{1}
        ldx #>{1}
        jsr BtStrAX
        jmp BtFlDone
        ENDM

        SUBROUTINE
BtBegin sta g_tstart
        lda #0
        sta g_tlen
        lda #' 
        ldx #11
.c      sta g_txtbuf,x
        dex
        bpl .c
        rts

        SUBROUTINE
BtCh    sta mb
        lda g_tlen
        inc g_tlen
        sec
        sbc g_tstart
        bcc .sk
        cmp #12
        bcs .sk
        stx t0
        tax
        lda mb
        sta g_txtbuf,x
        ldx t0
.sk     rts

        SUBROUTINE
BtStrAX sta mw
        stx mw+1
BtStr   ldy #0
.l      lda (mw),y
        beq .d
        sta mb
        lda g_tlen
        inc g_tlen
        sec
        sbc g_tstart
        bcc .nx
        cmp #12
        bcs .nx
        tax
        lda mb
        sta g_txtbuf,x
.nx     iny
        bne .l
.d      rts

        SUBROUTINE
BtTab   sta g_tlen
        rts

; BtDec2: prints 2-digit decimal (00..99) from A
        SUBROUTINE
BtDec2  ldx #'0
.t      cmp #10
        bcc .o
        sec
        sbc #10
        inx
        bne .t
.o      pha
        txa
        jsr BtCh
        pla
        clc
        adc #'0
        jmp BtCh

; BtDec3: prints 3-digit decimal (000..999) from (r0=lo, r1=hi)
        SUBROUTINE
BtDec3  ldx #'0
.h      lda r0
        sec
        sbc #100
        sta t0
        lda r1
        sbc #0
        bcc .hd
        sta r1
        lda t0
        sta r0
        inx
        bne .h
.hd     txa
        jsr BtCh
        lda r0
        jmp BtDec2

        SUBROUTINE
BtCursor
        cmp bg_sel
        bne .sp
        lda #'>
        jsr BtCh
        lda #' 
        jmp BtCh
.sp     lda #' 
        jsr BtCh
        lda #' 
        jmp BtCh

        SUBROUTINE
BtFlush FAR_A SL_TEXT, TxtFlush
        rts

; ------------------------------------------------------------------ TxtDrawBldg
; Entry: A = half-line index (0..17 -> row 0..8, left/right half)
        SUBROUTINE
TxtDrawBldg
        pha
        and #1
        beq .lf
        lda #12
.lf     jsr BtBegin
        pla
        lsr
        tax
        lda BgRowY,x
        pha                     ; push screen Y row
        txa
        bne .chk1
        ; --- Row 0: "<TOWN> <BUILDING>" ---
        ldx bg_town
        lda BtFullLo,x
        ldy BtFullHi,x
        sty mw+1
        sta mw
        jsr BtStr
        lda #' 
        jsr BtCh
        ldx bg_bldg
        lda bg_sub
        beq .r0_b
        cmp #1
        beq .r0_rl
        ldx #5                  ; "WIRE" header when in Wire Spur menu!
        bne .r0_b
.r0_rl  ldx #4                  ; "RAIL" header when in Rail picker!
.r0_b   lda BNameLo,x
        ldy BNameHi,x
        sty mw+1
        sta mw
        jsr BtStr
        jmp BtFlDone

.chk1   cmp #1
        bne .chk7
        ; --- Row 1: "$XXX DXX WXX/XX SXX" ---
        lda #'$
        jsr BtCh
        ldy #ST_CASH_LO
        jsr StReadByte
        sta r0
        ldy #ST_CASH_HI
        jsr StReadByte
        sta r1
        jsr BtDec3
        lda #' 
        jsr BtCh
        lda #'D
        jsr BtCh
        lda day
        jsr BtDec2
        lda #' 
        jsr BtCh
        lda #'W
        jsr BtCh
        lda water
        jsr BtDec2
        lda #'/
        jsr BtCh
        lda gear
        lsr
        lsr
        lsr
        lsr
        and #3
        tax
        lda BtCantCap,x
        jsr BtDec2
        lda #' 
        jsr BtCh
        lda #'S
        jsr BtCh
        lda stamina
        jsr BtDec2
        jmp BtFlDone

.chk7   cmp #7
        bne .chk8
        ; --- Row 7: Status feedback line (bg_msg 0..13), OR Saloon Rank/XP when bg_msg==0! ---
        lda bg_msg
        bne .has_m
        lda bg_bldg
        bne .has_m
        ; Saloon default Row 7: "RANK: <NAME>  XP:XXX"
        PSTR StrRank
        ldy #ST_RANK
        jsr StReadByte
        tax
        lda RankLo,x
        ldy RankHi,x
        sty mw+1
        sta mw
        jsr BtStr
        lda #16
        jsr BtTab
        PSTR StrXP
        ldy #ST_XP
        jsr StReadByte
        sta r0
        lda #0
        sta r1
        jsr BtDec3
        jmp BtFlDone
.has_m  pla                     ; discard pushed ST_ROW (TxtDrawBldgMsg flushes ST_ROW!)
        lda bg_msg
        FAR_A SL_TEXT, TxtDrawBldgMsg
        rts

.chk8   cmp #8
        bne .body
        ; --- Row 8: Bottom controls bar ---
        lda #<StrCtlStd
        ldx #>StrCtlStd
        ldy bg_bldg
        cpy #3
        bne .c_go
        lda #<StrCtlLiv
        ldx #>StrCtlLiv
.c_go   jsr BtStrAX
        jmp BtFlDone

.body   ; --- Rows 2..6 (item index = row - 2 -> 0..4) ---
        sec
        sbc #2
        sta bg_tmp+1            ; item index (0..4)
        lda bg_sub
        beq .main_b
        cmp #1
        bne .go_wire
        jmp .draw_rail
.go_wire
        jmp .draw_wire
.main_b lda bg_bldg
        bne .not_sal
        jmp .draw_saloon
.not_sal
        cmp #1
        bne .not_dep
        jmp .draw_depot
.not_dep
        cmp #2
        bne .not_shr
        jmp .draw_sheriff
.not_shr
        jmp .draw_livery

; ---- Rail Destination Picker (bg_sub == 1, items 0..4) ----
.draw_rail
        lda bg_tmp+1
        jsr BtCursor
        lda bg_tmp+1
        cmp #4
        bne .rl_tw
        PSTR_FL StrCancel
.rl_tw  tax
        lda BtFullLo,x
        ldy BtFullHi,x
        sty mw+1
        sta mw
        jsr BtStr
        lda #18
        jsr BtTab
        lda bg_tmp+1
        cmp bg_town
        bne .rl_p
        PSTR_FL StrHere
.rl_p   PSTR_FL StrFare15

; ---- Wire Spur Cut/Mend Menu (bg_sub == 2, items 0..bg_max-1) ----
.draw_wire
        lda bg_tmp+1
        cmp bg_max
        bcc .wr_ok
        jmp BtFlDone            ; blank unused lower rows
.wr_ok  jsr BtCursor
        lda bg_tmp+1
        clc
        adc #1
        cmp bg_max
        bne .wr_sp
        PSTR_FL StrCancel
.wr_sp  ldx bg_town
        lda bg_tmp+1
        FAR_A SL_WIRE, WireGetNthSpan   ; X = other_town, C = 1 live / 0 cut
        php                     ; save Carry (live/cut)
        lda BtFullLo,x
        ldy BtFullHi,x
        sty mw+1
        sta mw
        jsr BtStr
        lda #19
        jsr BtTab
        plp
        bcs .wr_lv
        PSTR_FL StrCut
.wr_lv  PSTR_FL StrLive

; ---- Building 0: SALOON (5 items: Delivery, Rest, Heist, Talk <L/R>, Leave) ----
.draw_saloon
        lda bg_tmp+1
        jsr BtCursor
        lda bg_tmp+1
        bne .sal_1
        jsr BtDrawDelivLine
        jmp BtFlDone
.sal_1  cmp #1
        bne .sal_2
        PSTR_FL StrRestDawn
.sal_2  cmp #2
        bne .sal_3
        PSTR_FL StrRaid
.sal_3  cmp #3
        bne .sal_4
        ldx bg_tmp
        cpx #3
        bcc .tk_ok
        ldx #0
.tk_ok  lda TalkLo,x
        ldy TalkHi,x
        sty mw+1
        sta mw
        jsr BtStr
        jmp BtFlDone
.sal_4  PSTR_FL StrLeave

; ---- Building 1: TELEGRAPH DEPOT (5 items: Rail, Delivery, Wire Spurs, Story, Leave) ----
.draw_depot
        lda bg_tmp+1
        jsr BtCursor
        lda bg_tmp+1
        bne .dep_1
        ldx bg_town
        lda BtFlags,x
        and #$01
        beq .no_rl
        PSTR_FL StrRailTkt
.no_rl  PSTR_FL StrNoRail
.dep_1  cmp #1
        bne .dep_2
        jsr BtDrawDelivLine
        jmp BtFlDone
.dep_2  cmp #2
        bne .dep_3
        PSTR_FL StrWireMenu
.dep_3  cmp #3
        bne .dep_4
        PSTR_FL StrStoryDep
.dep_4  PSTR_FL StrLeave

; ---- Building 2: SHERIFF ----
.draw_sheriff
        lda bg_tmp+1
        cmp #3
        bcc .sh_m
        beq .sh_r3
        ; Row 6: "REP I:X R:X   WIT:X"
        PSTR StrRep
        ldy #ST_REP
        jsr StReadByte
        pha
        and #$0F
        clc
        adc #'0
        jsr BtCh
        PSTR StrRng
        pla
        lsr
        lsr
        lsr
        lsr
        clc
        adc #'0
        jsr BtCh
        PSTR StrWit
        ldy #ST_WIT_CNT
        jsr StReadByte
        clc
        adc #'0
        jsr BtCh
        jmp BtFlDone
.sh_r3  ; Row 5: "TWN:X WIRE:X RNG:X"
        PSTR StrTwnH
        lda bg_town
        clc
        adc #ST_TOWN_HEAT
        tay
        jsr StReadByte
        clc
        adc #'0
        jsr BtCh
        PSTR StrWireH
        ldy #ST_HEAT
        jsr StReadByte
        pha
        and #$0F
        clc
        adc #'0
        jsr BtCh
        PSTR StrRng
        pla
        lsr
        lsr
        lsr
        lsr
        clc
        adc #'0
        jsr BtCh
        jmp BtFlDone
.sh_m   jsr BtCursor
        lda bg_tmp+1
        bne .sh_1
        jsr BtDrawDelivLine
        jmp BtFlDone
.sh_1   cmp #1
        bne .sh_2
        PSTR_FL StrPayFine
.sh_2   PSTR_FL StrLeave

; ---- Building 3: LIVERY & GENERAL STORE ----
.draw_livery
        lda bg_tmp+1
        jsr BtCursor
        lda bg_tmp+1
        bne .liv_1
        ; Item 0: HORSE T<nxt> $<cost> / MAX / NONE
        PSTR StrHorse
        ldx bg_town
        lda BtFlags,x
        and #$04
        bne .liv_hl
        PSTR_FL StrNone
.liv_hl lda gear
        and #3
        cmp #3
        bcc .liv_hn
        PSTR_FL StrMax
.liv_hn clc
        adc #1
        pha
        clc
        adc #'0
        jsr BtCh
        lda #16
        jsr BtTab
        lda #'$
        jsr BtCh
        pla
        tax
        lda BtHCostLo,x
        sta r0
        lda BtHCostHi,x
        sta r1
        jsr BtDec3
        jmp BtFlDone

.liv_1  cmp #1
        bne .liv_2
        ; Item 1: CANTEEN T<nxt> $<cost> / MAX
        PSTR StrCantn
        lda gear
        lsr
        lsr
        lsr
        lsr
        and #3
        cmp #3
        bcc .liv_cn
        PSTR_FL StrMax
.liv_cn clc
        adc #1
        pha
        clc
        adc #'0
        jsr BtCh
        lda #16
        jsr BtTab
        lda #'$
        jsr BtCh
        pla
        tax
        lda BtCCost,x
        sta r0
        lda #0
        sta r1
        jsr BtDec3
        jmp BtFlDone

.liv_2  cmp #2
        bne .liv_3
        ; Item 2: Tool selector <L/R> ("CUTTERS <L/R>  $040" / OWNED)
        ldx bg_tmp
        lda ToolNmLo,x
        ldy ToolNmHi,x
        sty mw+1
        sta mw
        jsr BtStr
        lda #16
        jsr BtTab
        ldx bg_tmp
        lda BtToolMask,x
        sta r2
        ldy #ST_TOOLS
        jsr StReadByte
        and r2
        beq .t_buy
        PSTR_FL StrOwned
.t_buy  lda #'$
        jsr BtCh
        ldx bg_tmp
        lda BtTCost,x
        sta r0
        lda #0
        sta r1
        jsr BtDec3
        jmp BtFlDone

.liv_3  cmp #3
        bne .liv_4
        PSTR_FL StrRestDawn
.liv_4  PSTR_FL StrLeave

BtFlDone
        pla
        jmp BtFlush

; Shared helper: formats Courier Delivery item line based on ST_JOB_DST!
        SUBROUTINE
BtDrawDelivLine
        ldy #ST_JOB_DST
        jsr StReadByte
        cmp #$FF
        beq .take
        cmp bg_town
        beq .turnin
        pha
        PSTR StrJobTo
        pla
        tax
        lda BtFullLo,x
        ldy BtFullHi,x
        sty mw+1
        sta mw
        jmp BtStr
.take   lda #<StrTakeJob
        ldx #>StrTakeJob
        jmp BtStrAX
.turnin PSTR StrTurnIn
        ldy #ST_JOB_PAY
        jsr StReadByte
        jmp BtDec2

; ------------------------------------------------------------------ Tables & Strings
BgRowY      .byte 4, 12, 22, 30, 38, 46, 54, ST_ROW, KN_ROW
BtCantCap   .byte 4, 7, 11, 16
BtHCostLo   .byte 0, 60, 140, 4         ; $0104 = 260
BtHCostHi   .byte 0, 0, 0, 1
BtCCost     .byte 0, 35, 85, 160
BtTCost     .byte 40, 55, 65, 110
BtToolMask  .byte $01, $02, $04, $08

BNameLo     .byte <BN0,<BN1,<BN2,<BN3,<BN4,<BN5
BNameHi     .byte >BN0,>BN1,>BN2,>BN3,>BN4,>BN5
BN0         .byte "SALOON",0
BN1         .byte "DEPOT",0
BN2         .byte "SHERIFF",0
BN3         .byte "LIVERY",0
BN4         .byte "RAIL",0
BN5         .byte "WIRE",0

RankLo      .byte <Rk0,<Rk1,<Rk2,<Rk3,<Rk4
RankHi      .byte >Rk0,>Rk1,>Rk2,>Rk3,>Rk4
Rk0         .byte "DRIFTER",0
Rk1         .byte "HAND",0
Rk2         .byte "GUN",0
Rk3         .byte "NAME",0
Rk4         .byte "LEGEND",0

ToolNmLo    .byte <Tl0,<Tl1,<Tl2,<Tl3
ToolNmHi    .byte >Tl0,>Tl1,>Tl2,>Tl3
Tl0         .byte "CUTTERS <L/R>",0
Tl1         .byte "SPLICER <L/R>",0
Tl2         .byte "GLASSES <L/R>",0
Tl3         .byte "H.IRON  <L/R>",0

StrCtlStd   .byte "UP/DN:SEL FIRE:OK SEL:ST",0
StrCtlLiv   .byte "FIRE:BUY L/R:TOOL SEL:ST",0
StrTakeJob  .byte "TAKE COURIER DELIVERY",0
StrTurnIn   .byte "COMPLETE JOB  +$",0
StrJobTo    .byte "JOB: ",0
StrRestDawn .byte "REST UNTIL DAWN (FREE)",0
StrLeave    .byte "BACK TO STREET",0
StrCancel   .byte "CANCEL",0
StrHere     .byte "(HERE)",0
StrFare15   .byte "$15",0
StrRailTkt  .byte "BUY RAIL TICKET   $15",0
StrNoRail   .byte "NO RAIL LINE HERE",0
StrPayFine  .byte "PAY WIRE FINE     $30",0
StrHorse    .byte "HORSE   T",0
StrCantn    .byte "CANTEEN T",0
StrMax      .byte "MAX",0
StrNone     .byte "NONE",0
StrOwned    .byte "OWNED",0
StrRank     .byte "RANK: ",0
StrXP       .byte "XP:",0
StrStoryDep .byte "GHOST DISPATCH (STORY)",0
StrTwnH     .byte "TWN:",0
StrWireH    .byte " WIRE:",0
StrRep      .byte "REP I:",0
StrRng      .byte " R:",0
StrWit      .byte "  WIT:",0
StrRaid     .byte "OUTLAW HEIST +$45 HOT",0
StrWireMenu .byte "WIRE SPURS (CUT/MEND)",0
StrTo       .byte "TO ",0
StrLive     .byte "LIVE",0
StrCut      .byte "CUT",0
TalkLo      .byte <Tk0,<Tk1,<Tk2
TalkHi      .byte >Tk0,>Tk1,>Tk2
Tk0         .byte "TALK: MARSHAL <L/R>",0
Tk1         .byte "TALK: RUMOR   <L/R>",0
Tk2         .byte "TALK: OUTLAW  <L/R>",0
