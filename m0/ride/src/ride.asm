; Last Spur, M0-1 test ROM: The Horizon Ride (SPEC.md, "M0: three test ROMs first").
;
; Plain 4K NTSC cartridge (262 scanlines locked). Proves:
;   1. Smooth 16-phase NTSC day -> dusk -> starry night -> dawn sky bands.
;   2. Scrolling 3D perspective desert ground + open-range scrub.
;   3. Smooth 1-pixel panning of horizon landmarks (Red Rock Mesa, Camp Smoke
;      Plume, Redwater Water Tower) across 8 compass headings + 40-column
;      asymmetrical panning distant mountain ridge, at 60fps with zero flicker.
;   4. Riding toward a centred landmark grows it smoothly through 4 scales.
;   5. Multi-colour foreground Horse & Rider (4-frame gallop + turn lean).
;   6. Night Camp mode in the SAME kernel: ground stops, crackling 4-frame
;      campfire + seated rider + flickering firelight glow under the stars.
;
; Controls:
;   Left / Right : pan horizon smoothly across 360 deg (8 compass headings)
;   Up           : ride forward (scrolls ground, gallops, approaches centred
;                  landmark, advances day/night clock)
;   Down         : back away from centred landmark
;   Fire         : toggle Camp mode (halt horse, light campfire)
;   Select       : step time of day immediately (Noon -> Sunset -> Night -> Dawn)

        processor 6502
        include "vcs.h"

XFIX            = 8             ; Pos loop lands 8 clocks left (matches Long Haul)
LM_COUNT        = 3             ; 0=Mesa (N), 1=Smoke (ESE), 2=Water Tower (WSW)

; ------------------------------------------------------------------ RAM ($80-$FF)
        SEG.U vars
        ORG $80

; Persistent world / input state
frame           ds 1            ; frame counter
az              ds 1            ; compass azimuth 0..255 (0=N, 64=E, 128=S, 192=W)
tod_lo          ds 1            ; sub-step for time-of-day clock
tod_hi          ds 1            ; low nibble (0..15) = sky phase
camp            ds 1            ; 0 = riding, 1 = camp mode
scroll          ds 1            ; ground scroll phase
stride          ds 1            ; horse gallop sub-counter
lean            ds 1            ; rider horizontal turn lean (signed -4..+4)
fire_prev       ds 1            ; previous frame INPT4 bit 7
sel_prev        ds 1            ; previous frame SWCHB bit 1
approach        ds LM_COUNT     ; approach distance 0..255 per landmark

; Per-frame sky & environment state
sky_idx         ds 1            ; 0..15
light_tier      ds 1            ; 0=Day, 1=Sunset/Dawn, 2=Night
is_night        ds 1            ; non-zero when light_tier == 2
sun_band        ds 1            ; 0..8 (9 = hidden)
sun_x           ds 1            ; celestial body X (12..144)
sun_col         ds 1            ; COLUPF for sun/moon
star0_x         ds 1            ; M0 star X
star1_x         ds 1            ; M1 star X
gnd_c0          ds 1            ; ground alternating colour A
gnd_c1          ds 1            ; ground alternating colour B
scrub_c         ds 1            ; ground scrub COLUPF
ridge_c         ds 1            ; distant ridge COLUPF
horiz_hi        ds 1            ; upper horizon sky colour
horiz_lo        ds 1            ; lower horizon sky colour

; Active horizon landmarks (up to 2 visible simultaneously, zero flicker)
l0_x            ds 1            ; P0 X (0 = hidden)
l1_x            ds 1            ; P1 X (0 = hidden)
l0_ns           ds 1            ; NUSIZ0 for landmark 0
l1_ns           ds 1            ; NUSIZ1 for landmark 1
l0_gfx          ds 2            ; pointer to 16-byte landmark 0 sprite
l1_gfx          ds 2            ; pointer to 16-byte landmark 1 sprite
l0_col          ds 2            ; pointer to 16-byte landmark 0 colour table
l1_col          ds 2            ; pointer to 16-byte landmark 1 colour table
center_lm       ds 1            ; index 0..2 of centred landmark, or $FF if none
center_app      ds 1            ; approach value of centred landmark (for HUD)

; Foreground (Horse & Rider OR Seated Rider & Campfire)
fg0_x           ds 1            ; P0 X in foreground
fg1_x           ds 1            ; P1 X in foreground
fg0_gfx         ds 2            ; 20-byte foreground P0 sprite
fg1_gfx         ds 2            ; 20-byte foreground P1 sprite
fg0_col         ds 2            ; 20-byte foreground P0 colour
fg1_col         ds 2            ; 20-byte foreground P1 colour

; Distant 40-column panning ridge (3 tiers x 6 PF bytes = 18 bytes)
rl0             ds 3            ; left  PF0 for tiers 0,1,2
rl1             ds 3            ; left  PF1
rl2             ds 3            ; left  PF2
rr0             ds 3            ; right PF0
rr1             ds 3            ; right PF1
rr2             ds 3            ; right PF2

; Bottom compass tape (6 bytes: PF0..PF2 left, PF0..PF2 right)
cmp_pf          ds 6
pf_tmp          ds 6            ; scratch output for Pack40ToBuf (never clobbers cmp_pf!)

; Kernel & helper scratch
row             ds 1
zp_g0           ds 1
zp_g1           ds 1
zp_c0           ds 1
zp_c1           ds 1
zp_bk           ds 1
zp_pf1          ds 1
zp_pf2          ds 1
tmp             ds 1
tmp2            ds 1
tmp3            ds 1
tmp4            ds 1
src_ptr         ds 2
pack_buf        ds 5            ; 40-bit temporary shift buffer

        ECHO "RAM used:", [* - $80]d, "of 128"

; ------------------------------------------------------------------ CODE
        SEG code
        ORG $F000

Start   sei
        cld
        ldx #0
        txa
