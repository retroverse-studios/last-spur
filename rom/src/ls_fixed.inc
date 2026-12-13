; ls_fixed.inc: Last Spur's fixed slice ($F800-$FFFF, always mapped in).
;
; Page-packed with ZERO wasted ALIGN 256 padding:
;   $F800..$F8FF: Reset -> jmp Frame, Ban48Draw + Ban48DrawRam (inside page $F8!),
;                 plus lookup tables filling the rest of page $F8!
;   $F900..$F9FF: HiS scanline kernel (at $F900, zero padding!) + HiFlick + Frame!
;   $FA00..$FFFB: Work, Input, Ban48Prep, PackBan48, MapGridKern, DrawStr, FarCall, font.inc.

        org (SLICES - 1) * $800
        rorg $F800

Reset   sei
        cld
        ldx #$FF
        txs
        lda #0
.clr    sta 0,x
        dex
        bne .clr
        lda #$FF
        sta cur
        lda #0
        sta nextroom
        lda #SL_TITLE
        sta curslice
        jmp Frame

; --- Page $F8: Ban48Draw + Ban48DrawRam (guaranteed same page, 0 padding!) ---
        SUBROUTINE
Ban48Draw
        lda #4
        sta r1
.loop   sta WSYNC               ; Line A
        ldy r1                  ; 3
        lda.w ban_c0,y          ; 7
        sta GRP0                ; 10
        lda.w ban_c1,y          ; 14
        sta GRP1                ; 17
        lda.w ban_c2,y          ; 21
        sta GRP0                ; 24
        lda.w ban_c5,y          ; 28
        sta r0                  ; 31
        ldx.w ban_c4,y          ; 35
        lda.w ban_c3,y          ; 39
        ldy r0                  ; 42
        sta GRP1                ; 45
        stx GRP0                ; 48
        sty GRP1                ; 51
        sta GRP0                ; 54
        sta WSYNC               ; Line B
        ldy r1                  ; 3
        lda.w ban_c0,y          ; 7
        sta GRP0                ; 10
        lda.w ban_c1,y          ; 14
        sta GRP1                ; 17
        lda.w ban_c2,y          ; 21
        sta GRP0                ; 24
        lda.w ban_c5,y          ; 28
        sta r0                  ; 31
        ldx.w ban_c4,y          ; 35
        lda.w ban_c3,y          ; 39
        ldy r0                  ; 42
        sta GRP1                ; 45
        stx GRP0                ; 48
        sty GRP1                ; 51
        sta GRP0                ; 54
        dec r1                  ; 59
        bpl .loop               ; 62
        IF >.loop != >*
            ECHO "Ban48Draw crosses page!"
            ERR
        ENDIF
Ban48Off
        sta WSYNC               ; #11 cleanup
        lda #0
        sta VDELP0
        sta VDELP1
        sta GRP0
        sta GRP1
        sta NUSIZ0
        sta NUSIZ1
        rts

        SUBROUTINE
Ban48DrawRam
        lda #RAM_PIC
        sta $3E
        lda #4
        sta r1
.loop   sta WSYNC               ; Line A
        ldy r1                  ; 3
        lda MAP_B2_C0,y         ; 7
        sta GRP0                ; 10
        lda MAP_B2_C1,y         ; 14
        sta GRP1                ; 17
        lda MAP_B2_C2,y         ; 21
        sta GRP0                ; 24
        lda MAP_B2_C5,y         ; 28
        sta r0                  ; 31
        ldx MAP_B2_C4,y         ; 35
        lda MAP_B2_C3,y         ; 39
        ldy r0                  ; 42
        sta GRP1                ; 45
        stx GRP0                ; 48
        sty GRP1                ; 51
        sta GRP0                ; 54
        sta WSYNC               ; Line B
        ldy r1                  ; 3
        lda MAP_B2_C0,y         ; 7
        sta GRP0                ; 10
        lda MAP_B2_C1,y         ; 14
        sta GRP1                ; 17
        lda MAP_B2_C2,y         ; 21
        sta GRP0                ; 24
        lda MAP_B2_C5,y         ; 28
        sta r0                  ; 31
        ldx MAP_B2_C4,y         ; 35
        lda MAP_B2_C3,y         ; 39
        ldy r0                  ; 42
        sta GRP1                ; 45
        stx GRP0                ; 48
        sty GRP1                ; 51
        sta GRP0                ; 54
        dec r1                  ; 59
        bpl .loop               ; 62
        IF >.loop != >*
            ECHO "Ban48DrawRam crosses page!"
            ERR
        ENDIF
        jsr Ban48Off
        lda curslice
        sta $3F
        rts

