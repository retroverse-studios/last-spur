; title_color.inc: Room 0 — Full-Colour 192-Line Western Title Screen (SL_TITLE).
;
; Exact 192 WSYNCs -> jmp ColorOverscan!
;   Zone 1: Deep twilight sunset sky top (20 lines)
;   Zone 2: Giant 40-col 'LAST SPUR' Western slab marquee (30 lines)
;   Zone 3: Solid 60fps 48px 'CINDER BASIN' subtitle (18 lines)
;   Zone 4: Sunset frontier mesa, telegraph poles & lone silhouetted rider (44 lines)
;   Zone 5: Dark earth foreground + interactive solid 48px menu (80 lines)
;
; Controls:
;   Up / Down  = choose SET OUT or OPTIONS
;   Fire       = start / resume game (SET OUT) or open 96x80 Options (OPTIONS)
;   Select     = open Options directly

        SUBROUTINE
TitleInit
        ; Power-on defaults: seed = $1879 if 0, record Left Difficulty switch
        lda seed
        ora seed+1
        bne .has_seed
        lda #$79
        sta seed
        lda #$18
        sta seed+1
        lda SWCHB
        and #$40
        sta sw_prev
.has_seed
        lda #0
        sta ti_sel
        sta ti_seek
        jsr UpdateTitleCols
        rts

        SUBROUTINE
UpdateTitleCols
        lda ti_sel
        bne .opt_hi
        lda #$1E                ; bright frontier gold for selected SET OUT
        sta ti_col0
        lda #$26                ; warm muted bronze for unselected OPTIONS
        sta ti_col1
        rts
.opt_hi lda #$26
        sta ti_col0
        lda #$1E
        sta ti_col1
        rts

; TitleWork: A = 0 (VBLANK, fresh input) or 1 (Overscan).
        SUBROUTINE
TitleWork
        ; Incremental new-game init (ti_seek=2) & LFSR seek (ti_seek=1)
        lda ti_seek
        beq .not_seek
        cmp #2
        bne .do_seek
        TIME_LEFT 36
        bcc .ret
        FAR SL_BASIN, BasinInitState
        lda #1
        sta ti_seek
        rts
.do_seek
        TIME_LEFT 30
        bcc .ret
        lda #START_POS
        FAR_A SL_BASIN, GalSeekStep
        bcc .ret
        lda #START_POS
        FAR_A SL_BASIN, DecodeSector
        lda #0
        sta ti_seek
        lda #ROOM_RIDE
        sta nextroom
.ret    rts

.not_seek
        cmp #0
        bne .ret                ; Overscan idle

        jsr SyncDisplay
        FAR SL_AUDIO, AudioTitleTick

        ; Up / Down: toggle ti_sel (0 = SET OUT, 1 = OPTIONS)
        lda joyNew
        and #$10                ; UP
        beq .chk_dn
        lda #0
        sta ti_sel
        jsr UpdateTitleCols
.chk_dn lda joyNew
        and #$20                ; DOWN
        beq .chk_sel
        lda #1
        sta ti_sel
        jsr UpdateTitleCols

.chk_sel
        lda btnNew
        and #$02                ; SELECT -> Options directly
        beq .chk_fire
        lda #ROOM_OPTS
        sta nextroom
        rts

.chk_fire
        lda btnNew
        and #$80                ; FIRE
        beq .ret
        lda ti_sel
        bne .go_opts
        ; SET OUT: start fresh game (or resume if already started? Start fresh if not started)
        lda gflags
        and #$40
        bne .resume
        jsr StClear
        lda #2
        sta ti_seek
        rts
.resume lda #ROOM_RIDE
        sta nextroom
        rts
.go_opts
        lda #ROOM_OPTS
        sta nextroom
        rts

; ================================================================== TitleKern (192 WSYNCs)
        SUBROUTINE