.clr    dex
        txs
        pha
        bne .clr

        lda #$80
        sta fire_prev
        lda #$02
        sta sel_prev

        ; Start looking slightly left of North (Mesa in view), bright noon,
        ; all three landmarks visible at Far distance.
        lda #246                ; az = -10 -> Mesa just right of centre
        sta az
        lda #24
        sta approach+0
        sta approach+1
        sta approach+2
        lda #0
        sta tod_hi
        sta tod_lo
        sta camp

        jsr PrepSkyAndLandmarks
        jsr PackAllRidges
        jsr PackCompass

; ================================================================== FRAME
Frame   lda #2
        sta VBLANK
        sta VSYNC
        sta WSYNC
        sta WSYNC
        sta WSYNC
        lda #0
        sta VSYNC

        ; VBLANK = 37 scanlines (~2812 cycles). 44 * 64 = 2816 cycles.
        lda #44
        sta TIM64T

        inc frame

        ; Position Upper Sky & Horizon objects ONCE during VBLANK
        ; (zero mid-screen HMOVE anywhere in Sky or Horizon!)
        lda #0
        sta GRP0
        sta GRP1
        sta PF0
        sta PF1
        sta PF2
        sta ENAM0
        sta ENAM1
        sta ENABL
        sta AUDV0
        sta AUDV1

        ; Position P0 (Landmark 0)
        lda l0_x
        bne .pos_l0
        lda #80
.pos_l0 ldx #0
        jsr Pos

        ; Position P1 (Landmark 1)
        lda l1_x
        bne .pos_l1
        lda #80
.pos_l1 ldx #1
        jsr Pos

        ; Position M0 (Night star 0)
        lda star0_x
        ldx #2
        jsr Pos

        ; Position M1 (Night star 1)
        lda star1_x
        ldx #3
        jsr Pos

        ; Position BL (Sun / Moon)
        lda sun_x
        ldx #4
        jsr Pos

        sta WSYNC
        sta HMOVE

        ; Prepare foreground & ridge tiers 0..1 during remaining VBLANK
        ; (Tier 2 & Compass run in Overscan so both have plenty of headroom!)
        jsr PrepForeground
        jsr PackRidge01

        ; Set Sky initial colours for Stars (M0/M1 use COLUP0/COLUP1)
        lda #$0E
        sta COLUP0
        lda #$0C
        sta COLUP1
        lda sun_col
        sta COLUPF
        lda #$00
        sta NUSIZ0              ; M0 = 1 clock (crisp star)
        sta NUSIZ1              ; M1 = 1 clock
        lda #$01                ; reflected PF for night stars
        sta CTRLPF

.vbw    lda INTIM
        bne .vbw
        sta WSYNC               ; end of VBLANK -> visible line 0, cycle 0
        sta HMCLR
        lda #0
        sta VBLANK

; ================================================================== KERNEL
; 192 visible scanlines exact:
;   Zone 1: Upper Sky          (72 lines: 9 bands x 8 lines)
;   Zone 2: Upper Horizon      (20 lines: 10 rows x 2 lines)
;   Zone 3: Lower Horizon+Ridge(12 lines: 6 rows x 2 lines)
;   Zone 4: Upper Ground+Pos   (36 lines: 30 ground + 6 reposition)
;   Zone 5: Foreground         (40 lines: 20 rows x 2 lines)
;   Zone 6: Bottom Compass Bar (12 lines)
;   Total: 72 + 20 + 12 + 36 + 40 + 12 = 192 scanlines.
; ==================================================================

; ------------------------------------------------------------------
; ZONE 1: UPPER SKY (72 scanlines = 9 bands x 8 lines, lines 0..71)
; ------------------------------------------------------------------
        ldx sky_idx
        lda SkyB0,x
        sta COLUBK
        lda #0
        jsr DrawSkyBand
        ldx sky_idx
        lda SkyB1,x
        sta COLUBK
        lda #1
        jsr DrawSkyBand
        ldx sky_idx
        lda SkyB2,x
        sta COLUBK
        lda #2
        jsr DrawSkyBand
        ldx sky_idx
        lda SkyB3,x
        sta COLUBK
        lda #3
        jsr DrawSkyBand
        ldx sky_idx
        lda SkyB4,x
        sta COLUBK
        lda #4
        jsr DrawSkyBand
        ldx sky_idx
        lda SkyB5,x
        sta COLUBK
        lda #5
        jsr DrawSkyBand
        ldx sky_idx
        lda SkyB6,x
        sta COLUBK
        lda #6
        jsr DrawSkyBand
        ldx sky_idx
        lda SkyB7,x
        sta COLUBK
        lda #7
        jsr DrawSkyBand
        ldx sky_idx
        lda SkyB8,x
        sta COLUBK
        lda #8
        jsr DrawSkyBand

; ------------------------------------------------------------------
; ZONE 2: UPPER HORIZON (20 scanlines = 10 rows x 2 lines, lines 72..91)
; Cycle 0 of line 72 starts right here!
; ------------------------------------------------------------------
        lda horiz_hi
        sta COLUBK
        lda #0
        sta ENABL
        sta ENAM0
        sta ENAM1
        sta PF0
        sta PF1
        sta PF2
        sta CTRLPF              ; non-reflected PF, players in front of PF
        lda ridge_c
        sta COLUPF              ; ready for Lower Horizon ridge
        lda l0_ns
        sta NUSIZ0
        lda l1_ns
        sta NUSIZ1

        ldy #15                 ; row 15 (top of 16-row landmarks)
        lda (l0_gfx),y
        sta zp_g0
        lda (l1_gfx),y
        sta zp_g1
        lda (l0_col),y
        sta zp_c0
        lda (l1_col),y
        sta zp_c1
        ; Notice: line 72 itself is row 15 Line A — we write GRP/COL right away
        ; (still before cycle 60, and row 15 of landmarks is mostly empty/top!).
        ; Actually let's do 9 rows + 1 clean setup or start loop cleanly:
        ; Even cleaner: let row 15 Line A be line 72 (all writes finish by ~48;
        ; row 15 is at top of sprite, and we can preload row 15 in band 8!).
        ; Wait: let's write GRP0/GRP1/COLUP0/COLUP1 right now on line 72 (cycles ~50)
        ; — row 15 is blank for Far/Mid/Near and tiny tip for Close, and line 73
        ; is identical! Even better, let's jump into .uh_lineA after setting up!
        lda zp_g0
        sta GRP0
        lda zp_g1
        sta GRP1
        lda zp_c0
        sta COLUP0
        lda zp_c1
        sta COLUP1
        jmp .uh_lineB_entry

        ALIGN 64
