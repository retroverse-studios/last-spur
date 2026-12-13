; street_kern.inc: Room 4 — Full-Colour 192-Line Town Street Kernel & Pointers (SL_STREET).
;
; Exact 192 WSYNCs -> jmp ColorOverscan!
;   Zone 1: Sky + Telegraph Wire & Poles (44 lines: 0..43)
;   Zone 2: 40-col Asymmetrical False-Front Buildings (76 lines: 44..119)
;   Zone 3: Boardwalk + Hitching Rail + Street Pos (9 lines: 120..128)
;   Zone 4: Dusty Main Street — Horse (P0) & Rider (P1) (40 lines: 129..168)
;   Zone 5: Street Edge + Solid 60fps 48-Pixel Dynamic Banner (23 lines: 169..191)
;   TOTAL = 192 lines exact!

        SUBROUTINE
StreetInit
        lda #<StreetInitImpl
        sta fvec
        lda #>StreetInitImpl
        sta fvec+1
        ldy #SL_STREET_LOGIC
        jmp FarJump

        SUBROUTINE
StreetWork
        ldy #<StreetWorkImpl
        sty fvec
        ldy #>StreetWorkImpl
        sty fvec+1
        ldy #SL_STREET_LOGIC
        jmp FarJump

; ================================================================== StreetKern (192 WSYNCs)
        SUBROUTINE
