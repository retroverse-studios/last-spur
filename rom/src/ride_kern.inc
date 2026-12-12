; ride_kern.inc: Room 3 — Full 192-Line Horizon Ride Colour Kernel (SL_RIDE).
;
; Exact 192 WSYNCs -> jmp ColorOverscan!
; Restores M0-1's full sweeping NTSC Western sky, tall landmarks, wide desert,
; and foreground Horse & Rider / Night Campfire, paired with a colour Compass +
; Water/Stamina gauge strip and ONE solid 60fps 48-pixel gold status banner!
;
; Zone breakdown (192 scanlines exact):
;   Zone 1: Lush 7-Band NTSC Day/Night Sky (7 x 8 lines)          = 56 lines (#1..#56)
;   Zone 2: Upper Horizon + 2 Multi-Colour Basin Landmarks (10x2) = 20 lines (#57..#76)
;   Zone 3: Lower Horizon + 40-Col Asym Panning Ridge (6x2)       = 12 lines (#77..#88)
;   Zone 4: Wide Scrolling Biome Ground (21) + FG Repos (5)       = 26 lines (#89..#114)
;   Zone 5: Foreground Horse & Rider OR Night Campfire (18x2)     = 36 lines (#115..#150)
;   Zone 6: Colour Compass Needle + Cyan Water / Gold Stam Bars   = 18 lines (#151..#168)
;   Zone 7: Solid 60fps 48-Pixel Gold Status Banner (`ban_buf`)   = 24 lines (#169..#192)
;   TOTAL                                                         = 192 lines!

; Trampolines to SL_RIDE_LOGIC (tail-call FarCall -> minimal stack!)
        SUBROUTINE
RideInit
        lda #<RideInitImpl
        sta fvec
        lda #>RideInitImpl
        sta fvec+1
        ldy #SL_RIDE_LOGIC
        jmp FarCall

        SUBROUTINE
RideWork
        ldy #<RideWorkImpl
        sty fvec
        ldy #>RideWorkImpl
        sty fvec+1
        ldy #SL_RIDE_LOGIC
        jmp FarCall

; ================================================================== RideKern (192 WSYNCs)
        SUBROUTINE
RideKern
        ; ----------------------------------------------------------
        ; ZONE 1: LUSH 7-BAND NTSC SKY (56 lines: #1..#56)
        ; ----------------------------------------------------------
        sta WSYNC               ; #1
        ldx rd_sky
        lda SkyB0,x
        sta COLUBK
        lda #0
        sta GRP0
        sta GRP1
        sta PF0
        sta PF1
        sta PF2
        sta ENAM0
        sta ENAM1
        sta ENABL
        sta CTRLPF
        sta REFP0
        sta REFP1
        sta VDELP0
        sta VDELP1
        lda rd_nu
        and #$0F
        sta NUSIZ0
        lda rd_nu
        lsr
        lsr
        lsr
        lsr
        sta NUSIZ1
        lda RidgeCol,x
        sta COLUPF

        ; Position horizon landmarks P0 & P1 invisibly during Sky Band 0 (2 WSYNCs each!)
        lda rd_l0_x
        ldx #0
        jsr PosObject           ; #2..#3
        lda rd_l1_x
        ldx #1
        jsr PosObject           ; #4..#5
        sta WSYNC               ; #6
        sta HMOVE
        sta WSYNC               ; #7
        sta HMCLR
        sta WSYNC               ; #8  (Band 0 = exact 8 lines!)

        ; Sky Band 1 (8 lines: #9..#16)
        ldx rd_sky
        lda SkyB1,x
        ldy #8
.sb1    sta WSYNC
        sta COLUBK
        dey
        bne .sb1

        ; Sky Band 2 (8 lines: #17..#24)
        lda SkyB2,x
        ldy #8
.sb2    sta WSYNC
        sta COLUBK
        dey
        bne .sb2

        ; Sky Band 3 (8 lines: #25..#32)
        lda SkyB3,x
        ldy #8
.sb3    sta WSYNC
        sta COLUBK
        dey
        bne .sb3

        ; Sky Band 4 (8 lines: #33..#40)
        lda SkyB4,x
        ldy #8
.sb4    sta WSYNC
        sta COLUBK
        dey
        bne .sb4

        ; Sky Band 5 (8 lines: #41..#48)
        lda SkyB5,x
        ldy #8
.sb5    sta WSYNC
        sta COLUBK
        dey
        bne .sb5

        ; Sky Band 6 (5 loop lines + #56 preload = 6 lines; absorbs +2 WSYNCs from FG PosObject)
        lda SkyB6,x
        ldy #5
.sb6    sta WSYNC
        sta COLUBK
        dey
        bne .sb6

        sta WSYNC               ; #56: preload landmark row 15!
        ldy #15
        lda (rd_sp0),y
        sta rd_g0
        lda (rd_sp1),y
        sta rd_g1
        lda (rd_sc0),y
        sta rd_c0
        lda (rd_sc1),y
        sta rd_c1
        jmp .uh_lineA

        ; ----------------------------------------------------------
        ; ZONE 2: UPPER HORIZON + 2 LANDMARKS (20 lines: #57..#76)
        ; ----------------------------------------------------------
        ALIGN 64
.uh_lineA
        sta WSYNC               ; Line A
        lda rd_g0               ; 3
        sta GRP0                ; 6   HBLANK
        lda rd_g1               ; 9
        sta GRP1                ; 12  HBLANK
        lda rd_c0               ; 15
        sta COLUP0              ; 18  HBLANK
        lda rd_c1               ; 21
        sta COLUP1              ; 24
        sta WSYNC               ; Line B
        cpy #11
        bne .uh_nobk
        ldx rd_sky
        lda HorizLo,x
        sta COLUBK              ; HBLANK transition (zero seam!)
.uh_nobk
        dey                     ; 14 down to 5
        lda (rd_sp0),y
        sta rd_g0
        lda (rd_sp1),y
        sta rd_g1
        lda (rd_sc0),y
        sta rd_c0
        lda (rd_sc1),y
        sta rd_c1
        cpy #5
        bne .uh_lineA
        IF >.uh_lineA != >*
            ECHO "RideKern Upper Horizon crosses page!"
            ERR
        ENDIF

        ; ----------------------------------------------------------
        ; ZONE 3: LOWER HORIZON + 40-COL PANNING RIDGE (12 lines: #77..#88)
        ; ----------------------------------------------------------
        sty rd_row              ; rd_row = 5
        ldx #2                  ; rtier = 2
        jmp .lh_lineA

        ALIGN 128
.lh_lineA
        sta WSYNC               ; 0   Line A
        lda rl0,x               ; 4
        sta PF0                 ; 7   left  PF0 (0..22)  SAFE
        lda rd_g0               ; 10
        sta GRP0                ; 13  HBLANK
        lda rd_g1               ; 16
        sta GRP1                ; 19  HBLANK
        lda rl1,x               ; 23
        sta PF1                 ; 26  left  PF1 (0..27)  SAFE
        lda rl2,x               ; 30
        sta PF2                 ; 33  left  PF2 (0..38)  SAFE
        lda rr0,x               ; 37
        sta PF0                 ; 40  right PF0 (28..49) SAFE
        lda rr1,x               ; 44
        sta PF1                 ; 47  right PF1 (39..54) SAFE
        lda rr2,x               ; 51
        sta PF2                 ; 54  right PF2 (50..65) SAFE
        ldy rd_row              ; 57
        dey                     ; 59
        sty rd_row              ; 62
        lda (rd_sp0),y          ; 67
        sta rd_g0               ; 70
        sta WSYNC               ; 73 -> Line B!

        lda rl0,x               ; 4
        sta PF0                 ; 7
        lda rl1,x               ; 11
        sta PF1                 ; 14
        lda rl2,x               ; 18
        sta PF2                 ; 21
        lda (rd_sp1),y          ; 26
        sta rd_g1               ; 29
        tya                     ; 31
        lsr                     ; 33
        sta rd_bk               ; 36
        lda rr0,x               ; 40
        sta PF0                 ; 43
        lda rr1,x               ; 47
        sta PF1                 ; 50
        lda rr2,x               ; 54
        sta PF2                 ; 57
        ldx rd_bk               ; 60
        cpy #$FF                ; 62
        bne .lh_lineA           ; 65
        IF >.lh_lineA != >*
            ECHO "RideKern Lower Horizon crosses page!"
            ERR
        ENDIF

        ; ----------------------------------------------------------
        ; ZONE 4: WIDE SCROLLING BIOME GROUND (21 lines: #89..#109)
        ;       + FOREGROUND REPOSITION       ( 5 lines: #110..#114)
        ; ----------------------------------------------------------
        sta WSYNC               ; #89
        ldx rd_gnd
        lda GndC0,x
        sta COLUBK              ; HBLANK (zero horizon seam!)
        sta rd_bk
        lda #0
        sta GRP0
        sta GRP1
        sta PF0
        sta PF1
        sta PF2
        sta rd_pf1
        sta rd_pf2
        lda #1                  ; reflected PF for open-range scrub
        sta CTRLPF
        lda ScrubC,x
        sta COLUPF
        ldy #19                 ; y = 19 down to 0 -> 20 WSYNCs (#90..#109)!
        jmp .ug_loop

        ALIGN 64
.ug_loop
        sta WSYNC               ; 0
        lda rd_bk               ; 3
        sta COLUBK              ; 6   HBLANK
        lda rd_pf1              ; 9
        sta PF1                 ; 12  HBLANK
        lda rd_pf2              ; 15
        sta PF2                 ; 18  HBLANK
        dey                     ; 20
        bmi .ug_done            ; 22/23
        lda UpperGndZ,y         ; 26
        clc                     ; 28
        adc rd_scr              ; 31
        sta rd_row              ; 34
        and #$0F                ; 36
        tax                     ; 38
        lda ScrubPF1,x          ; 42
        sta rd_pf1              ; 45
        lda ScrubPF2,x          ; 49
        sta rd_pf2              ; 52
        ldx rd_gnd              ; 55
        bit rd_row              ; 58
        bvs .ug_1               ; 60/61
        lda GndC0,x             ; 64
        sta rd_bk               ; 67
        jmp .ug_loop            ; 70 -> sta WSYNC at 70 (halts 73 <= 76!)
.ug_1   lda GndC1,x             ; 65
        sta rd_bk               ; 68
        jmp .ug_loop            ; 71 -> sta WSYNC at 71 (halts 74 <= 76!)
        IF >.ug_loop != >*
            ECHO "RideKern Upper Ground crosses page!"
            ERR
        ENDIF

.ug_done
        ; --- Foreground Reposition (5 lines: #110..#114) ---
        sta WSYNC               ; #110
        lda #0
        sta PF1
        sta PF2
        ldx rd_gnd
        lda GndC1,x
        sta COLUBK
        lda #$05                ; 2x width sprites (16px each)
        sta NUSIZ0
        sta NUSIZ1

        lda #64
        bit gflags
        bpl .fg_x0
        lda #52
.fg_x0  ldx #0
        jsr PosObject           ; #111
        lda #80
        bit gflags
        bpl .fg_x1
        lda #92
.fg_x1  ldx #1
        jsr PosObject           ; #112

        sta WSYNC               ; #113
        sta HMOVE               ; 3
        ldy #17                 ; 5
        ldx rd_gnd              ; 8
        lda GndC0,x             ; 12
        sta rd_bk               ; 15
        lda #0                  ; 17
        sta rd_g0               ; 20
        sta rd_g1               ; 23
        sta rd_c0               ; 26
        sta rd_c1               ; 29 (>= 24 cycles -> safe HMCLR!)
        sta HMCLR               ; 32

        sta WSYNC               ; #114: preload Foreground row 17 (<= 48 cycles in BOTH modes!)
        bit gflags
        bmi .fg_pre_done
        lda rd_scr
        and #$08
        bne .fg_pre_b
        lda Horse0A+17
        sta rd_g0
        lda Horse1A+17
        sta rd_g1
        jmp .fg_pre_c
.fg_pre_b
        lda Horse0B+17
        sta rd_g0
        lda Horse1B+17
        sta rd_g1
.fg_pre_c
        lda HorseColDay+17
        ldx rd_sky
        cpx #11
        bcc .fg_pre_cs
        lda HorseColNgt+17
.fg_pre_cs
        sta rd_c0
        sta rd_c1
.fg_pre_done

        ; ----------------------------------------------------------
        ; ZONE 5: FOREGROUND — HORSE & RIDER or NIGHT CAMPFIRE
        ; 18 rows (y = 17..0) x 2 lines = 36 lines (#115..#150)
        ; ----------------------------------------------------------
.fg_loop
        sta WSYNC               ; Line A
        lda rd_bk               ; 3
        sta COLUBK              ; 6   HBLANK
        lda rd_g0               ; 9
        sta GRP0                ; 12  HBLANK
        lda rd_g1               ; 15
        sta GRP1                ; 18  HBLANK
        lda rd_c0               ; 21
        sta COLUP0              ; 24
        lda rd_c1               ; 27
        sta COLUP1              ; 30

        bit gflags
        bmi .fg_camp_gnd
        lda FgGndZ,y
        clc
        adc rd_scr
        and #$40
        ldx rd_gnd
        bne .fg_gb
        lda GndC0,x
        jmp .fg_gs
.fg_gb  lda GndC1,x
        jmp .fg_gs
.fg_camp_gnd
        cpy #12
        bcs .fg_cg_far
        lda frame
        and #$04
        bne .fg_cg_hi
        lda #$28
        jmp .fg_gs
.fg_cg_hi
        lda #$2A
        jmp .fg_gs
.fg_cg_far
        ldx rd_gnd
        lda GndC1,x
.fg_gs  sta rd_bk

        sta WSYNC               ; Line B
        dey
        bmi .fg_done
        bit gflags
        bmi .fg_ld_camp
        lda rd_scr
        and #$08
        bne .fg_hb
        lda Horse0A,y
        sta rd_g0
        lda Horse1A,y
        sta rd_g1
        jmp .fg_hc
.fg_hb  lda Horse0B,y
        sta rd_g0
        lda Horse1B,y
        sta rd_g1
.fg_hc  lda rd_sky
        cmp #11
        bcs .fg_hngt
        lda HorseColDay,y
        sta rd_c0
        sta rd_c1
        jmp .fg_loop
.fg_hngt
        lda HorseColNgt,y
        sta rd_c0
        sta rd_c1
        jmp .fg_loop

.fg_ld_camp
        lda CampRider,y
        sta rd_g0
        lda CampRiderCol,y
        sta rd_c0
        lda CampFireCol,y
        sta rd_c1
        lda frame
        and #$08
        bne .fg_fb
        lda CampFireA,y
        sta rd_g1
        jmp .fg_loop
.fg_fb  lda CampFireB,y
        sta rd_g1
        jmp .fg_loop

.fg_done
        ; ----------------------------------------------------------
        ; ZONE 6: COLOUR COMPASS NEEDLE + WATER / STAMINA GAUGES
        ; 18 lines (#151..#168)
        ; ----------------------------------------------------------
        sta WSYNC               ; #151: clean black divider (HBLANK -> zero seam!)
        lda #0
        sta COLUBK
        sta GRP0
        sta GRP1
        sta PF0
        sta PF1
        sta PF2
        sta CTRLPF              ; non-reflected PF for split gauges!
        sta NUSIZ0
        sta NUSIZ1
        sta WSYNC               ; #152

        ; Position P0 gold compass needle: X = 16 + ((az + 128) >> 1) -> N=80 (center)!
        lda az
        clc
        adc #128
        lsr
        clc
        adc #16
        ldx #0
        jsr PosObject           ; 2 WSYNCs
        sta WSYNC
        sta HMOVE
        lda #$1E                ; bright frontier gold compass needle
        sta COLUP0
        lda #$24                ; subtle warm bronze compass rule
        sta COLUPF
        sta WSYNC
        sta HMCLR               ; (no extra blank line -> exact line count!)

        ; Compass strip (3 lines: #157..#159)
        sta WSYNC               ; #157: top of needle
        lda #$18
        sta GRP0
        sta WSYNC               ; #158: needle + subtle horizon compass track (N/E/S/W notches!)
        lda #$3C
        sta GRP0
        lda #$00
        sta PF0
        lda #$81                ; W / center-left tick
        sta PF1
        lda #$80                ; N center notch!
        sta PF2
        sta WSYNC               ; #159: bottom of needle
        lda #$18
        sta GRP0
        lda #0
        sta PF1
        sta PF2

        ; Spacer (2 lines: #160..#161)
        sta WSYNC               ; #160
        lda #0
        sta GRP0
        sta WSYNC               ; #161

        ; Water (left, cool cyan $9C) & Stamina (right, warm gold $1E) bars!
        ; 4 solid gauge lines (#162..#165) + 1 clear (#166) = 5 lines!
        ldy #4
.gbar   sta WSYNC               ; cycle 0
        lda #$9C                ; 2   cyan water bar (left)
        sta COLUPF              ; 5   HBLANK
        lda rd_cmp_l            ; 8
        sta PF1                 ; 11  left PF1 (cols 4..11)
        lda #0                  ; 13
        sta PF0                 ; 16
        sta PF2                 ; 19
        ; Wait to mid-screen (cycle ~38) for right-side gold stamina bar!
        jsr Return              ; 31
        nop                     ; 33
        nop                     ; 35
        lda #$1E                ; 37  warm gold stamina bar (right)
        sta COLUPF              ; 40  SAFE mid-screen split!
        lda rd_cmp_r            ; 43
        sta PF1                 ; 46  right PF1 (cols 24..31, window 39..54 SAFE!)
        dey                     ; 48
        bne .gbar               ; 51  (#162..#165)

        sta WSYNC               ; #166: clear gauge PF
        lda #0
        sta PF1
        sta WSYNC               ; #167
        sta WSYNC               ; #168

        ; ----------------------------------------------------------
        ; ZONE 7: SOLID 60FPS 48-PIXEL GOLD STATUS BANNER
        ; ----------------------------------------------------------
        lda #$1E                ; warm frontier gold text
        ldx rd_mtmr
        beq .b_col
        lda #$2E                ; bright amber alert when event message is showing!
.b_col  jsr Ban48Prep           ; 6 WSYNCs
        sta WSYNC
        jsr Ban48Draw           ; 11 WSYNCs — 100% solid 60fps 48-pixel text!
        ldy #5
.b_end  sta WSYNC               ; bottom black pad -> locks frame at exact 262!
        dey
        bne .b_end

        jmp ColorOverscan