.uh_lineA                       ; cycles from WSYNC:
        sta WSYNC               ; 0
        lda zp_g0               ; 3
        sta GRP0                ; 6   HBLANK
        lda zp_g1               ; 9
        sta GRP1                ; 12  HBLANK
        lda zp_c0               ; 15
        sta COLUP0              ; 18  HBLANK
        lda zp_c1               ; 21
        sta COLUP1              ; 24  safe for X >= 12!
.uh_lineB_entry
        sta WSYNC               ; Line B of row Y (finishes Line A!)
        cpy #11                 ; shift sky band in HBLANK of row 11 Line B!
        bne .uh_no_bk
        lda horiz_lo
        sta COLUBK              ; lands at cycle 11 (HBLANK — zero seam!)
.uh_no_bk
        dey                     ; next row (14 down to 5)
        lda (l0_gfx),y
        sta zp_g0
        lda (l1_gfx),y
        sta zp_g1
        lda (l0_col),y
        sta zp_c0
        lda (l1_col),y
        sta zp_c1
        cpy #5
        bne .uh_lineA
        IF >.uh_lineA != >*
            ECHO "Upper Horizon loop crosses page!"
            ERR
        ENDIF

; ------------------------------------------------------------------
; ZONE 3: LOWER HORIZON + 40-COL PANNING RIDGE (12 scanlines: lines 92..103)
; Entered on tail of row 6 Line B with Y = 5, zp_g0/zp_g1 = row 5 gfx!
; 6 rows (y = 5..0) x 2 lines = 12 scanlines. X = rtier (2,2,1,1,0,0).
; Every PF and GRP write hits its exact safe hardware window!
; ------------------------------------------------------------------
        sty row                 ; row = 5
        ldx #2                  ; rtier = 5 >> 1 = 2 (tallest ridge peaks)
        jmp .lh_lineA

        ALIGN 128
.lh_lineA                       ; cycle after WSYNC:
        sta WSYNC               ; 0
        lda rl0,x               ; 4
        sta PF0                 ; 7   left  PF0 (window 0..22)  SAFE
        lda zp_g0               ; 10
        sta GRP0                ; 13  HBLANK    (window 0..22)  SAFE
        lda zp_g1               ; 16
        sta GRP1                ; 19  HBLANK    (window 0..22)  SAFE
        lda rl1,x               ; 23
        sta PF1                 ; 26  left  PF1 (window 0..27)  SAFE
        lda rl2,x               ; 30
        sta PF2                 ; 33  left  PF2 (window 0..38)  SAFE
        lda rr0,x               ; 37
        sta PF0                 ; 40  right PF0 (window 28..49) SAFE
        lda rr1,x               ; 44
        sta PF1                 ; 47  right PF1 (window 39..54) SAFE
        lda rr2,x               ; 51
        sta PF2                 ; 54  right PF2 (window 50..65) SAFE
        ; Tail of Line A (cycles 54..73): fetch next row's P0 gfx
        ldy row                 ; 57
        dey                     ; 59
        sty row                 ; 62
        lda (l0_gfx),y          ; 67  (aligned 256B block -> always 5 cyc)
        sta zp_g0               ; 70
        sta WSYNC               ; 73 -> Line B cycle 0!

        ; Line B: refresh asymmetrical ridge & fetch next row's P1 gfx + rtier
        lda rl0,x               ; 4
        sta PF0                 ; 7   left  PF0 (0..22)  SAFE
        lda rl1,x               ; 11
        sta PF1                 ; 14  left  PF1 (0..27)  SAFE
        lda rl2,x               ; 18
        sta PF2                 ; 21  left  PF2 (0..38)  SAFE
        lda (l1_gfx),y          ; 26
        sta zp_g1               ; 29
        tya                     ; 31
        lsr                     ; 33
        sta tmp                 ; 36  next rtier = Y >> 1
        lda rr0,x               ; 40
        sta PF0                 ; 43  right PF0 (28..49) SAFE
        lda rr1,x               ; 47
        sta PF1                 ; 50  right PF1 (39..54) SAFE
        lda rr2,x               ; 54
        sta PF2                 ; 57  right PF2 (50..65) SAFE
        ldx tmp                 ; 60
        cpy #$FF                ; 62
        bne .lh_lineA           ; 65 (taken -> jumps to sta WSYNC at 68!)
        IF >.lh_lineA != >*
            ECHO "Lower Horizon loop crosses page!"
            ERR
        ENDIF

; ------------------------------------------------------------------
; ZONE 4: UPPER GROUND (30 lines) + FOREGROUND REPOSITION (6 lines)
; Lines 104..139 (36 scanlines exact).
; ------------------------------------------------------------------
        sta WSYNC               ; line 104, cycle 0
        lda gnd_c0
        sta COLUBK              ; cycle 6 (HBLANK — zero horizon seam!)
        lda #0
        sta GRP0
        sta GRP1
        sta PF0
        sta PF1
        sta PF2
        lda #1                  ; reflected PF for open-range scrub
        sta CTRLPF
        lda scrub_c
        sta COLUPF

        ; Precompute line 105 (y = 26) values on line 104
        ldy #26
        lda UpperGndZ,y
        clc
        adc scroll
        sta tmp
        and #$0F
        tax
        lda ScrubPF1,x
        sta zp_pf1
        lda ScrubPF2,x
        sta zp_pf2
        lda gnd_c0
        bit tmp
        bvc .ug_initS
        lda gnd_c1
.ug_initS
        sta zp_bk

        ; Loop runs 29 times (y = 28 down to 0) -> lines 105..133 (29 lines)
        ; Combined with line 104 = 30 scanlines of Upper Ground!
        ; Worst-case loop body: 69 cycles -> sta WSYNC at cycle 72 <= 76!