; Fill remaining bytes of page $F8 with lookup tables (zero wasted alignment space!)
CellOff   .byte $00,$00,$00,$00, $10,$10,$10,$10, $20,$20, $30,$30,$30,$30, $40,$40
CellMask  .byte $C0,$30,$0C,$03, $03,$0C,$30,$C0, $30,$C0, $C0,$30,$0C,$03, $03,$0C
MapRowBg  .byte $0C,$0A,$0C,$0A, $34,$32,$34, $26,$24,$26,$24,$26, $22,$20,$22,$20
BitMask   .byte $80,$40,$20,$10,$08,$04,$02,$01
PlaceP0   .byte $40,$C0
PlaceP1   .byte $30,$B0

; --- Page $F9: HiS Scanline Kernel (starts right near $F900 -> 0 wasted padding!) ---
        IF (<*) > $90
        ALIGN 256
        ENDIF
HiScanStart
        sta WSYNC
HiS     HLINE COL0,COL2,COL4,COL6,COL8,COL10,0      ; 57
        lda #$80                ; 59
        sta HMP0                ; 62
        sta HMP1                ; 65
        lda #0                  ; 67
        sta HMBL                ; 70
        sta WSYNC
        sta HMOVE               ; 3
        lda COL1,y              ; 7
        sta GRP0                ; 10
        lda COL3,y              ; 14
        sta GRP1                ; 17
        ldx COL9,y              ; 21
        cpy cur                 ; 24
        php                     ; 27
        pla                     ; 31
        lda #$80                ; 33
        sta HMBL                ; 36
        lda COL5,y              ; 40
        sta GRP0                ; 43
        lda COL7,y              ; 47
        sta GRP1                ; 50
        stx GRP0                ; 53
        lda COL11,y             ; 57
        sta GRP1                ; 60
        lda #0                  ; 62
        sta HMP0                ; 65
        sta HMP1                ; 68
        dey                     ; 70
        sta HMOVE               ; 73
        bpl HiS                 ; 76
        IF >HiS != >*
            ECHO "HiS scanline loop crosses page!"
            ERR
        ENDIF
        jmp HiOff

HiFlick lda frame
        lsr
        bcs .odd
HiA     sta WSYNC
        HLINE COL0,COL2,COL4,COL6,COL8,COL10,0
        sta WSYNC
        HLINE COL0,COL2,COL4,COL6,COL8,COL10,0
        dey
        bpl HiA
        bmi HiEnd
.odd
HiB     sta WSYNC
        HLINE COL1,COL3,COL5,COL7,COL9,COL11,1
        sta WSYNC
        HLINE COL1,COL3,COL5,COL7,COL9,COL11,1
        dey
        bpl HiB
HiEnd   sta WSYNC
HiOff   lda #0
        sta GRP0
        sta GRP1
        sta ENABL
        sta HMCLR
        ldx #$FF
        txs
        lda #2
        sta VBLANK
        lda #HI_OS_TIM
        sta TIM64T
        lda #1
        jsr Work
        WAIT_TIMER
        jmp Frame

