; show_kern.inc: Room 6 — Full-192-Line High Noon Showdown Colour Kernel (SL_SHOW).
;
; Exact 192 WSYNCs -> jmp ColorOverscan!
; Zero-flicker M0-3 Showdown kernel integrated into the 3E cartridge:
;   Zone 1: High-Noon/Sunset/Dusk 8-Band Sky & Blazing Sun (64 lines: #1..#64)
;   Zone 2: Reflected Canyon Mesas + Rolling Tumbleweed M0 (32 lines: #65..#96)
;   Zone 3: Far Ground + Gunslinger/Bullet Reposition      (12 lines: #97..#108)
;   Zone 4: Two Towering Multi-Colour Gunslingers (30x2)   (60 lines: #109..#168)
;   Zone 5: Shadow + Shared Solid 60fps 48-Pixel Banner    (24 lines: #169..#192)
;   TOTAL                                                  = 192 lines exact!

SH_PLAYER_X     = 30            ; left gunslinger (2x = 30..45)
SH_OPP_X        = 114           ; right gunslinger (2x = 114..129)

SH_ST_READY     = 0             ; waiting for Fire to begin standoff
SH_ST_WAIT      = 1             ; standoff tension (random wait + optional bluff)
SH_ST_TWITCH    = 2             ; opponent real twitch tell! reaction window open!
SH_ST_RESULT    = 3             ; shot fired, winner stands, loser down

; Trampolines to SL_SHOW_LOGIC via zero-stack FarJump!
        SUBROUTINE
ShowInit
        lda #<ShowInitImpl
        sta fvec
        lda #>ShowInitImpl
        sta fvec+1
        ldy #SL_SHOW_LOGIC
        jmp FarJump

        SUBROUTINE
ShowWork
        ldy #<ShowWorkImpl
        sty fvec
        ldy #>ShowWorkImpl
        sty fvec+1
        ldy #SL_SHOW_LOGIC
        jmp FarJump

; ================================================================== ShowKern (192 WSYNCs)
        SUBROUTINE
ShowKern
        ; ----------------------------------------------------------
        ; ZONE 1: 8-BAND DUST SKY & SUN (64 lines: #1..#64)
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
        lda #$21                ; reflected PF + 4-clock Ball (Sun disc!)
        sta CTRLPF
        lda #$20                ; 4-clock M0 (horizon tumbleweed!)
        sta NUSIZ0
        lda #$00
        sta NUSIZ1

        ldx sh_diff
        lda ShSkyB0,x
        ora sh_flash
        sta COLUBK
        lda ShSunCol,x
        sta COLUPF
        lda #$22
        sta COLUP0              ; dusty brown tumbleweed (M0)

        lda #78                 ; Sun (BL) centred high in canyon sky
        ldx #4
        jsr PosObject           ; #1
        lda sh_tumb             ; Rolling tumbleweed (M0)
        ldx #2
        jsr PosObject           ; #2
        sta WSYNC               ; #3
        sta HMOVE
        sta WSYNC               ; #4
        sta HMCLR

        ldx sh_diff
        ldy #2                  ; remaining 2 lines of Band 0 (#7..#8 -> 8 lines exact!)
.sk0    sta WSYNC
        dey
        bne .sk0

        ; Band 1 (#9..#16)
        lda ShSkyB1,x
        ora sh_flash
        sta COLUBK
        ldy #8
.sk1    sta WSYNC
        dey
        bne .sk1

        ; Band 2 (#17..#24): Blazing Sun disc in BL (lines #18..#23 = 6 lines!)
        lda ShSkyB2,x
        ora sh_flash
        sta COLUBK
        sta WSYNC               ; #17
        lda #2
        sta ENABL
        ldy #6
.sk2    sta WSYNC               ; #18..#23
        dey
        bne .sk2
        lda #0
        sta ENABL
        sta WSYNC               ; #24

        ; Band 3 (#25..#32)
        lda ShSkyB3,x
        ora sh_flash
        sta COLUBK
        ldy #8
.sk3    sta WSYNC
        dey
        bne .sk3

        ; Band 4 (#33..#40)
        lda ShSkyB4,x
        ora sh_flash
        sta COLUBK
        ldy #8
.sk4    sta WSYNC
        dey
        bne .sk4

        ; Band 5 (#41..#48)
        lda ShSkyB5,x
        ora sh_flash
        sta COLUBK
        ldy #8
.sk5    sta WSYNC
        dey
        bne .sk5

        ; Band 6 (#49..#56)
        lda ShSkyB6,x
        ora sh_flash
        sta COLUBK
        ldy #8
.sk6    sta WSYNC
        dey
        bne .sk6

        ; Band 7 (#57..#64)
        lda ShSkyB7,x
        ora sh_flash
        sta COLUBK
        ldy #8
.sk7    sta WSYNC
        dey
        bne .sk7

        ; ----------------------------------------------------------
        ; ZONE 2: REFLECTED CANYON MESAS + TUMBLEWEED (32 lines: #65..#96)
        ; ----------------------------------------------------------
        ldx sh_diff
        lda ShHorizBk,x
        ora sh_flash
        sta COLUBK
        lda ShRidgePF,x
        sta COLUPF
        ldy #15
.can_lp
        lda ShCanPF0,y
        sta PF0
        lda ShCanPF1,y
        sta PF1
        lda ShCanPF2,y
        sta PF2
        lda #0
        cpy #4
        bcs .no_tw
        cpy #2
        bcc .no_tw
        lda #2
.no_tw  sta ENAM0
        sta WSYNC               ; Line A
        sta WSYNC               ; Line B
        dey
        bpl .can_lp

        ; ----------------------------------------------------------
        ; ZONE 3: FAR GROUND + GUNSLINGER REPOSITION (12 lines: #97..#108)
        ; PosObject is 2 WSYNCs each -> 3x2 + HMOVE + HMCLR + 4 preload = 12 exact!
        ; ----------------------------------------------------------
        ldx sh_diff
        lda ShGndFar,x
        sta COLUBK
        lda #0
        sta PF0
        sta PF1
        sta PF2
        sta ENAM0
        sta ENAM1
        lda #$35                ; 2x players (16px wide!) + 8-clock missiles (bullet/glint)
        sta NUSIZ0
        sta NUSIZ1
        lda #0
        sta REFP0               ; Player faces RIGHT
        lda #8
        sta REFP1               ; Opponent faces LEFT!

        lda #SH_PLAYER_X
        ldx #0
        jsr PosObject           ; #97..#98 (2 WSYNCs)
        lda #SH_OPP_X
        ldx #1
        jsr PosObject           ; #99..#100 (2 WSYNCs)
        lda sh_bulx
        ldx #2
        jsr PosObject           ; #101..#102 (2 WSYNCs)
        sta WSYNC               ; #103
        sta HMOVE
        ldx sh_diff
        lda ShGndMid,x
        sta COLUBK
        sta WSYNC               ; #104
        sta HMCLR

        ; Preload top row (y = 29) of both gunslingers (#105..#108)
        ldy #29
        lda (sh_p0g),y
        sta sh_g0
        lda (sh_p1g),y
        sta sh_g1
        lda (sh_p0c),y
        sta sh_c0
        lda (sh_p1c),y
        sta sh_c1
        sta WSYNC               ; #105
        sta WSYNC               ; #106
        sta WSYNC               ; #107
        sta WSYNC               ; #108

        ; ----------------------------------------------------------
        ; ZONE 4: TWO TOWERING GUNSLINGERS (60 lines: #109..#168)
        ; ----------------------------------------------------------
.duel_lp
        sta WSYNC               ; Line A
        lda sh_g0               ; 3
        sta GRP0                ; 6
        lda sh_g1               ; 9
        sta GRP1                ; 12
        lda sh_c0               ; 15
        sta COLUP0              ; 18
        lda sh_c1               ; 21
        sta COLUP1              ; 24

        cpy #8
        bne .no_gnd
        ldx sh_diff
        lda ShGndNear,x
        sta COLUBK
.no_gnd
        cpy #20
        beq .chk_bul
        cpy #19
        beq .chk_bul
        cpy #18
        beq .chk_glint
        cpy #17
        beq .chk_glint
        lda #0
        sta ENAM0
        jmp .duel_B

.chk_glint
        lda sh_state
        cmp #SH_ST_TWITCH
        bne .bul_off
        lda sh_react
        cmp #9
        bcs .bul_off
        lda #$0E                ; bright steel-white holster glint tell!
        sta COLUP0
        lda #2
        sta ENAM0
        jmp .duel_B

.chk_bul
        lda sh_buldir
        beq .bul_off
        lda #$1E                ; bright golden-white bullet streak!
        sta COLUP0
        lda #2
        sta ENAM0
        jmp .duel_B
.bul_off
        lda #0
        sta ENAM0

.duel_B
        sta WSYNC               ; Line B
        dey
        bmi .duel_done
        lda (sh_p0g),y
        sta sh_g0
        lda (sh_p1g),y
        sta sh_g1
        lda (sh_p0c),y
        sta sh_c0
        lda (sh_p1c),y
        sta sh_c1
        jmp .duel_lp
.duel_done

        ; ----------------------------------------------------------
        ; ZONE 5: SHADOW + SOLID 60FPS 48-PIXEL BANNER (23 lines: #169..#191 + Overscan WSYNC = 192!)
        ; ----------------------------------------------------------
        sta WSYNC               ; #169
        lda #0
        sta GRP0
        sta GRP1
        sta ENAM0
        sta ENAM1
        sta REFP0
        sta REFP1
        lda #$10                ; dark shadow strip
        sta COLUBK
        sta WSYNC               ; #170
        sta WSYNC               ; #171
        lda #0
        sta COLUBK
        lda sh_bcol
        jsr Ban48Prep           ; 6 WSYNCs (#172..#177)
        jsr Ban48Draw           ; 11 WSYNCs (#178..#188)
        sta WSYNC               ; #189
        sta WSYNC               ; #190
        sta WSYNC               ; #191
        jmp ColorOverscan