.ug_loop
        sta WSYNC               ; 0
        lda zp_bk               ; 3
        sta COLUBK              ; 6   HBLANK
        lda zp_pf1              ; 9
        sta PF1                 ; 12  HBLANK
        lda zp_pf2              ; 15
        sta PF2                 ; 18  HBLANK
        dey                     ; 20
        bmi .ug_done            ; 22/23
        lda UpperGndZ,y         ; 26
        clc                     ; 28
        adc scroll              ; 31
        sta tmp                 ; 34
        and #$0F                ; 36
        tax                     ; 38
        lda ScrubPF1,x          ; 42
        sta zp_pf1              ; 45
        lda ScrubPF2,x          ; 49
        sta zp_pf2              ; 52
        lda gnd_c0              ; 55
        bit tmp                 ; 58  V = bit 6 of (z + scroll)
        bvc .ug_s               ; 60/61
        lda gnd_c1              ; 63
.ug_s   sta zp_bk               ; 66
        jmp .ug_loop            ; 69 -> sta WSYNC at cycle 72 <= 76!
.ug_done
        ; Lines 134..139: 6 scanlines to reposition P0 & P1 for Foreground
        ; (Horse & Rider OR Seated Rider & Campfire). Only 1 HMOVE in frame!
        sta WSYNC               ; line 134
        lda #0
        sta PF1
        sta PF2
        lda gnd_c1
        sta COLUBK
        lda #$05                ; 2x width sprites for Foreground (16px wide)
        sta NUSIZ0
        sta NUSIZ1

        lda fg0_x
        ldx #0
        jsr Pos                 ; line 135 (Pos does 1 WSYNC)
        lda fg1_x
        ldx #1
        jsr Pos                 ; line 136 (Pos does 1 WSYNC)
        sta WSYNC               ; line 137
        sta HMOVE               ; single standard HMOVE on ground shadow!
        sta WSYNC               ; line 138
        sta HMCLR

        ; Preload row 19 of Foreground on lines 138..139
        ldy #19
        lda (fg0_gfx),y
        sta zp_g0
        lda (fg1_gfx),y
        sta zp_g1
        lda (fg0_col),y
        sta zp_c0
        lda (fg1_col),y
        sta zp_c1
        lda gnd_c0
        sta zp_bk
        sta WSYNC               ; line 139

; ------------------------------------------------------------------
; ZONE 5: FOREGROUND — HORSE & RIDER or CAMPFIRE & SEATED RIDER
; 20 rows x 2 lines = 40 scanlines (lines 140..179).
; Exact same kernel for both Riding and Camp mode!
; ------------------------------------------------------------------
.fg_loop
        sta WSYNC               ; Line A (row Y)
        lda zp_bk               ; 3
        sta COLUBK              ; 6   HBLANK
        lda zp_g0               ; 9
        sta GRP0                ; 12  HBLANK
        lda zp_g1               ; 15
        sta GRP1                ; 18  HBLANK
        lda zp_c0               ; 21
        sta COLUP0              ; 24  safe (fg0_x >= 50)
        lda zp_c1               ; 27
        sta COLUP1              ; 30  safe (fg1_x >= 50)

        ; Compute next row's ground colour (scrolling OR campfire glow!)
        lda camp
        bne .fg_camp_gnd
        lda FgGndZ,y
        clc
        adc scroll
        and #$40
        bne .fg_gb
        lda gnd_c0
        jmp .fg_gs
.fg_gb  lda gnd_c1
        jmp .fg_gs
.fg_camp_gnd
        ; In Camp mode: warm flickering amber firelight glow around the campfire!
        cpy #12
        bcs .fg_cg_far
        lda frame
        and #$04
        bne .fg_cg_hi
        lda #$28                ; warm amber firelight glow (dark rider & logs pop!)
        jmp .fg_gs
.fg_cg_hi
        lda #$2A                ; brighter firelight flicker
        jmp .fg_gs
.fg_cg_far
        lda gnd_c1
.fg_gs  sta zp_bk

        sta WSYNC               ; Line B (row Y)
        dey
        bmi .fg_done
        lda (fg0_gfx),y
        sta zp_g0
        lda (fg1_gfx),y
        sta zp_g1
        lda (fg0_col),y
        sta zp_c0
        lda (fg1_col),y
        sta zp_c1
        jmp .fg_loop
.fg_done

; ------------------------------------------------------------------
; ZONE 6: BOTTOM COMPASS & APPROACH STRIP (12 scanlines: lines 180..191)
; Pure Playfield (zero HMOVE!). Shows 360-deg scrolling compass ticks,
; bright centre foresight notch (lights gold on centred landmark),
; and approach / camp status bar.
; ------------------------------------------------------------------
        sta WSYNC               ; line 180: crisp black divider
        lda #0
        sta GRP0
        sta GRP1
        sta PF0
        sta PF1
        sta PF2
        sta COLUBK
        sta CTRLPF              ; non-reflected 40-col for compass tape

        ; Lines 181..182 (2 lines): centre foresight pip (gold if landmark centred!)
        lda #$08                ; dim silver
        ldx center_lm
        bmi .cmp_c0
        lda #$1E                ; bright gold: landmark lined up!
.cmp_c0 sta COLUPF
        ldx #2
.cmp_top
        sta WSYNC               ; lines 181, 182
        lda #0
        sta PF0
        sta PF1
        lda #$80                ; left PF2 bit 7 = pixel 76..79 (centre-left)
        sta PF2
        nop
        nop
        nop
        nop
        nop
        nop
        lda #$10                ; right PF0 bit 4 = pixel 80..83 (centre-right)
        sta PF0
        lda #0
        sta PF1
        sta PF2
        dex
        bne .cmp_top

        ; Lines 183..186 (4 lines): 40-col scrolling compass tick tape!
        lda #$2A                ; warm brass ticks
        sta COLUPF
        lda #$10                ; dark saddle leather background
        sta COLUBK
        ldx #4