; ================================================================== Main Frame
Frame   lda #2
        sta WSYNC
        sta VBLANK
        sta VSYNC
        sta WSYNC
        sta WSYNC
        sta WSYNC
        lda #0
        sta VSYNC
        inc frame

        lda nextroom
        bmi .same_room
        sta room
        lda #$FF
        sta nextroom
        lda #0
        sta AUDV0
        sta AUDV1
        lda #ROOMTAB_SLICE
        sta $3F
        ldx room
        lda RoomType,x
        beq .clr_hi
        lda #1
        bne .set_clr
.clr_hi lda #CLEAR_UNITS+1
.set_clr
        sta clearing

.same_room
        lda #ROOMTAB_SLICE
        sta $3F
        ldx room
        lda RoomType,x
        beq FrameHires
        jmp FrameColor

; ------------------------------------------------------------------ MODE_HIRES Frame
FrameHires
        sta WSYNC
        lda #HI_VB_TIM
        sta TIM64T

        ldx room
        lda RoomCol,x
        sta COLUP0
        sta COLUP1
        lda #CURSOR_COL
        sta COLUPF
        lda #$10
        sta CTRLPF
        lda #6
        sta NUSIZ0
        sta NUSIZ1
        lda #0
        sta COLUBK
        sta VDELP0
        sta VDELP1
        sta REFP0
        sta REFP1

        ldx #0
        lda flicker
        beq .place
        lda frame
        and #1
        tax
.place  sta WSYNC
        lda PlaceP0,x
        sta HMP0
        lda PlaceP1,x
        sta HMP1
        jsr Return
        nop
        nop
        sta RESP0
        nop
        sta RESP1
        sta WSYNC
        sta HMOVE
        jsr ReadInput
        sta HMCLR
        lda #0                  ; cleared here so .place stays <= cycle 68 in BOTH Scanlines & Flicker!
        sta PF0
        sta PF1
        sta PF2

        lda #0
        jsr Work
        lda #RAM_PIC
        sta $3E
        WAIT_TIMER
        sta WSYNC
        lda clearing
        beq .on
        lda #2
.on     sta VBLANK

        ldy #79
        ldx #ENABL
        txs
        lda #RAM_PIC
        sta $3E
        lda flicker
        bne .flk
        jmp HiScanStart
.flk    jmp HiFlick

; ------------------------------------------------------------------ MODE_COLOR Frame (192 lines!)
FrameColor
        sta WSYNC
        lda #COL_VB_TIM
        sta TIM64T
        jsr ReadInput
        lda #0
        jsr Work
        WAIT_TIMER
        sta WSYNC
        lda #0
        sta VBLANK

        lda #ROOMTAB_SLICE
        sta $3F
        ldx room
        lda RoomKernHi,x
        pha
        lda RoomKernLo,x
        pha
        lda RoomSlice,x
        sta curslice
        sta $3F
        rts

ColorOverscan
        sta WSYNC
        lda #2
        sta VBLANK
        lda #0
        sta GRP0
        sta GRP1
        sta PF0
        sta PF1
        sta PF2
        sta ENAM0
        sta ENAM1
        sta ENABL
        sta VDELP0
        sta VDELP1
        sta COLUBK
        lda #COL_OS_TIM
        sta TIM64T
        lda #1
        jsr Work
        WAIT_TIMER
        jmp Frame

; ================================================================== Work & Input
        SUBROUTINE
Work    ldx clearing
        beq RoomWork
        dex
        stx clearing
        beq .init
        dex
        txa
        lsr
        ora #>$F400
        sta wp+1
        txa
        lsr
        lda #0
        ror
        sta wp
        lda #RAM_PIC
        sta $3E
        lda #0
        ldy #127
.c      sta (wp),y
        dey
        bpl .c
        lda curslice
        sta $3F
        rts
.init   lda #ROOMTAB_SLICE
        sta $3F
        ldx room
        lda RoomInitHi,x
        pha
        lda RoomInitLo,x
        pha
        lda RoomSlice,x
        sta curslice
        sta $3F
        rts

