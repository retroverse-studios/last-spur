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

        ; Position P0 = 78 (dead-center crimson 'N' above map!) & P1 = 16 + curx*8 (white cursor!)
        lda #78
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
        lda #$46                ; bright crimson-coral North 'N' (matches Horizon Ride!)
        sta COLUP0
        lda #$0E                ; crisp white cursor frame
        sta COLUP1
        sta WSYNC               ; #6
        sta HMCLR

        ; Draw crisp 5-line crimson 'N' centered above the top brass border (5 WSYNCs: #7..#11)
        ldx #4
.mn     sta WSYNC
        lda MapN5,x
        sta GRP0
        dex
        bpl .mn

        ; Now reposition P0 = 16 + px*8 (blinking player marker!) (4 WSYNCs: #12..#15)
        lda #0
        sta GRP0
        lda px
        asl
        asl
        asl
        clc
        adc #16
        ldx #0
        jsr PosObject           ; 2 WSYNCs (#12..#13)
        sta WSYNC               ; #14
        sta HMOVE
        lda m_p0_col
        sta COLUP0
        lda #$28                ; warm brass map frame border
        sta COLUPF
        sta WSYNC               ; #15
        sta HMCLR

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
        ldy #14
.mb2p   sta WSYNC               ; 14 bottom dark lines -> locks Map at exact 262!
        dey
        bne .mb2p

        jmp ColorOverscan

MapN5   .byte $44, $4C, $54, $64, $44   ; crisp 5x5 'N' (bottom-up)

; ------------------------------------------------------------------ MapBresenham (in SL_MAP)
        SUBROUTINE
MapBresenham
        lda m_x1
        sec
        sbc m_x0
        bcs .xp
        eor #$FF
        clc
        adc #1
        sta m_dx
        lda #$FF
        sta m_sx
        jmp .cy
.xp     sta m_dx
        lda #1
        sta m_sx
.cy     lda m_y1
        sec
        sbc m_y0
        bcs .yp
        eor #$FF
        clc
        adc #1
        sta m_dy
        lda #$FF
        sta m_sy
        jmp .go
.yp     sta m_dy
        lda #1
        sta m_sy
.go     lda m_dx
        cmp m_dy
        bcc .steep
        lda m_dx
        lsr
        sta m_err
.sh_l   ldx m_x0
        ldy m_y0
        lda #$01
        jsr MapPlotCell
        lda m_x0
        cmp m_x1
        beq .done
        clc
        adc m_sx
        sta m_x0
        lda m_err
        sec
        sbc m_dy
        bcs .sh_ok
        clc
        adc m_dx
        sta m_err
        lda m_y0
        clc
        adc m_sy
        sta m_y0
        jmp .sh_l
.sh_ok  sta m_err
        jmp .sh_l
.steep  lda m_dy
        lsr
        sta m_err
.st_l   ldx m_x0
        ldy m_y0
        lda #$01
        jsr MapPlotCell
        lda m_y0
        cmp m_y1
        beq .done
        clc
        adc m_sy
        sta m_y0
        lda m_err
        sec
        sbc m_dx
        bcs .st_ok
        clc
        adc m_dy
        sta m_err
        lda m_x0
        clc
        adc m_sx
        sta m_x0
        jmp .st_l
.st_ok  sta m_err
        jmp .st_l
.done   rts