.cmp_tape
        sta WSYNC               ; lines 183, 184, 185, 186
        lda cmp_pf+0            ; 3
        sta PF0                 ; 6   left PF0 (0..22)
        lda cmp_pf+1            ; 9
        sta PF1                 ; 12  left PF1 (0..27)
        lda cmp_pf+2            ; 15
        sta PF2                 ; 18  left PF2 (0..38)
        nop                     ; 20
        nop                     ; 22
        nop                     ; 24
        nop                     ; 26
        nop                     ; 28
        lda cmp_pf+3            ; 31
        sta PF0                 ; 34  right PF0 (28..49)
        lda cmp_pf+4            ; 37
        sta PF1                 ; 40  right PF1 (39..54)
        nop                     ; 42
        nop                     ; 44
        nop                     ; 46
        lda cmp_pf+5            ; 49
        sta PF2                 ; 52  right PF2 (50..65)
        dex
        bne .cmp_tape

        ; Line 187: crisp 1-line divider; Lines 188..189: Approach / Camp bar!
        sta WSYNC               ; line 187: clear compass tape cleanly in HBLANK
        lda #0
        sta PF0
        sta PF1
        sta PF2
        sta COLUBK
        lda #1                  ; reflected PF
        sta CTRLPF
        lda camp
        bne .bar_camp
        lda center_app
        lsr
        lsr
        lsr
        lsr
        lsr                     ; 0..7 approach bars
        tax
        lda BarPF1,x
        sta zp_pf1
        lda BarPF2,x
        sta zp_pf2
        lda #$3A                ; warm terracotta/gold approach bar
        jmp .bar_draw
.bar_camp
        lda #$FF
        sta zp_pf1
        lda #$FF
        sta zp_pf2
        lda #$2A                ; steady warm campfire bar
.bar_draw
        sta COLUPF
        ldx #3
.bar_lp sta WSYNC               ; lines 188, 189, 190
        lda zp_pf1
        sta PF1
        lda zp_pf2
        sta PF2
        dex
        bne .bar_lp

        ; Line 191: clean black bottom border
        sta WSYNC               ; line 191
        lda #0
        sta PF0
        sta PF1
        sta PF2
        sta COLUBK

; ================================================================== OVERSCAN
; 30 scanlines (~2280 cycles). 36 * 64 = 2304 cycles -> exact 262 lines!
        sta WSYNC               ; end of line 191 -> start of Overscan
        lda #2
        sta VBLANK
        lda #36
        sta TIM64T

        jsr ReadInput
        jsr UpdateWorld
        jsr PrepSkyAndLandmarks
        jsr PackRidge2
        jsr PackCompass

.ovw    lda INTIM
        bne .ovw
        sta WSYNC
        jmp Frame

; ================================================================== SUBROUTINES

; ------------------------------------------------------------------
; DrawSkyBand: A = band index (0..8). Draws exactly 8 scanlines!
; Renders rounded Sun/Moon disc in BL (4px -> 8px -> 4px), twinkling
; night stars in M0/M1 and subtle PF constellations when is_night != 0.
; ------------------------------------------------------------------
        SUBROUTINE
DrawSkyBand
        sta tmp                 ; band index (0..8)
        cmp sun_band
        beq .has_sun

        ; No sun/moon in this band: maybe night stars!
        lda is_night
        beq .plain_band

        ; Night star band: M0 on bands 1,4; M1 on bands 2,5; PF on 1..6
        ldy tmp
        lda #0
        sta ENABL
        ; Line 0: maybe M0 star (2 lines)
        lda tmp
        cmp #1
        beq .m0_on
        cmp #4
        beq .m0_on
        lda #0
        jmp .m0_set
.m0_on  lda frame
        and #$18                ; gentle star twinkle
        beq .m0_dim
        lda #2
        jmp .m0_set
.m0_dim lda #2
.m0_set sta ENAM0
        sta WSYNC               ; line 0
        sta WSYNC               ; line 1
        lda #0
        sta ENAM0
        ; Line 2: subtle PF constellation star (1 scanline)
        lda NightStarPF1,y
        sta PF1
        lda NightStarPF2,y
        sta PF2
        sta WSYNC               ; line 2
        lda #0
        sta PF1
        sta PF2
        sta WSYNC               ; line 3
        ; Line 4-5: maybe M1 star
        lda tmp
        cmp #2
        beq .m1_on
        cmp #5
        beq .m1_on
        lda #0
        jmp .m1_set
.m1_on  lda #2
.m1_set sta ENAM1
        sta WSYNC               ; line 4
        sta WSYNC               ; line 5
        lda #0
        sta ENAM1
        sta WSYNC               ; line 6
        sta WSYNC               ; line 7
        rts

.plain_band
        lda #0
        sta ENABL
        sta ENAM0
        sta ENAM1
        sta PF1
        sta PF2
        ldy #8
.pb_lp  sta WSYNC
        dey
        bne .pb_lp
        rts

.has_sun
        ; Draw crisp Sun / Moon disc in BL (4-clock width x 6 lines = ~8x6 square/round on TV!)
        lda #0
        sta ENAM0
        sta ENAM1
        sta PF1
        sta PF2
        sta ENABL
        sta WSYNC               ; line 0 (blank above disc)
        lda #$21                ; 4-clock ball (uniform width -> clean disc!)
        sta CTRLPF
        lda #2
        sta ENABL
        sta WSYNC               ; line 1
        sta WSYNC               ; line 2
        sta WSYNC               ; line 3
        sta WSYNC               ; line 4
        sta WSYNC               ; line 5
        sta WSYNC               ; line 6
        lda #0
        sta ENABL
        sta WSYNC               ; line 7 (blank below disc)
        rts

; ------------------------------------------------------------------
; Pos: A = x (0..159), X = object (0 P0, 1 P1, 2 M0, 3 M1, 4 BL).
; Consumes 1 scanline (1 WSYNC).
; ------------------------------------------------------------------
        SUBROUTINE
Pos     clc
        adc #XFIX
        sec
        sta WSYNC
.d      sbc #15
        bcs .d
        IF >.d != >*
            ECHO "Pos loop crosses a page!"
            ERR
        ENDIF
        eor #7
        asl
        asl
        asl
        asl
        sta HMP0,x
        sta RESP0,x
        rts

; ------------------------------------------------------------------
; ReadInput: joystick + fire (camp toggle) + select (step time of day)
; ------------------------------------------------------------------
        SUBROUTINE