RoomWork
        tay
        lda #ROOMTAB_SLICE
        sta $3F
        ldx room
        lda RoomWorkHi,x
        pha
        lda RoomWorkLo,x
        pha
        lda RoomSlice,x
        sta curslice
        sta $3F
        tya
        rts

Return  rts

        SUBROUTINE
ReadInput
        lda SWCHA
        eor #$FF
        and #$F0
        tay
        lda joy
        eor #$FF
        sty joy
        and joy
        sta joyNew
        lda SWCHB
        and #$03
        eor #$03
        bit INPT4
        bmi .nf
        ora #$80
.nf     tay
        lda btn
        eor #$FF
        sty btn
        and btn
        sta btnNew
        rts

; ================================================================== 48-Pixel Banner Prep
        SUBROUTINE
Ban48Prep
        sta COLUP0
        sta COLUP1
        lda #0
        sta GRP0
        sta GRP1
        sta PF0
        sta PF1
        sta PF2
        sta REFP0
        sta REFP1
        lda #3
        sta NUSIZ0
        sta NUSIZ1
        lda #1
        sta VDELP0
        sta VDELP1
        lda #BAN_TX
        ldx #0
        jsr PosObject
        lda #BAN_TX+8
        ldx #1
        jsr PosObject
        sta WSYNC
        sta HMOVE
        sta WSYNC
        sta HMCLR
        rts

; PackBan48: trampoline to PackBan48Impl in SL_TEXT (keeps font.inc out of fixed slice!)
        SUBROUTINE
PackBan48
        lda #<PackBan48Impl
        sta fvec
        lda #>PackBan48Impl
        sta fvec+1
        ldy #SL_TEXT
        jmp FarCall

; ================================================================== Colour Map Helpers
        SUBROUTINE
MapClearGrid
        lda #RAM_PIC
        sta $3E
        lda #0
        ldx #160
.cl     dex
        sta $F400,x
        bne .cl
        lda curslice
        sta $3F
        rts

        SUBROUTINE
MapPlotCell
        sta t0
        lda CellOff,x
        lsr t0
        bcc .la
        clc
        adc #$50
.la     sty r0
        clc
        adc r0
        tay
        lda CellMask,x
        bit t0
        bvc .full
        and #$55
.full   sta r0
        lda #RAM_PIC
        sta $3E
        lda $F000,y
        ora r0
        sta $F400,y
        lda curslice
        sta $3F
        rts

        SUBROUTINE
BanCopyToRam
        lda #RAM_PIC
        sta $3E
        ldx #29
.cp     lda ban_buf,x
        sta MAP_BAN2+$400,x
        dex
        bpl .cp
        lda curslice
        sta $3F
        rts

        SUBROUTINE
MapGridKern
        lda #RAM_PIC
        sta $3E
        ldx #0
.row    sta WSYNC
        lda MapRowBg,x
        sta COLUBK
        ldy #0
        sty PF0
        sty PF1
        sty PF2
        sty GRP0
        cpx cury
        beq .is_c
        sty GRP1
        sty r1
        jmp .chk_p
.is_c   lda #$FF
        sta GRP1
        lda #$81
        sta r1
.chk_p  cpx py
        beq .is_p
        sty r0
        jmp .go_a
.is_p   lda #$3C
        sta r0
        ldy #$7E
.go_a   lda m_col_a
        sta COLUPF
        jsr MapLineA
        jsr MapLineA

        sty r0
        jsr MapLineB
        jsr MapLineB
        tya
        and #$3C
        sta r0
        jsr MapLineB

        sta WSYNC
        lda #$00
        cpx #3
        bne .l6_bg
        lda #$36
.l6_bg  sta COLUBK
        lda #0
        sta PF0
        sta PF1
        sta PF2
        sta GRP0
        cpx cury
        bne .l6_nc
        lda #$FF