StreetKern
        ; ----------------------------------------------------------
        ; ZONE 1: SKY + TELEGRAPH WIRE & POLES (44 lines: #0..#43)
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
        sta CTRLPF
        lda #$10                ; 1x players (8px doorway glow), 2-clock missiles (poles)
        sta NUSIZ0
        sta NUSIZ1

        ldx st_tod
        lda StSkyBand0,x
        sta COLUBK
        lda StPoleCol,x
        sta COLUP0
        sta COLUP1
        lda StWireCol,x
        sta COLUPF

        ; Position P0 (door glow), P1 (Morse lamp X=56), M0 (pole X=76), M1 (pole X=150)
        ; 4 x 2 WSYNCs + HMOVE + HMCLR = 10 WSYNCs (#0..#9)
        lda st_doorx
        ldx #0
        jsr PosObject           ; 2 WSYNCs (#0..#1)
        lda #56
        ldx #1
        jsr PosObject           ; 2 WSYNCs (#2..#3)
        lda #76
        ldx #2
        jsr PosObject           ; 2 WSYNCs (#4..#5)
        lda #150
        ldx #3
        jsr PosObject           ; 2 WSYNCs (#6..#7)
        sta WSYNC               ; #8
        sta HMOVE
        sta WSYNC               ; #9
        sta HMCLR

        ; Band 1 (6 lines: #10..#15) + sparse night stars if st_tod == 2
        ldx st_tod
        lda StSkyBand1,x
        sta COLUBK
        cpx #2
        bne .s1_day
        lda #$0E
        sta COLUPF
        sta WSYNC               ; #10
        lda #$20
        sta PF1
        lda #$04
        sta PF2
        sta WSYNC               ; #11 (twinkling stars)
        lda #0
        sta PF1
        sta PF2
        lda StWireCol,x
        sta COLUPF
        ldy #4
.s1_n   sta WSYNC               ; #12..#15
        dey
        bne .s1_n
        jmp .s2_start
.s1_day ldy #6
.s1_d   sta WSYNC               ; #10..#15
        dey
        bne .s1_d

.s2_start
        ; Band 2 (8 lines: #16..#23): Copper telegraph wire spans sky on line 20 (if town has live wire!)
        lda StSkyBand2,x
        sta COLUBK
        sta WSYNC               ; #16
        sta WSYNC               ; #17
        sta WSYNC               ; #18
        sta WSYNC               ; #19
        bit st_bdirty           ; bit 7 = town has >= 1 intact telegraph span!
        bpl .no_wire
        lda #$FF
        sta PF0
        sta PF1
        sta PF2
.no_wire
        lda #2
        sta ENAM0
        sta ENAM1
        sta WSYNC               ; #20 (copper wire + poles!)
        lda #0
        sta PF0
        sta PF1
        sta PF2
        sta WSYNC               ; #21
        sta WSYNC               ; #22
        sta WSYNC               ; #23

        ; Band 3 (8 lines: #24..#31)
        lda StSkyBand3,x
        sta COLUBK
        ldy #8
.s3     sta WSYNC
        dey
        bne .s3

        ; Band 4 (8 lines: #32..#39)
        lda StSkyBand4,x
        sta COLUBK
        ldy #8
.s4     sta WSYNC
        dey
        bne .s4

        ; Band 5 (4 lines: #40..#43): preload top building row y = 37
        lda StSkyBand5,x
        sta COLUBK
        sta WSYNC               ; #40
        sta WSYNC               ; #41
        sta WSYNC               ; #42
        lda #$1E                ; warm gold doorway glow & Depot Morse lamp
        sta COLUP0
        sta COLUP1
        lda #0
        sta ENAM0
        sta ENAM1
        ldy #37
        lda (st_bcr),y
        tax
        lda (st_bbk),y
        jmp .bld_A

        ; ----------------------------------------------------------
        ; ZONE 2: 40-COL FALSE-FRONT BUILDINGS (76 lines: #44..#119)
        ; 38 rows (y = 37..0) x 2 lines. Mid-scanline COLUPF swap at alley!
        ; ----------------------------------------------------------
        ALIGN 128
.bld_A
        sta WSYNC               ; Line A (cycle 0)
        sta COLUBK              ; 3
        lda StBldL0,y           ; 7
        sta.w PF0               ; 11  (+1 cyc aligns stx COLUPF to exact cycle 50!)
        lda (st_bcl),y          ; 16
        sta COLUPF              ; 19
        lda StBldL1,y           ; 23
        sta PF1                 ; 26
        lda StBldL2,y           ; 30
        sta PF2                 ; 33
        lda StBldR0,y           ; 37
        sta PF0                 ; 40
        lda StBldR1,y           ; 44
        sta PF1                 ; 47
        stx COLUPF              ; 50  EXACT X=82 ALLEY GAP (matches Line B!)
        lda StBldR2,y           ; 54
        sta PF2                 ; 57
        lda (st_dptr),y         ; 61
        sta GRP0                ; 64
        lda (st_lptr),y         ; 69
        sta GRP1                ; 72
        sta WSYNC               ; Line B (cycle 0)

        lda StBldL0,y           ; 4
        sta PF0                 ; 7
        lda (st_bcl),y          ; 12
        sta COLUPF              ; 15
        lda StBldL1,y           ; 19
        sta PF1                 ; 22
        lda StBldL2,y           ; 26
        sta PF2                 ; 29
        lda StBldR0,y           ; 33
        sta PF0                 ; 36
        lda StBldR1,y           ; 40
        sta PF1                 ; 43
        lda StBldR2,y           ; 47
        stx COLUPF              ; 50
        sta PF2                 ; 53
        dey                     ; 55
        lda (st_bcr),y          ; 60
        tax                     ; 62
        lda (st_bbk),y          ; 67
        cpy #$FF                ; 69
        bne .bld_A              ; 72 -> sta WSYNC at 75 <= 76!
        IF >.bld_A != >*
            ECHO "StreetKern building loop crosses page!"
            ERR
        ENDIF

        ; ----------------------------------------------------------
        ; ZONE 3: BOARDWALK & HITCHING RAIL + STREET POS (9 lines: #120..#128)
        ; ----------------------------------------------------------
        sta WSYNC               ; #120: boardwalk top edge
        ldx st_tod
        lda StBwHi,x
        sta COLUBK
        lda #0
        sta GRP0
        sta GRP1
        sta PF0
        sta PF1
        sta PF2
        lda #$05                ; 2x width sprites for Horse & Rider!
        sta NUSIZ0
        sta NUSIZ1
        lda st_hdir
        sta REFP0
        lda st_rdir
        sta REFP1

        lda st_hx
        ldx #0
        jsr PosObject           ; 2 WSYNCs (#121..#122)
        lda st_rx
        ldx #1
        jsr PosObject           ; 2 WSYNCs (#123..#124)
        sta WSYNC               ; #125: boardwalk mid + HMOVE
        sta HMOVE
        ldx st_tod
        lda StBwLo,x
        sta COLUBK
        lda StRailCol,x
        sta COLUPF

        sta WSYNC               ; #126: hitching rail horizontal bar
        sta HMCLR
        lda #$F0
        sta PF0
        lda #$FF
        sta PF1
        sta PF2
        sta WSYNC               ; #127: hitching posts below rail
        lda #$10
        sta PF0
        lda #$84
        sta PF1
        lda #$21
        sta PF2
        sta WSYNC               ; #128: boardwalk curb shadow + preload row 19
        lda #0
        sta PF0
        sta PF1
        sta PF2
        lda StRoadB,x
        sta COLUBK
        ldy #19
        lda (st_p0g),y
        sta r0
        lda (st_p1g),y
        sta r1
        lda (st_p0c),y
        sta r2
        lda (st_p1c),y
        sta t0

        ; ----------------------------------------------------------
        ; ZONE 4: DUSTY MAIN STREET — HORSE (P0) & RIDER (P1) (40 lines: #129..#168)
        ; 20 rows x 2 lines = 40 scanlines. Zero flicker!
        ; ----------------------------------------------------------
        lda StRoadA,x
        sta COLUBK
.st_lp  sta WSYNC               ; Line A
        lda r0
        sta GRP0
        lda r1
        sta GRP1
        lda r2
        sta COLUP0
        lda t0
        sta COLUP1
        cpy #6
        bne .no_rut
        ldx st_tod
        lda StRoadB,x
        sta COLUBK
.no_rut cpy #3
        bne .st_b
        ldx st_tod
        lda StRoadA,x
        sta COLUBK
.st_b   sta WSYNC               ; Line B
        dey
        bmi .st_dn
        lda (st_p0g),y
        sta r0
        lda (st_p1g),y
        sta r1
        lda (st_p0c),y
        sta r2
        lda (st_p1c),y
        sta t0
        jmp .st_lp
.st_dn

        ; ----------------------------------------------------------
        ; ZONE 5: STREET EDGE + SOLID 60FPS 48-PIXEL BANNER (23 lines: #169..#191)
        ; ----------------------------------------------------------
        sta WSYNC               ; #169
        lda #0
        sta GRP0
        sta GRP1
        sta REFP0
        sta REFP1
        ldx st_tod
        lda StEdgeCol,x
        sta COLUBK
        sta WSYNC               ; #170
        sta WSYNC               ; #171: dark banner frame
        lda #0
        sta COLUBK

        lda #$1E                ; warm frontier gold banner
        jsr Ban48Prep           ; 6 WSYNCs (#172..#177)
        jsr Ban48Draw           ; 11 WSYNCs (#178..#188)

        ldy #3
.st_pad sta WSYNC               ; 3 bottom dark lines (#189..#191 -> 192 total!)
        dey
        bne .st_pad

        jmp ColorOverscan