ReadInput
        ; Fire button (INPT4 bit 7 active low): edge toggles Camp mode
        lda INPT4
        and #$80
        cmp fire_prev
        beq .no_fire
        sta fire_prev
        cmp #0
        bne .no_fire
        lda camp
        eor #1
        sta camp
        lda #0
        sta lean
.no_fire

        ; SELECT switch (SWCHB bit 1 active low): edge advances time of day
        lda SWCHB
        and #$02
        cmp sel_prev
        beq .no_sel
        sta sel_prev
        cmp #0
        bne .no_sel
        inc tod_hi
        lda #0
        sta tod_lo
.no_sel

        ; Joystick Left / Right: pan horizon smoothly!
        ; (Allowed in both Riding and Camp so you can look around camp too)
        lda SWCHA
        asl                     ; bit 7 (Right) -> Carry (0 = pressed)
        bcs .chk_left
        ; Turn RIGHT: increment azimuth every frame (smooth 1px pan!)
        inc az
        lda camp
        bne .lr_done
        lda lean
        clc
        adc #1
        cmp #5
        bpl .lr_done
        sta lean
        jmp .lr_done
.chk_left
        asl                     ; bit 6 (Left) -> Carry (0 = pressed)
        bcs .no_lr
        dec az
        lda camp
        bne .lr_done
        lda lean
        sec
        sbc #1
        cmp #$FC                ; -4
        bmi .lr_done
        sta lean
        jmp .lr_done
.no_lr
        ; Decay lean back toward 0 when stick centred
        lda lean
        beq .lr_done
        bmi .lean_neg
        dec lean
        jmp .lr_done
.lean_neg
        inc lean
.lr_done

        ; Joystick Up / Down (only when riding, not in Camp)
        lda camp
        bne .ud_done
        lda SWCHA
        and #$10                ; Up active low
        bne .chk_down

        ; Riding forward! Scroll ground, gallop stride, advance approach & clock
        lda scroll
        sec
        sbc #10                 ; ground rushes toward rider!
        sta scroll
        inc stride
        inc stride
        ; Advance time of day faster while riding
        lda tod_lo
        clc
        adc #2
        sta tod_lo
        bcc .app_up
        inc tod_hi
.app_up
        ; If a landmark is centred, approach it (grows Far->Mid->Near->Close!)
        ldx center_lm
        bmi .ud_done
        lda approach,x
        cmp #250
        bcs .ud_done
        clc
        adc #2
        sta approach,x
        jmp .ud_done

.chk_down
        lda SWCHA
        and #$20                ; Down active low
        bne .ud_done
        ; Rein back / back away from centred landmark
        ldx center_lm
        bmi .ud_done
        lda approach,x
        cmp #6
        bcc .ud_done
        sec
        sbc #2
        sta approach,x
.ud_done
        rts

; ------------------------------------------------------------------
; UpdateWorld: gentle automatic time progression + idle animation
; ------------------------------------------------------------------
        SUBROUTINE
UpdateWorld
        ; Slow natural clock tick (~60 sec full day/night cycle even standing still;
        ; riding forward runs ~3x faster; SELECT steps phases immediately).
        lda frame
        and #$03
        bne .uw_done
        inc tod_lo
        bne .uw_done
        inc tod_hi
.uw_done
        rts

; ------------------------------------------------------------------
; PrepSkyAndLandmarks:
;   - Resolves sky_idx, light_tier, is_night, sun/moon/star X positions
;   - Scans all 3 landmarks, finds up to 2 inside the forward FOV
;     (signed delta in -56..+55 -> X in 16..120), assigns to P0 and P1
;     with zero flicker, selects scale (Far/Mid/Near/Close) and smoke anim!
; ------------------------------------------------------------------
        SUBROUTINE
PrepSkyAndLandmarks
        lda tod_hi
        and #$0F
        sta sky_idx
        tax

        lda LightTier,x
        sta light_tier
        cmp #2
        beq .night_yes
        lda #0
        jmp .night_set
.night_yes
        lda #1
.night_set
        sta is_night

        lda SkyHorizHi,x
        sta horiz_hi
        lda SkyHorizLo,x
        sta horiz_lo
        lda GndColA,x
        sta gnd_c0
        lda GndColB,x
        sta gnd_c1
        lda ScrubCol,x
        sta scrub_c
        lda RidgeCol,x
        sta ridge_c
        lda SunCol,x
        sta sun_col
        lda SunBand,x
        sta sun_band

        ; Sun/Moon azimuth: arcs from East (64) at dawn to West (192) at dusk
        ; Moon sits in northern/southern night sky around az=16 so it's visible!
        lda is_night
        bne .moon_az
        ; Sun azimuth = 64 + sky_idx * 16 (rough solar arc)
        lda sky_idx
        asl
        asl
        asl
        asl
        clc
        adc #64
        jmp .cel_pos
.moon_az
        lda #248                ; Moon hangs near North-Northwest over the Mesa!
.cel_pos
        sec
        sbc az                  ; signed delta (-128..+127)
        cmp #64
        bcc .cel_in_pos
        cmp #$C0                ; -64
        bcs .cel_in_neg
        ; Outside FOV -> hide sun/moon
        lda #9
        sta sun_band
        lda #80
        sta sun_x
        jmp .stars_pos
.cel_in_pos
.cel_in_neg
        clc
        adc #76                 ; centre at X=76 (8px ball -> 76..84)
        sta sun_x

.stars_pos
        ; Stars pan smoothly with azimuth!
        lda #40
        sec
        sbc az
        and #$7F
        clc
        adc #16
        sta star0_x
        lda #150
        sec
        sbc az
        and #$7F
        clc
        adc #16
        sta star1_x

        ; ---- Assign up to 2 visible landmarks to P0 and P1 ----
        lda #0
        sta l0_x
        sta l1_x
        sta l0_ns
        sta l1_ns
        sta center_app
        lda #<Blank16
        sta l0_gfx
        sta l1_gfx
        lda #>Blank16
        sta l0_gfx+1
        sta l1_gfx+1
        lda #<MesaColDay
        sta l0_col
        sta l1_col
        lda #>MesaColDay
        sta l0_col+1
        sta l1_col+1
        lda #$FF
        sta center_lm

        lda #0
        sta tmp3                ; slot counter: 0 -> P0, 1 -> P1
        ldx #0                  ; landmark index: 0=Mesa, 1=Smoke, 2=Tower