.l6_nc  sta GRP1

        inx
        cpx #16
        bne .row

        lda curslice
        sta $3F
        rts

        SUBROUTINE
MapLineA
        sta WSYNC
        lda #0
        sta PF0
        lda r0
        sta GRP0
        lda r1
        sta GRP1
        lda MAP_LA_L1,x
        sta PF1
        lda MAP_LA_L2,x
        sta PF2
        lda MAP_LA_R0,x
        sta PF0
        lda MAP_LA_R1,x
        sta PF1
        lda MAP_LA_R2,x
        sta PF2
        rts

        SUBROUTINE
MapLineB
        sta WSYNC
        lda #0
        sta PF0
        lda m_col_b
        sta COLUPF
        lda r0
        sta GRP0
        lda MAP_LB_L1,x
        sta PF1
        lda MAP_LB_L2,x
        sta PF2
        lda MAP_LB_R0,x
        sta PF0
        lda MAP_LB_R1,x
        sta PF1
        lda MAP_LB_R2,x
        sta PF2
        rts

; ================================================================== 96x80 Text & PosObject
COL0    = $F000
COL1    = $F000+81
COL2    = $F000+162
COL3    = $F100
COL4    = $F100+81
COL5    = $F100+162
COL6    = $F200
COL7    = $F200+81
COL8    = $F200+162
COL9    = $F300
COL10   = $F300+81
COL11   = $F300+162
WOFF    = $400

ColWLo  .byte <(COL0+WOFF),<(COL1+WOFF),<(COL2+WOFF),<(COL3+WOFF),<(COL4+WOFF),<(COL5+WOFF)
        .byte <(COL6+WOFF),<(COL7+WOFF),<(COL8+WOFF),<(COL9+WOFF),<(COL10+WOFF),<(COL11+WOFF)
ColWHi  .byte >(COL0+WOFF),>(COL1+WOFF),>(COL2+WOFF),>(COL3+WOFF),>(COL4+WOFF),>(COL5+WOFF)
        .byte >(COL6+WOFF),>(COL7+WOFF),>(COL8+WOFF),>(COL9+WOFF),>(COL10+WOFF),>(COL11+WOFF)

        IF (<*) > $E8
        ALIGN 32
        ENDIF
        SUBROUTINE
PosObject
        sec
        sta WSYNC
.div    sbc #15
        bcs .div
        IF ((.div) / 256) != ((.div+4) / 256)
            ECHO "PosObject loop crosses page!"
            ERR
        ENDIF
        eor #7
        asl
        asl
        asl
        asl
        sta.wx HMP0,x
        sta RESP0,x
        sta WSYNC
        rts

; Put5Rows: writes 5 packed glyph rows (mb, r0, r1, r2, t0) + blank row to RAM_PIC
; at column tcol (even), top row trow. Called from SL_TEXT's DrawStr!
        SUBROUTINE
Put5Rows
        lda tcol
        lsr
        tax
        lda ColWLo,x
        sta wp
        lda ColWHi,x
        sta wp+1
        lda #79
        sec
        sbc trow
        tay
        lda #RAM_PIC
        sta $3E
        lda mb
        sta (wp),y
        dey
        lda r0
        sta (wp),y
        dey
        lda r1
        sta (wp),y
        dey
        lda r2
        sta (wp),y
        dey
        lda t0
        sta (wp),y
        dey
        lda #0
        sta (wp),y
        lda curslice
        sta $3F
        inc tcol
        inc tcol
        rts

; ================================================================== FarCall, Display & RAM_STATE
        SUBROUTINE
FarCall sta fsave
        lda curslice
        pha
        sty curslice
        sty $3F
        lda fsave
        jsr .j
        sta fsave
        pla
        sta curslice
        sta $3F
        lda fsave
        rts
.j      jmp (fvec)

; Tail-jump to another slice (0 stack bytes; callee returns to our caller)
        SUBROUTINE