TitleKern
        ; ----------------------------------------------------------
        ; ZONE 1: TWILIGHT SUNSET SKY TOP (20 lines: #1..#20)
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
        sta CTRLPF              ; non-reflected 40-col asymmetrical PF
        sta VDELP0
        sta VDELP1
        sta REFP0
        sta REFP1

        ; 4 bands x 5 lines = 20 WSYNCs
        ldx #0
.sky_b  lda TiSkyTop,x
        ldy #5
.sky_l  sta WSYNC
        sta COLUBK
        dey
        bne .sky_l
        inx
        cpx #4
        bne .sky_b

        ; ----------------------------------------------------------
        ; ZONE 2: GIANT 40-COL 'LAST SPUR' MARQUEE (30 lines: #21..#50)
        ; 7 rows x 4 lines = 28 WSYNCs + 2 transition lines = 30 WSYNCs
        ; ----------------------------------------------------------
        ldx #0
        jmp .logo_row
        ALIGN 64
.logo_row
        ldy #4
.logo_ln
        sta WSYNC               ; cycle 0
        lda LogoBk,x            ; 4
        sta COLUBK              ; 7   HBLANK
        lda LogoCol,x           ; 11
        sta COLUPF              ; 14  HBLANK
        lda LogoL0,x            ; 18
        sta PF0                 ; 21  left PF0 (0..22) SAFE
        lda LogoL1,x            ; 25
        sta PF1                 ; 28  left PF1 (<=28) SAFE
        lda LogoL2,x            ; 32
        sta PF2                 ; 35  left PF2 (<=38) SAFE
        lda LogoR0,x            ; 39
        sta PF0                 ; 42  right PF0 (28..49) SAFE
        lda LogoR1,x            ; 46
        sta PF1                 ; 49  right PF1 (39..54) SAFE
        lda LogoR2,x            ; 53
        sta PF2                 ; 56  right PF2 (50..65) SAFE
        dey                     ; 58
        bne .logo_ln            ; 61
        inx
        cpx #7
        bne .logo_row           ; 28 WSYNCs (#21..#48)
        IF >.logo_row != >*
            ECHO "TitleKern logo loop crosses page!"
            ERR
        ENDIF

        ; 2 warm sunset transition lines (#49..#50)
        sta WSYNC               ; #49
        lda #0
        sta PF0
        sta PF1
        sta PF2
        lda #$24                ; deep sunset sienna behind subtitle
        sta COLUBK
        sta WSYNC               ; #50

        ; ----------------------------------------------------------
        ; ZONE 3: SOLID 60FPS 48-PX 'CINDER BASIN' SUBTITLE (18 lines: #51..#68)
        ; ----------------------------------------------------------
        lda #$0E                ; gleaming ivory text
        jsr Ban48Prep           ; 4 WSYNCs (#51..#54)
        lda #0*5+4              ; banner 0 = "CINDER BASIN"
        jsr TiDrawBan           ; 11 WSYNCs (#55..#65)
        ; 3 glowing sunset lines (#66..#68)
        sta WSYNC               ; #66
        lda #$26
        sta COLUBK
        sta WSYNC               ; #67
        lda #$28
        sta COLUBK
        sta WSYNC               ; #68
        lda #$36
        sta COLUBK

        ; ----------------------------------------------------------
        ; ZONE 4: FRONTIER PANORAMA + LONE RIDER SILHOUETTE (44 lines: #69..#112)
        ; ----------------------------------------------------------
        ; Position silhouetted lone rider P0=94, P1=110 (4 WSYNCs: #69..#72)
        lda #$05                ; 2x wide sprites
        sta NUSIZ0
        sta NUSIZ1
        lda #$00                ; deep black silhouette against blazing sunset!
        sta COLUP0
        sta COLUP1
        sta COLUPF
        lda #94
        ldx #0
        jsr PosObject           ; #69
        lda #110
        ldx #1
        jsr PosObject           ; #70
        sta WSYNC               ; #71
        sta HMOVE
        sta WSYNC               ; #72
        sta HMCLR

        ; 8 warm sunset sky lines above telegraph wire
        ldy #4
.s_pre1 sta WSYNC
        lda #$38
        sta COLUBK
        dey
        bne .s_pre1
        ldy #4
.s_pre2 sta WSYNC
        lda #$2A
        sta COLUBK
        dey
        bne .s_pre2

        ; 12 panorama rows x 2 lines = 24 WSYNCs (#81..#104)
        ; Silhouetted rider stands atop the mesa (SilP0/SilP1 indexed 11..0!)
        ldx #0                  ; top-to-bottom row 0..11
        jmp .pano_row
        ALIGN 128
.pano_row
        ; Line A: every PF & GRP write hits its exact safe hardware window!
        sta WSYNC               ; 0
        lda PanoBk,x            ; 4
        sta COLUBK              ; 7   HBLANK
        lda PanoL0,x            ; 11
        sta PF0                 ; 14  left PF0  (0..22)  SAFE
        lda SilP0,x             ; 18
        sta GRP0                ; 21  HBLANK    (P0=94)  SAFE
        lda PanoL1,x            ; 25
        sta PF1                 ; 28  left PF1  (0..28)  SAFE
        lda PanoL2,x            ; 32
        sta PF2                 ; 35  left PF2  (0..38)  SAFE
        lda PanoR0,x            ; 39
        sta PF0                 ; 42  right PF0 (28..49) SAFE
        lda PanoR1,x            ; 46
        sta PF1                 ; 49  right PF1 (39..54) SAFE
        lda SilP1,x             ; 53
        sta GRP1                ; 56  P1=110 -> cyc 59   SAFE
        lda PanoR2,x            ; 60
        sta PF2                 ; 63  right PF2 (50..65) SAFE
        ; Line B
        sta WSYNC               ; 0
        lda PanoL0,x            ; 4
        sta PF0                 ; 7
        lda PanoL1,x            ; 11
        sta PF1                 ; 14
        lda PanoL2,x            ; 18
        sta PF2                 ; 21
        lda PanoR0,x            ; 25
        nop                     ; 27
        nop                     ; 29
        sta PF0                 ; 32  SAFE (28..49)
        lda PanoR1,x            ; 36
        nop                     ; 38
        sta PF1                 ; 41  SAFE (39..54)
        lda PanoR2,x            ; 45
        nop                     ; 47
        nop                     ; 49
        sta PF2                 ; 52  SAFE (50..65)
        inx                     ; 54
        cpx #12                 ; 56
        bne .pano_row           ; 59 -> sta WSYNC at 62 <= 76!
        IF >.pano_row != >*
            ECHO "TitleKern pano loop crosses page!"
            ERR
        ENDIF

        ; 8 dark frontier earth transition lines (#105..#112)
        sta WSYNC               ; #105
        lda #0
        sta GRP0
        sta GRP1
        sta PF0
        sta PF1
        sta PF2
        lda #$22
        sta COLUBK
        sta WSYNC               ; #106
        lda #$20
        sta COLUBK
        sta WSYNC               ; #107
        sta WSYNC               ; #108
        lda #$00
        sta COLUBK
        ldy #4
.p_pad  sta WSYNC               ; #109..#112
        dey
        bne .p_pad

        ; ----------------------------------------------------------
        ; ZONE 5: INTERACTIVE SOLID 48-PX MENU (80 lines: #113..#192)
        ; ----------------------------------------------------------
        ; 5 dark pad lines
        ldy #5
.m_top  sta WSYNC
        dey
        bne .m_top

        ; Menu 0: "> SET OUT" (1) or "  SET OUT" (2)
        lda ti_col0
        jsr Ban48Prep           ; 4 WSYNCs
        lda #1*5+4              ; selected "> SET OUT"
        ldx ti_sel
        beq .m0_go
        lda #2*5+4              ; unselected "  SET OUT"
.m0_go  jsr TiDrawBan           ; 11 WSYNCs
        ldy #3
.m0_pad sta WSYNC               ; 3 WSYNCs
        dey
        bne .m0_pad

        ; Menu 1: "> OPTIONS" (3) or "  OPTIONS" (4)
        lda ti_col1
        jsr Ban48Prep           ; 4 WSYNCs
        lda #4*5+4              ; unselected "  OPTIONS"
        ldx ti_sel
        beq .m1_go
        lda #3*5+4              ; selected "> OPTIONS"
.m1_go  jsr TiDrawBan           ; 11 WSYNCs
        ldy #3
.m1_pad sta WSYNC               ; 3 WSYNCs
        dey
        bne .m1_pad

        ; Golden rule divider + pad (6 WSYNCs: #159..#164)
        sta WSYNC               ; #159
        lda #$26
        sta COLUPF
        lda #$01                ; reflected centered bar
        sta CTRLPF
        lda #$00
        sta PF0
        lda #$0F
        sta PF1
        lda #$FF
        sta PF2
        sta WSYNC               ; #160
        lda #0
        sta PF1
        sta PF2
        sta CTRLPF
        ldy #4
.r_pad  sta WSYNC               ; #161..#164
        dey
        bne .r_pad

        ; Bottom prompt: "FIRE TO RIDE" (5)
        lda #$28                ; warm amber prompt
        jsr Ban48Prep           ; 6 WSYNCs
        lda #5*5+4
        jsr TiDrawBan           ; 11 WSYNCs
        ldy #7
.bot    sta WSYNC               ; 7 bottom dark lines -> locks Title at exact 262!
        dey
        bne .bot

        jmp ColorOverscan

.pano_zero .byte 0
TiSkyTop   .byte $80, $70, $62, $52

; TiDrawBan: A = top row index in TiBanC0..TiBanC5 (banner_id*5 + 4).
; Draws 5 rows x 2 lines = 10 WSYNCs + 1 cleanup WSYNC = 11 WSYNCs exact!
; Uses r0 (temp), r1 (row idx), r2 (row count).
        SUBROUTINE
        IF (<*) > $B0
        ALIGN 256
        ENDIF
TiDrawBan
        sta r1
        lda #5
        sta r2
.loop   sta WSYNC               ; Line A
        ldy r1                  ; 3
        lda TiBanC0,y           ; 7
        sta GRP0                ; 10
        lda TiBanC1,y           ; 14
        sta GRP1                ; 17
        lda TiBanC2,y           ; 21
        sta GRP0                ; 24
        lda TiBanC5,y           ; 28
        sta r0                  ; 31
        ldx TiBanC4,y           ; 35
        lda TiBanC3,y           ; 39
        ldy r0                  ; 42
        sta GRP1                ; 45
        stx GRP0                ; 48
        sty GRP1                ; 51
        sta GRP0                ; 54
        sta WSYNC               ; Line B
        ldy r1                  ; 3
        lda TiBanC0,y           ; 7
        sta GRP0                ; 10
        lda TiBanC1,y           ; 14
        sta GRP1                ; 17
        lda TiBanC2,y           ; 21
        sta GRP0                ; 24
        lda TiBanC5,y           ; 28
        sta r0                  ; 31
        ldx TiBanC4,y           ; 35
        lda TiBanC3,y           ; 39
        ldy r0                  ; 42
        sta GRP1                ; 45
        stx GRP0                ; 48
        sty GRP1                ; 51
        sta GRP0                ; 54
        dec r1                  ; 59
        dec r2                  ; 64
        bne .loop               ; 67 -> WSYNC at 70 <= 76!
        IF >.loop != >*
            ECHO "TiDrawBan crosses page!"
            ERR
        ENDIF
        sta WSYNC               ; cleanup WSYNC (#11)
        lda #0
        sta VDELP0
        sta VDELP1
        sta GRP0
        sta GRP1
        sta NUSIZ0
        sta NUSIZ1
        rts

        include "title_tables.inc"