.lm_scan
        lda LmAz,x
        sec
        sbc az                  ; signed delta = LmAz[x] - az
        sta tmp                 ; save signed delta

        ; Check if landmark is within forward cone (-16..+15) for approach!
        clc
        adc #16
        cmp #32
        bcs .not_centered
        stx center_lm
        lda approach,x
        sta center_app
.not_centered

        ; Check if inside visible FOV: signed delta in -56..+55
        ; Equivalently: (delta + 56) < 112 (unsigned!)
        lda tmp
        clc
        adc #56
        cmp #112
        bcc .lm_in_fov
        jmp .lm_next            ; offscreen
.lm_in_fov

        ; Compute screen X = (delta + 80) - half_width[scale]
        ; Scale = approach[x] >> 6 (0..3)
        lda approach,x
        lsr
        lsr
        lsr
        lsr
        lsr
        lsr
        sta tmp2                ; scale 0..3

        ; Pick NUSIZ for this landmark & scale
        cpx #1
        beq .ns_smoke
        cpx #2
        beq .ns_tower
        ldy tmp2
        lda LmNusizMesa,y       ; Mesa: 1x/2x/4x/4x
        jmp .ns_done
.ns_smoke
        ldy tmp2
        lda LmNusizSmoke,y      ; Smoke: 1x/1x/2x/2x
        jmp .ns_done
.ns_tower
        ldy tmp2
        lda LmNusizTower,y      ; Water Tower: 1x/1x/2x/2x (tall, not squat!)
.ns_done
        sta tmp4                ; save NUSIZ

        ; Half-width: 4 for $00, 8 for $05, 16 for $07
        cmp #$07
        beq .hw16
        cmp #$05
        beq .hw8
        lda #4
        jmp .calc_x
.hw8    lda #8
        jmp .calc_x
.hw16   lda #16
.calc_x sta src_ptr             ; borrow src_ptr lo as half_width
        lda tmp
        clc
        adc #80
        sec
        sbc src_ptr
        ; Clamp to safe screen range [16..124] (zero wrap, zero HBLANK overrun!)
        cmp #16
        bcs .x_lo_ok
        lda #16
.x_lo_ok
        cmp #124
        bcc .x_hi_ok
        lda #124
.x_hi_ok
        sta src_ptr+1           ; save clamped X

        ; Compute gfx table index = lm_id * 4 + scale (+12 if Smoke & anim bit)
        txa
        asl
        asl
        clc
        adc tmp2
        cpx #1
        bne .gfx_idx_ok
        tay
        lda frame
        and #$10                ; animate smoke every 16 frames (~3.75 Hz)
        beq .smoke_a
        tya
        clc
        adc #8                  ; slots 4..7 -> 12..15 (SmokeFarB..SmokeCloseB)
        jmp .gfx_idx_ok
.smoke_a
        tya
.gfx_idx_ok
        tay                     ; Y = gfx pointer table index

        ; Compute colour table index = lm_id * 3 + light_tier
        stx tmp                 ; save X (lm_id)
        txa
        asl
        clc
        adc tmp                 ; lm_id * 3
        clc
        adc light_tier
        tax                     ; X = col pointer table index

        ; Store into slot 0 (P0) or slot 1 (P1)
        lda tmp3
        bne .fill_slot1

        ; Slot 0 -> P0
        lda src_ptr+1
        sta l0_x
        lda tmp4
        sta l0_ns
        lda LmGfxLo,y
        sta l0_gfx
        lda LmGfxHi,y
        sta l0_gfx+1
        lda LmColLo,x
        sta l0_col
        lda LmColHi,x
        sta l0_col+1
        inc tmp3
        jmp .lm_restore_x

.fill_slot1
        ; Slot 1 -> P1
        lda src_ptr+1
        sta l1_x
        lda tmp4
        sta l1_ns
        lda LmGfxLo,y
        sta l1_gfx
        lda LmGfxHi,y
        sta l1_gfx+1
        lda LmColLo,x
        sta l1_col
        lda LmColHi,x
        sta l1_col+1
        inc tmp3

.lm_restore_x
        ldx tmp
.lm_next
        inx
        cpx #LM_COUNT
        beq .lm_done
        lda tmp3
        cmp #2
        bcs .lm_done
        jmp .lm_scan
.lm_done
        rts

; ------------------------------------------------------------------
; PrepForeground: selects Horse & Rider (4 frames) OR Seated Rider +
; Crackling Campfire (4 frames), and sets X positions!
; ------------------------------------------------------------------
        SUBROUTINE
PrepForeground
        lda camp
        bne .prep_camp

        ; Riding mode: P0 & P1 overlaid at 72 + lean
        lda #72
        clc
        adc lean
        sta fg0_x
        sta fg1_x

        lda stride
        lsr
        lsr
        lsr
        and #$03
        tax
        lda Rider0Lo,x
        sta fg0_gfx
        lda Rider0Hi,x
        sta fg0_gfx+1
        lda Rider1Lo,x
        sta fg1_gfx
        lda Rider1Hi,x
        sta fg1_gfx+1

        lda is_night
        bne .rider_ngt
        lda #<RiderCol0Day
        sta fg0_col
        lda #>RiderCol0Day
        sta fg0_col+1
        lda #<RiderCol1Day
        sta fg1_col
        lda #>RiderCol1Day
        sta fg1_col+1
        rts
.rider_ngt
        lda #<RiderCol0Ngt
        sta fg0_col
        lda #>RiderCol0Ngt
        sta fg0_col+1
        lda #<RiderCol1Ngt
        sta fg1_col
        lda #>RiderCol1Ngt
        sta fg1_col+1
        rts

