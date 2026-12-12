; map_kern.inc: Room 2 — Full-Colour 192-Line Territory Map Kernel & Trampolines (SL_MAP).
;
; Exact 192 WSYNCs -> jmp ColorOverscan!
;   Header + P0 (blinking player horse) / P1 (white cursor frame) + top brass rule = 12 lines
;   16x16 Colour Playfield Territory Grid (MapGridKern in ls_fixed.inc)            = 112 lines
;   Bottom brass rule + Live Cyan Water & Gold Stamina Gauge Bars                  = 12 lines
;   TWO 100% Solid 60fps 48-Pixel Banners (Cursor Sector + Overlay/Trail Ride)     = 56 lines
;   TOTAL                                                                          = 192 lines!

        SUBROUTINE
MapInit
        ldy #ST_CURX
        jsr StReadByte
        sta curx
        ldy #ST_CURY
        jsr StReadByte
        sta cury
        ldy #ST_OVL
        jsr StReadByte
        sta ovl

        lda #0
        sta m_step
        sta m_sec
        sta m_tr_tmr
        sta m_tr_dir
        lda #$0D                ; bit 3=B2, bit 2=decode cursor, bit 0=B1
        sta m_flags
        lda #<MapInitImpl
        sta fvec
        lda #>MapInitImpl
        sta fvec+1
        ldy #SL_MAP_LOGIC
        jmp FarCall

        SUBROUTINE
MapWork
        ldy #<MapWorkImpl
        sty fvec
        ldy #>MapWorkImpl
        sty fvec+1
        ldy #SL_MAP_LOGIC
        jmp FarCall

; ================================================================== MapKern (192 WSYNCs)
        SUBROUTINE
MapKern
        ; ----------------------------------------------------------
        ; HEADER + POSITION P0 (Player Horse) & P1 (Cursor Frame) (12 lines)
        ; ----------------------------------------------------------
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
        sta REFP0
        sta REFP1
        sta CTRLPF              ; non-reflected 40-col asymmetrical PF
        sta NUSIZ0              ; 1x width = 8 colour clocks = exact 1 map cell!
        sta NUSIZ1
        sta COLUBK

        ; Position P0 = 16 + px*8 (blinking player marker!), P1 = 16 + curx*8 (white cursor!)
        lda px
        asl
        asl
        asl
        clc
        adc #16
        ldx #0
        jsr PosObject           ; 2 WSYNCs (#1..#2)
        lda curx
        asl
        asl
        asl
        clc
        adc #16
        ldx #1
        jsr PosObject           ; 2 WSYNCs (#3..#4)
        sta WSYNC               ; #5
        sta HMOVE
        lda m_p0_col
        sta COLUP0
        lda #$0E                ; crisp white cursor frame
        sta COLUP1
        lda #$28                ; warm brass map frame border
        sta COLUPF
        sta WSYNC               ; #6
        sta HMCLR

        ; Top breathing room (8 dark lines to center map nicely!)
        ldy #8
.topp   sta WSYNC
        dey
        bne .topp

        ; Top brass map frame rule (2 lines, solid unbroken X=16..143!)
        ldy #2
.topf   sta WSYNC
        lda #0
        sta PF0
        lda #$FF
        sta PF1
        sta PF2
        jsr Return
        jsr Return
        lda #$F0
        sta PF0
        lda #$FF
        sta PF1
        lda #$0F
        sta PF2
        dey
        bne .topf

        sta WSYNC               ; clear frame PF
        lda #0
        sta PF0
        sta PF1
        sta PF2

        ; ----------------------------------------------------------
        ; 16x16 COLOUR PLAYFIELD TERRITORY GRID (112 lines: #13..#124)
        ; ----------------------------------------------------------
        jsr MapGridKern         ; exact 112 WSYNCs in fixed slice reading RAM_PIC!

        ; ----------------------------------------------------------
        ; BOTTOM BRASS FRAME + LIVE WATER/STAMINA BARS (12 lines: #125..#136)
        ; ----------------------------------------------------------
        sta WSYNC               ; #125
        lda #0
        sta GRP0
        sta GRP1
        sta COLUBK
        lda #$28                ; warm brass bottom frame rule
        sta COLUPF
        ldy #2
.botf   sta WSYNC               ; #126..#127
        lda #0
        sta PF0
        lda #$FF
        sta PF1
        sta PF2
        jsr Return
        jsr Return
        lda #$F0
        sta PF0
        lda #$FF
        sta PF1
        lda #$0F
        sta PF2
        dey
        bne .botf

        sta WSYNC               ; #128
        lda #0
        sta PF0
        sta PF1
        sta PF2
        sta WSYNC               ; #129

        ; Live Cyan Water (left) & Gold Stamina (right) gauge bars (4 lines: #130..#133)
        ldy #4
.mgbar  sta WSYNC
        lda #$9C                ; vivid cyan water
        sta COLUPF
        lda m_wat_pf
        sta PF1
        lda #0
        sta PF0
        sta PF2
        jsr Return
        nop
        nop
        lda #$1E                ; warm gold stamina
        sta COLUPF
        lda m_stm_pf
        sta PF1
        dey
        bne .mgbar

        sta WSYNC               ; clear PF
        lda #0
        sta PF1

        ; ----------------------------------------------------------
        ; TWO SOLID 60FPS 48-PIXEL COLOUR BANNERS
        ; ----------------------------------------------------------
        ; Banner 1: Cursor Coordinate & Name (Gleaming Ivory $0E)
        lda #$0E
        jsr Ban48Prep           ; 6 WSYNCs
        jsr Ban48Draw           ; 11 WSYNCs
        ldy #3
.mb1p   sta WSYNC               ; 3 pad lines
        dey
        bne .mb1p

        ; Banner 2: Overlay & Action ("TERR  F:RIDE" / "WIRE  8/8 OK" / "TRAIL RIDING")
        lda m_b2_col
        jsr Ban48Prep           ; 6 WSYNCs
        jsr Ban48DrawRam        ; 11 WSYNCs
        ldy #15
.mb2p   sta WSYNC               ; 15 bottom dark lines -> locks Map at exact 262!
        dey
        bne .mb2p

        jmp ColorOverscan