FarJump sta fsave
        sty curslice
        sty $3F
        lda fsave
        jmp (fvec)

; PicWriteRow: writes 12 bytes from g_txtbuf[0..11] into RAM_PIC at screen row A (0=top..79=bot)
        SUBROUTINE
PicWriteRow
        sta r0
        lda #79
        sec
        sbc r0
        tay
        lda #RAM_PIC
        sta $3E
        ldx #11
.lp     lda ColWLo,x
        sta wp
        lda ColWHi,x
        sta wp+1
        lda g_txtbuf,x
        sta (wp),y
        dex
        bpl .lp
        lda curslice
        sta $3F
        rts

; PicXorByte: XORs A (mask) into RAM_PIC at col X (0..11), screen row r1 (0=top..79=bot)!
        SUBROUTINE
PicXorByte
        sta r0
        lda #79
        sec
        sbc r1
        tay
        lda ColWLo,x
        sta wp
        lda ColWHi,x
        sec
        sbc #4
        sta wp+1
        lda #RAM_PIC
        sta $3E
        lda (wp),y
        eor r0
        ldx wp+1
        inx
        inx
        inx
        inx
        stx wp+1
        sta (wp),y
        lda curslice
        sta $3F
        rts

        SUBROUTINE
SyncDisplay
        lda SWCHB
        and #$40
        cmp sw_prev
        beq .done
        sta sw_prev
        lda #0
        ldx sw_prev
        beq .set
        lda #1
.set    sta flicker
.done   rts

        SUBROUTINE
StClear lda #RAM_STATE
        sta $3E
        lda #0
        ldx #ST_CLEAR_END-1
.l      sta $F400,x
        dex
        bpl .l
        lda curslice
        sta $3F
        rts

        SUBROUTINE
StReadByte
        lda #RAM_STATE
        sta $3E
        lda $F000,y
        pha
        lda curslice
        sta $3F
        pla
        rts

        SUBROUTINE
StWriteByte
        pha
        lda #RAM_STATE
        sta $3E
        pla
        sta $F400,y
        pha
        lda curslice
        sta $3F
        pla
        rts

; SkReadBuf / SkWriteBuf: read/write byte Y (0..127) in RAM_STATE+$0100 SaveKey staging buffer!
        SUBROUTINE
SkReadBuf
        lda #RAM_STATE
        sta $3E
        lda $F100,y
        pha
        lda curslice
        sta $3F
        pla
        rts

        SUBROUTINE
SkWriteBuf
        pha
        lda #RAM_STATE
        sta $3E
        pla
        sta $F500,y
        pha
        lda curslice
        sta $3F
        pla
        rts

        SUBROUTINE
StBitIdx
        lda #RAM_STATE
        sta $3E
        txa
        lsr
        lsr
        lsr
        tay
        txa
        and #7
        tax
        lda BitMask,x
        rts

        SUBROUTINE
StCharted
        jsr StBitIdx
        and ST_CHARTED+$F000,y
        beq .no
        lda #1
.no     pha
        ldx curslice
        stx $3F
        pla
        rts

        SUBROUTINE
StSetCharted
        jsr StBitIdx
        ora ST_CHARTED+$F000,y
        sta ST_CHARTED+$F400,y
        lda curslice
        sta $3F
        rts

        SUBROUTINE
StKnownLm
        jsr StBitIdx
        and ST_KNOWN_LM+$F000,y
        beq .no
        lda #1
.no     pha
        ldx curslice
        stx $3F
        pla
        rts

        SUBROUTINE
StSetKnownLm
        jsr StBitIdx
        ora ST_KNOWN_LM+$F000,y
        sta ST_KNOWN_LM+$F400,y
        lda curslice
        sta $3F
        rts

        ECHO "ls_fixed slice:", [$FFFC - *]d, "bytes free"
        org (SLICES - 1) * $800 + $7FC
        rorg $FFFC
        .word Reset
        .word Reset