.prep_camp
        ; Camp mode: P0 = Seated Rider (X=56), P1 = Crackling Campfire (X=88)
        lda #56
        sta fg0_x
        lda #88
        sta fg1_x

        lda #<CampRiderP0
        sta fg0_gfx
        lda #>CampRiderP0
        sta fg0_gfx+1
        lda #<CampRiderCol
        sta fg0_col
        lda #>CampRiderCol
        sta fg0_col+1

        lda frame
        lsr
        lsr
        lsr
        and #$03
        tax
        lda FireLo,x
        sta fg1_gfx
        lda FireHi,x
        sta fg1_gfx+1
        lda #<CampFireCol
        sta fg1_col
        lda #>CampFireCol
        sta fg1_col+1
        rts

; ------------------------------------------------------------------
; PackAllRidges: packs 3 tiers of the 64-bit circular horizon skyline
; starting at col = (az >> 2) into 40-bit non-reflected TIA PF buffers
; (rl0..rr2[0..2]).
; ------------------------------------------------------------------
        SUBROUTINE
PackRidge01
        lda #<RidgeT0
        sta src_ptr
        lda #>RidgeT0
        sta src_ptr+1
        ldx #0
        jsr PackOneTier

        lda #<RidgeT1
        sta src_ptr
        lda #>RidgeT1
        sta src_ptr+1
        ldx #1
        jmp PackOneTier

PackRidge2
        lda #<RidgeT2
        sta src_ptr
        lda #>RidgeT2
        sta src_ptr+1
        ldx #2
        jmp PackOneTier

PackAllRidges
        jsr PackRidge01
        jmp PackRidge2

; RevByte: reverses all 8 bits of A using 16-byte NibRev table (clobbers Y, tmp)
        SUBROUTINE
RevByte sta tmp
        and #$0F
        tay
        lda NibRev,y
        asl
        asl
        asl
        asl
        sta tmp2
        lda tmp
        lsr
        lsr
        lsr
        lsr
        tay
        lda NibRev,y
        ora tmp2
        rts

; Pack40Shift: extracts 40 bits from 8-byte circular ring at (src_ptr)
; starting at bit index A (0..63) into pack_buf[0..4], then converts
; pack_buf[0..4] into 6 TIA non-reflected PF bytes in cmp_pf[0..5].
        SUBROUTINE
Pack40ToBuf
        sta tmp
        lsr
        lsr
        lsr                     ; byte_idx = col >> 3 (0..7)
        sta tmp2
        lda tmp
        and #$07                ; bit_shift = col & 7 (0..7)
        sta tmp3

        ldx #0
        ldy tmp2
.cp_lp  lda (src_ptr),y
        sta pack_buf,x
        iny
        tya
        and #$07
        tay
        inx
        cpx #5
        bne .cp_lp
        lda (src_ptr),y
        sta tmp

        ldx tmp3
        beq .sh_done
.sh_lp  asl tmp
        rol pack_buf+4
        rol pack_buf+3
        rol pack_buf+2
        rol pack_buf+1
        rol pack_buf+0
        dex
        bne .sh_lp
.sh_done
        ; pf_tmp[0] = PF0_L = (NibRev[pack_buf[0] >> 4] << 4)
        lda pack_buf+0
        lsr
        lsr
        lsr
        lsr
        tay
        lda NibRev,y
        asl
        asl
        asl
        asl
        sta pf_tmp+0

        ; pf_tmp[1] = PF1_L = (pack_buf[0] << 4) | (pack_buf[1] >> 4)
        lda pack_buf+0
        asl
        asl
        asl
        asl
        sta tmp
        lda pack_buf+1
        lsr
        lsr
        lsr
        lsr
        ora tmp
        sta pf_tmp+1

        ; pf_tmp[2] = PF2_L = RevByte((pack_buf[1] << 4) | (pack_buf[2] >> 4))
        lda pack_buf+1
        asl
        asl
        asl
        asl
        sta tmp
        lda pack_buf+2
        lsr
        lsr
        lsr
        lsr
        ora tmp
        jsr RevByte
        sta pf_tmp+2

        ; pf_tmp[3] = PF0_R = NibRev[pack_buf[2] & $0F] << 4
        lda pack_buf+2
        and #$0F
        tay
        lda NibRev,y
        asl
        asl
        asl
        asl
        sta pf_tmp+3

        ; pf_tmp[4] = PF1_R = pack_buf[3]
        lda pack_buf+3
        sta pf_tmp+4

        ; pf_tmp[5] = PF2_R = RevByte(pack_buf[4])
        lda pack_buf+4
        jsr RevByte
        sta pf_tmp+5
        rts

; PackOneTier: src_ptr -> 8-byte circular bitmap, X = tier (0..2)
        SUBROUTINE
PackOneTier
        stx tmp4
        lda az
        lsr
        lsr
        jsr Pack40ToBuf
        ldx tmp4
        lda pf_tmp+0
        sta rl0,x
        lda pf_tmp+1
        sta rl1,x
        lda pf_tmp+2
        sta rl2,x
        lda pf_tmp+3
        sta rr0,x
        lda pf_tmp+4
        sta rr1,x
        lda pf_tmp+5
        sta rr2,x
        rts

; PackCompass: packs 64-bit circular compass tape into cmp_pf[0..5].
        SUBROUTINE
PackCompass
        lda #<CompassTape
        sta src_ptr
        lda #>CompassTape
        sta src_ptr+1
        lda az
        lsr
        lsr
        sec
        sbc #20
        and #$3F
        jsr Pack40ToBuf
        ldx #5
.pc_cp  lda pf_tmp,x
        sta cmp_pf,x
        dex
        bpl .pc_cp
        rts

; ------------------------------------------------------------------ DATA
; 64-bit circular compass tape: 8 compass headings (every 8 bits);
; North (bits 0-1) is double-wide so you always know North!
CompassTape:
        .byte $C0, $80, $80, $80, $80, $80, $80, $80

; Approach meter reflected PF1/PF2 bars (0..7)
BarPF1: .byte $00, $00, $00, $00, $01, $07, $1F, $7F
BarPF2: .byte $00, $C0, $F0, $FC, $FF, $FF, $FF, $FF

        include "tables.inc"

        ECHO "ROM free:", [$FFFA - *]d, "bytes"

        ORG $FFFA
        .word Start, Start, Start
