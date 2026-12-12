; Last Spur, M0-2 test ROM: Redwater Main Street (SPEC.md, "M0").
;
; Plain 4K NTSC cartridge (262 scanlines locked, zero flicker).
; A colour side-view Western main street with four distinct false-front
; buildings (Saloon, Telegraph Depot, Sheriff's Office, Livery) and a
; 12-column 48-pixel status banner underneath using atari-lab-kit's 3x5 font.
;
; Controls:
;   Left / Right : ride horse (when mounted) or walk on foot (when dismounted)
;   Fire         : dismount & hitch horse anywhere on the street; walk back to
;                  your hitched horse and press Fire to mount up again
;   Up           : when on foot in front of a lit doorway, step inside!
;   Down / Fire  : when inside a building, step back out onto the street
;   Select       : cycle time of day (Noon -> Sunset -> Night with glowing windows)

        processor 6502
        include "vcs.h"

XFIX            = 8             ; Pos loop offset (matches M0-1 & Long Haul)
TX              = 56            ; 48-dot status banner left edge (centred: 56..103)

; ------------------------------------------------------------------ RAM ($80-$FF)
        SEG.U vars
        ORG $80

frame           ds 1
tod             ds 1            ; 0=Noon, 1=Sunset, 2=Night
mounted         ds 1            ; 1=on horse, 0=on foot (horse hitched!)
in_door         ds 1            ; 0=outside, 1..4=inside Saloon/Depot/Sheriff/Livery
horse_x         ds 1            ; horse X (12..136)
horse_dir       ds 1            ; 0=facing right, 8=facing left (REFP0)
rider_x         ds 1            ; rider X (12..136)
rider_dir       ds 1            ; 0=facing right, 8=facing left (REFP1)
anim            ds 1            ; stride animation counter
moving          ds 1            ; non-zero if moving this frame
near_door       ds 1            ; 0=none, 1..4=aligned with building door
near_horse      ds 1            ; 1 if on foot and close enough to mount horse
banner_id       ds 1            ; 0..10 index into 48px status banners

fire_prev       ds 1
sel_prev        ds 1
up_prev         ds 1

; Per-frame pointers & colours
bld_cl          ds 2            ; left half COLUPF table (38B)
bld_cr          ds 2            ; right half COLUPF table (38B)
bld_bk          ds 2            ; building row COLUBK table (38B)
door_x          ds 1            ; P0 X for active doorway warm interior glow
door_ptr        ds 2            ; points to DoorOn38 or Blank38
door_col        ds 1            ; COLUP0 for door glow ($1E warm gold / $2E bright)
lamp_ptr        ds 2            ; points to LampOn38 or Blank38 (Depot Morse lamp!)

p0_gfx          ds 2            ; street Horse sprite (20B)
p0_col          ds 2            ; street Horse colours (20B)
p1_gfx          ds 2            ; street Rider sprite (20B)
p1_col          ds 2            ; street Rider colours (20B)

; Kernel scratch
zp_cl           ds 1
zp_g0           ds 1
zp_g1           ds 1
zp_c0           ds 1
zp_c1           ds 1
ban_row         ds 1
ban_cnt         ds 1
bld_end         ds 1            ; stop row for DrawBldRows
tmp             ds 1
tmp2            ds 1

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
        lda #$10
        sta up_prev

        lda #1
        sta mounted
        lda #0
        sta tod
        sta in_door
        sta horse_dir
        sta rider_dir
        lda #36                 ; start riding in front of Saloon / Depot
        sta horse_x
        sta rider_x

        jsr PrepFrame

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

        ; Clear TIA state & position Sky/Building objects ONCE in VBLANK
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
        sta CTRLPF              ; non-reflected PF, players in front of PF
        sta AUDV0
        sta AUDV1
        lda #$10                ; 1x players (8px doorway glow!), 2-clock missiles (poles!)
        sta NUSIZ0
        sta NUSIZ1

        ; P0 = active lit doorway glow (8px wide exact!)
        lda door_x
        ldx #0
        jsr Pos
        ; P1 = Telegraph Depot upper window Morse lamp (X=56)
        lda #56
        ldx #1
        jsr Pos
        ; M0 = left telegraph pole (X=76: lines up directly with Depot roof mast!)
        lda #76
        ldx #2
        jsr Pos
        ; M1 = right telegraph pole (X=150: far right edge of town!)
        lda #150
        ldx #3
        jsr Pos

        sta WSYNC
        sta HMOVE

        ; Set initial sky colours
        ldx tod
        lda PoleCol,x
        sta COLUP0              ; M0 pole colour during sky
        sta COLUP1              ; M1 pole colour during sky
        lda WireCol,x
        sta COLUPF              ; telegraph wire colour

.vbw    lda INTIM
        bne .vbw
        sta WSYNC               ; end of VBLANK -> visible line 0, cycle 0
        sta HMCLR
        lda #0
        sta VBLANK

; ================================================================== KERNEL
; 192 visible scanlines exact:
;   Zone 1: Sky + Telegraph Wire & Poles (44 lines: 0..43)
;   Zone 2: 40-col False-Front Buildings (76 lines: 44..119)
;   Zone 3: Boardwalk + Hitching Rail + Street Pos (8 lines: 120..127)
;   Zone 4: Dusty Main Street (Horse & Rider) (40 lines: 128..167)
;   Zone 5: Street Edge + 48px Banner Pos (10 lines: 168..177)
;   Zone 6: 48-pixel 12-Column Status Banner (14 lines: 178..191)
;   Total: 44 + 76 + 8 + 40 + 10 + 14 = 192 scanlines.
; ==================================================================

; ------------------------------------------------------------------
; ZONE 1: SKY + TELEGRAPH WIRE & POLES (44 scanlines: lines 0..43)
; ------------------------------------------------------------------
        ldx tod
        ; Band 0 (lines 0..7)
        lda SkyBand0,x
        sta COLUBK
        ldy #8
.s0     sta WSYNC
        dey
        bne .s0

        ; Band 1 (lines 8..15) + sparse night stars if tod == 2
        lda SkyBand1,x
        sta COLUBK
        cpx #2
        bne .s1_day
        lda #$0E
        sta COLUPF
        sta WSYNC               ; line 8
        lda #$20
        sta PF1
        lda #$04
        sta PF2
        sta WSYNC               ; line 9 (twinkling stars!)
        lda #0
        sta PF1
        sta PF2
        lda WireCol,x
        sta COLUPF
        ldy #6
.s1_n   sta WSYNC
        dey
        bne .s1_n
        jmp .s2_start
.s1_day
        ldy #8
.s1_d   sta WSYNC
        dey
        bne .s1_d

.s2_start
        ; Band 2 (lines 16..23): Copper telegraph wire spans sky on line 20!
        lda SkyBand2,x
        sta COLUBK
        sta WSYNC               ; 16
        sta WSYNC               ; 17
        sta WSYNC               ; 18
        sta WSYNC               ; 19
        ; Line 20: horizontal telegraph wire + poles begin!
        lda #$FF
        sta PF0
        sta PF1
        sta PF2
        lda #2
        sta ENAM0
        sta ENAM1
        sta WSYNC               ; 20 (copper wire!)
        lda #0
        sta PF0
        sta PF1
        sta PF2
        sta WSYNC               ; 21
        sta WSYNC               ; 22
        sta WSYNC               ; 23

        ; Band 3 (lines 24..31): poles continue down
        lda SkyBand3,x
        sta COLUBK
        ldy #8
.s3     sta WSYNC
        dey
        bne .s3

        ; Band 4 (lines 32..39)
        lda SkyBand4,x
        sta COLUBK
        ldy #8
.s4     sta WSYNC
        dey
        bne .s4

        ; Lower sky strip (lines 40..43): 4 lines right above Saloon roof
        lda SkyBand5,x
        sta COLUBK
        sta WSYNC               ; 40
        sta WSYNC               ; 41
        sta WSYNC               ; 42
        ; Preload top building row (y = 37) on line 43; poles stop cleanly!
        lda door_col
        sta COLUP0              ; doorway warm glow colour
        lda #$1E
        sta COLUP1              ; Depot Morse lamp colour (bright gold!)
        lda #0
        sta ENAM0
        sta ENAM1
        ldy #37
        lda (bld_cr),y
        tax
        lda (bld_bk),y
        jmp .bld_A              ; jump over ALIGN 128 padding!

; ------------------------------------------------------------------
; ZONE 2: 40-COL ASYMMETRICAL FALSE-FRONT BUILDINGS (76 lines: 44..119)
; 38 rows (y = 37 down to 0) x 2 lines.
; Mid-scanline COLUPF swap at cycle 49/50 (alley gap col 20!) separates
; Saloon+Depot (left half) from Sheriff+Livery (right half) cleanly!
; P0 lights the active doorway (bottom 11 rows); P1 winks Depot Morse lamp!
; ------------------------------------------------------------------
        ALIGN 128
.bld_A                          ; cycle after WSYNC:
        sta WSYNC               ; 0
        sta COLUBK              ; 3   HBLANK (0..22)       SAFE
        lda BldL0,y             ; 7
        sta PF0                 ; 10  left PF0 (0..22)     SAFE
        lda (bld_cl),y          ; 15
        sta COLUPF              ; 18  left COLUPF (0..22)  SAFE
        lda BldL1,y             ; 22
        sta PF1                 ; 25  left PF1 (0..27)     SAFE
        lda BldL2,y             ; 29
        sta PF2                 ; 32  left PF2 (0..38)     SAFE
        lda BldR0,y             ; 36
        sta PF0                 ; 39  right PF0 (28..49)   SAFE
        lda BldR1,y             ; 43
        sta PF1                 ; 46  right PF1 (39..54)   SAFE
        stx COLUPF              ; 49  EXACT X=80 BOUNDARY! SAFE
        lda BldR2,y             ; 53
        sta PF2                 ; 56  right PF2 (50..65)   SAFE
        ; Tail of Line A (cycles 56..72): P0 active door glow + P1 Depot Morse lamp!
        lda (door_ptr),y        ; 61  (page-aligned -> always 5 cyc)
        sta GRP0                ; 64
        lda (lamp_ptr),y        ; 69  (page-aligned -> always 5 cyc)
        sta GRP1                ; 72
        sta WSYNC               ; 75 -> Line B cycle 0!

        ; Line B: refresh asymmetrical PF & preload next row's X (right COLUPF) & A (COLUBK)!
        lda BldL0,y             ; 4
        sta PF0                 ; 7   left PF0 (0..22)     SAFE
        lda (bld_cl),y          ; 12
        sta COLUPF              ; 15  left COLUPF (0..22)  SAFE
        lda BldL1,y             ; 19
        sta PF1                 ; 22  left PF1 (0..27)     SAFE
        lda BldL2,y             ; 26
        sta PF2                 ; 29  left PF2 (0..38)     SAFE
        lda BldR0,y             ; 33
        sta PF0                 ; 36  right PF0 (28..49)   SAFE
        lda BldR1,y             ; 40
        sta PF1                 ; 43  right PF1 (39..54)   SAFE
        lda BldR2,y             ; 47
        stx COLUPF              ; 50  EXACT ALLEY GAP!     SAFE
        sta PF2                 ; 53  right PF2 (50..65)   SAFE
        dey                     ; 55
        lda (bld_cr),y          ; 60  (harmless read when y=$FF on exit)
        tax                     ; 62
        lda (bld_bk),y          ; 67
        cpy #$FF                ; 69
        bne .bld_A              ; 72 -> sta WSYNC at 75 <= 76!!
        IF >.bld_A != >*
            ECHO "Building loop crosses page!"
            ERR
        ENDIF

; ------------------------------------------------------------------
; ZONE 3: BOARDWALK & HITCHING RAIL + STREET POS (8 lines: 120..127)
; ------------------------------------------------------------------
        sta WSYNC               ; line 120: boardwalk top edge!
        ldx tod
        lda BwColHi,x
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
        lda horse_dir
        sta REFP0
        lda rider_dir
        sta REFP1

        lda horse_x
        ldx #0
        jsr Pos                 ; line 121 (1 WSYNC)
        lda rider_x
        ldx #1
        jsr Pos                 ; line 122 (1 WSYNC)
        sta WSYNC               ; line 123: boardwalk mid + single street HMOVE
        sta HMOVE
        ldx tod
        lda BwColLo,x
        sta COLUBK
        lda RailCol,x
        sta COLUPF

        sta WSYNC               ; line 124: hitching rail horizontal bar!
        sta HMCLR
        lda #$F0
        sta PF0
        lda #$FF
        sta PF1
        sta PF2
        sta WSYNC               ; line 125: hitching posts below rail!
        lda #$10
        sta PF0
        lda #$84
        sta PF1
        lda #$21
        sta PF2
        sta WSYNC               ; line 126: boardwalk curb shadow
        lda #0
        sta PF0
        sta PF1
        sta PF2
        lda StColB,x
        sta COLUBK

        ; Preload row 19 of Horse & Rider on line 127
        ldy #19
        lda (p0_gfx),y
        sta zp_g0
        lda (p1_gfx),y
        sta zp_g1
        lda (p0_col),y
        sta zp_c0
        lda (p1_col),y
        sta zp_c1
        sta WSYNC               ; line 127

; ------------------------------------------------------------------
; ZONE 4: DUSTY MAIN STREET — HORSE (P0) & RIDER (P1)
; 20 rows x 2 lines = 40 scanlines (lines 128..167). Zero flicker!
; ------------------------------------------------------------------
        ldx tod
        lda StColA,x
        sta COLUBK
.st_loop
        sta WSYNC               ; Line A (row Y)
        lda zp_g0               ; 3
        sta GRP0                ; 6   HBLANK
        lda zp_g1               ; 9
        sta GRP1                ; 12  HBLANK
        lda zp_c0               ; 15
        sta COLUP0              ; 18  HBLANK
        lda zp_c1               ; 21
        sta COLUP1              ; 24  safe (X >= 12!)

        ; Subtle dusty wheel-rut band near bottom of street (rows 5..3)
        cpy #6
        bne .st_no_rut
        ldx tod
        lda StColB,x
        sta COLUBK
.st_no_rut
        cpy #3
        bne .st_lineB
        ldx tod
        lda StColA,x
        sta COLUBK

.st_lineB
        sta WSYNC               ; Line B (row Y)
        dey
        bmi .st_done
        lda (p0_gfx),y
        sta zp_g0
        lda (p1_gfx),y
        sta zp_g1
        lda (p0_col),y
        sta zp_c0
        lda (p1_col),y
        sta zp_c1
        jmp .st_loop
.st_done

; ------------------------------------------------------------------
; ZONE 5: STREET EDGE + 48-PIXEL BANNER POSITION (10 lines: 168..177)
; ------------------------------------------------------------------
        sta WSYNC               ; line 168
        lda #0
        sta GRP0
        sta GRP1
        sta REFP0
        sta REFP1
        ldx tod
        lda StEdgeCol,x
        sta COLUBK
        sta WSYNC               ; line 169
        sta WSYNC               ; line 170
        sta WSYNC               ; line 171: transition to crisp dark banner frame
        lda #0
        sta COLUBK
        lda #3                  ; 3 copies close (48-dot trick!)
        sta NUSIZ0
        sta NUSIZ1
        lda #1
        sta VDELP0
        sta VDELP1
        lda #$1E                ; warm frontier gold text
        ldx in_door
        beq .ban_col_ok
        lda #$2E                ; bright amber when inside a building!
.ban_col_ok
        sta COLUP0
        sta COLUP1

        lda #TX
        ldx #0
        jsr Pos                 ; line 172 (1 WSYNC)
        lda #TX+8
        ldx #1
        jsr Pos                 ; line 173 (1 WSYNC)
        sta WSYNC               ; line 174
        sta HMOVE
        sta WSYNC               ; line 175
        sta HMCLR
        ; Compute banner_id * 5 + 4 (top row index in BanC0..BanC5)
        lda banner_id
        asl
        asl
        clc
        adc banner_id           ; banner_id * 5
        clc
        adc #4                  ; +4 (top row)
        sta ban_row
        lda #5
        sta ban_cnt
        sta WSYNC               ; line 176
        sta WSYNC               ; line 177 (1 blank black pad line above text)
        bit SWCHB               ; Left Difficulty (bit 6 -> V): B(0)=Solid, A(1)=Scanline
        bvs .go_scan
        jmp .ban_solid_A
.go_scan
        jmp .ban_scan_A

; ------------------------------------------------------------------
; ZONE 6: 48-PIXEL 12-COLUMN STATUS BANNER (14 lines: 178..191)
; 5 rows x 2 lines = 10 lines + 4 lines bottom padding = 14 lines!
; Left Difficulty switch (SWCHB bit 6):
;   B (0, default): SOLID 60fps zero-flicker (all 6 bytes drawn on BOTH lines!)
;   A (1):          SCANLINE mode (blank even line between rows)
; Timed GRP writes land at cycles 45, 48, 51, 54 for TX=56 (centred!).
; ------------------------------------------------------------------
        ALIGN 256
        ; ---- SOLID MODE: both Line A and Line B draw full 48px at 60fps! ----
.ban_solid_A
        sta WSYNC               ; Line A (cycle 0)
        ldy ban_row             ; 3
        lda BanC0,y             ; 7
        sta GRP0                ; 10  byte 0
        lda BanC1,y             ; 14
        sta GRP1                ; 17  byte 1 (latches byte 0)
        lda BanC2,y             ; 21
        sta GRP0                ; 24  byte 2 (latches byte 1, buffers byte 2)
        lda BanC5,y             ; 28
        sta tmp                 ; 31
        ldx BanC4,y             ; 35
        lda BanC3,y             ; 39
        ldy tmp                 ; 42
        sta GRP1                ; 45  byte 3 (timed: 44.0..46.7)
        stx GRP0                ; 48  byte 4 (timed: 46.7..49.3)
        sty GRP1                ; 51  byte 5 (timed: 49.3..52.0)
        sta GRP0                ; 54  latches byte 5 (timed: 52.0..54.7)
        sta WSYNC               ; 57 -> Line B (19 cycles headroom!)
        ldy ban_row             ; 3
        lda BanC0,y             ; 7
        sta GRP0                ; 10  byte 0
        lda BanC1,y             ; 14
        sta GRP1                ; 17  byte 1
        lda BanC2,y             ; 21
        sta GRP0                ; 24  byte 2
        lda BanC5,y             ; 28
        sta tmp                 ; 31
        ldx BanC4,y             ; 35
        lda BanC3,y             ; 39
        ldy tmp                 ; 42
        sta GRP1                ; 45  byte 3 (timed!)
        stx GRP0                ; 48  byte 4 (timed!)
        sty GRP1                ; 51  byte 5 (timed!)
        sta GRP0                ; 54  latches byte 5 (timed!)
        dec ban_row             ; 59
        dec ban_cnt             ; 64
        bne .ban_solid_A        ; 67 -> sta WSYNC at 70 <= 76!
        jmp .ban_done

        ; ---- SCANLINE MODE (Left Diff A: blank even line between rows) ----
.ban_scan_A
        sta WSYNC               ; Line A: blank players while beam crosses TX=56..103!
        lda #0                  ; 2
        sta GRP0                ; 5
        sta GRP1                ; 8
        sta GRP0                ; 11  both VDEL latches blank for whole Line A!
        ldy ban_row             ; 14
        ldx #7                  ; 16
.ban_w  dex                     ; +34 -> cycle 50
        bne .ban_w              ; 50
        lda BanC0,y             ; 54
        sta GRP0                ; 57  byte 0 (after text block has passed!)
        lda BanC1,y             ; 61
        sta GRP1                ; 64  byte 1
        lda BanC2,y             ; 68
        sta GRP0                ; 71  byte 2 (buffered in GRP0_new)
.ban_B  sta WSYNC               ; Line B: draw all 6 bytes across 48 pixels!
        lda BanC5,y             ; 4
        sta tmp                 ; 7
        ldx BanC4,y             ; 11
        lda BanC3,y             ; 15
        ldy tmp                 ; 18
        nop                     ; 20
        nop                     ; 22
        nop                     ; 24
        nop                     ; 26
        nop                     ; 28
        nop                     ; 30
        nop                     ; 32
        nop                     ; 34
        nop                     ; 36
        nop                     ; 38
        nop                     ; 40
        nop                     ; 42
        sta GRP1                ; 45  byte 3 (timed!)
        stx GRP0                ; 48  byte 4 (timed!)
        sty GRP1                ; 51  byte 5 (timed!)
        sta GRP0                ; 54  latches byte 5 (timed!)
        dec ban_row             ; 59
        dec ban_cnt             ; 64
        bne .ban_scan_A         ; 67 -> sta WSYNC at 70 <= 76!
        IF >.ban_solid_A != >*
            ECHO "Banner loop crosses page!"
            ERR
        ENDIF
.ban_done

        ; Clear 48-dot text & finish remaining 4 lines of bottom border (188..191)
        sta WSYNC               ; 188
        lda #0
        sta GRP0
        sta GRP1
        sta GRP0
        sta VDELP0
        sta VDELP1
        sta WSYNC               ; 189
        sta WSYNC               ; 190
        sta WSYNC               ; 191

; ================================================================== OVERSCAN
; 30 scanlines. 36 * 64 = 2304 cycles -> exact 262 lines!
        sta WSYNC               ; end of line 191 -> start of Overscan
        lda #2
        sta VBLANK
        lda #36
        sta TIM64T

        jsr ReadInput
        jsr PrepFrame

.ovw    lda INTIM
        bne .ovw
        sta WSYNC
        jmp Frame

; ================================================================== SUBROUTINES

; ------------------------------------------------------------------
; Pos: A = x (0..159), X = object (0 P0, 1 P1, 2 M0, 3 M1, 4 BL). 1 WSYNC.
; ------------------------------------------------------------------
        SUBROUTINE
        ALIGN 32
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
; ReadInput:
;   - SELECT: cycle Noon -> Sunset -> Night
;   - FIRE:   if inside door -> step back out;
;             if mounted -> dismount & hitch horse here;
;             if on foot near hitched horse -> mount back up!
;   - UP:     if on foot in front of a lit door -> step inside!
;   - DOWN:   if inside a door -> step back out!
;   - L/R:    ride (if mounted) or walk (if on foot and outside)
; ------------------------------------------------------------------
        SUBROUTINE
ReadInput
        lda #0
        sta moving

        ; SELECT edge: cycle time of day (0 -> 1 -> 2 -> 0)
        lda SWCHB
        and #$02
        cmp sel_prev
        beq .no_sel
        sta sel_prev
        cmp #0
        bne .no_sel
        inc tod
        lda tod
        cmp #3
        bcc .no_sel
        lda #0
        sta tod
.no_sel

        ; FIRE edge: step out / dismount / mount
        lda INPT4
        and #$80
        cmp fire_prev
        beq .no_fire
        sta fire_prev
        cmp #0
        bne .no_fire

        lda in_door
        beq .fire_out
        ; Inside a building -> step back out onto the street!
        lda #0
        sta in_door
        jmp .no_fire
.fire_out
        lda mounted
        beq .try_mount
        ; Mounted -> dismount and hitch horse right here!
        lda #0
        sta mounted
        ; Step rider slightly beside the horse so both are immediately visible!
        lda horse_x
        cmp #120
        bcs .step_left
        clc
        adc #10
        sta rider_x
        jmp .no_fire
.step_left
        sec
        sbc #10
        sta rider_x
        jmp .no_fire
.try_mount
        ; On foot -> mount if within 16px of hitched horse!
        lda near_horse
        beq .no_fire
        lda #1
        sta mounted
        lda horse_x
        sta rider_x
        lda horse_dir
        sta rider_dir
.no_fire

        ; UP edge: enter doorway if on foot & aligned with a door
        lda SWCHA
        and #$10
        cmp up_prev
        beq .no_up
        sta up_prev
        cmp #0
        bne .no_up
        lda in_door
        bne .no_up
        lda mounted
        bne .no_up
        lda near_door
        beq .no_up
        sta in_door             ; step inside building 1..4!
.no_up

        ; DOWN: if inside a building, step back out onto the boardwalk
        lda in_door
        beq .chk_move
        lda SWCHA
        and #$20
        bne .done_in            ; still inside -> ignore L/R!
        lda #0
        sta in_door
        rts

.chk_move
        ; Left / Right movement along Redwater Main Street (X in 10..138)
        lda SWCHA
        asl                     ; bit 7 (Right) -> Carry (0 = pressed)
        bcs .chk_left
        lda #1
        sta moving
        lda mounted
        beq .walk_r
        ; Ride right (faster: +1 px/frame)
        lda #0
        sta horse_dir
        sta rider_dir
        lda horse_x
        cmp #134
        bcs .done_in
        clc
        adc #1
        sta horse_x
        sta rider_x
        inc anim
        inc anim
        rts
.walk_r
        ; Walk right on foot (every frame or 2/3 speed: 1px every 2 frames)
        lda #0
        sta rider_dir
        lda frame
        and #$01
        bne .done_in
        lda rider_x
        cmp #138
        bcs .done_in
        inc rider_x
        inc anim
        inc anim
        rts

.chk_left
        asl                     ; bit 6 (Left) -> Carry (0 = pressed)
        bcs .done_in
        lda #1
        sta moving
        lda mounted
        beq .walk_l
        lda #8                  ; REFP0 bit 3 = face left!
        sta horse_dir
        sta rider_dir
        lda horse_x
        cmp #12
        bcc .done_in
        sec
        sbc #1
        sta horse_x
        sta rider_x
        inc anim
        inc anim
        rts
.walk_l
        lda #8
        sta rider_dir
        lda frame
        and #$01
        bne .done_in
        lda rider_x
        cmp #10
        bcc .done_in
        dec rider_x
        inc anim
        inc anim
.done_in
        rts

; ------------------------------------------------------------------
; PrepFrame: resolves building pointers, door proximity, hitched horse
; proximity, winking Depot Morse lamp, street sprite pointers, and the
; 12-column status banner!
; ------------------------------------------------------------------
        SUBROUTINE
PrepFrame
        ; Building Day / Sunset / Night colour pointers
        ldx tod
        lda BldColLLo,x
        sta bld_cl
        lda BldColLHi,x
        sta bld_cl+1
        lda BldColRLo,x
        sta bld_cr
        lda BldColRHi,x
        sta bld_cr+1
        lda BldBkLo,x
        sta bld_bk
        lda BldBkHi,x
        sta bld_bk+1

        ; Depot Morse lamp: ONLY visible at Sunset (1) and Night (2), off at Noon (0)!
        lda tod
        beq .lamp_off
        lda frame
        lsr
        lsr
        and #$3F
        tax
        lda MorseLamp,x
        beq .lamp_off
        lda #<LampOn38
        sta lamp_ptr
        lda #>LampOn38
        sta lamp_ptr+1
        jmp .lamp_done
.lamp_off
        lda #<Blank38
        sta lamp_ptr
        lda #>Blank38
        sta lamp_ptr+1
.lamp_done

        ; Check proximity to hitched horse (|rider_x - horse_x| <= 18)
        lda #0
        sta near_horse
        lda mounted
        bne .chk_doors
        lda rider_x
        sec
        sbc horse_x
        bpl .nh_abs
        eor #$FF
        clc
        adc #1
.nh_abs cmp #19
        bcs .chk_doors
        lda #1
        sta near_horse

.chk_doors
        ; Check if rider is aligned with any of the 4 doorways:
        ; Door 0=16 (Saloon), 1=56 (Depot), 2=96 (Sheriff), 3=136 (Livery).
        ; Rider sprite is 16px wide (rider_x..rider_x+15), centre = rider_x + 8.
        ; Door centre = DoorX[i] + 4. Match if |(rider_x+4) - DoorX[i]| <= 10!
        lda #0
        sta near_door
        lda #<Blank38
        sta door_ptr
        lda #>Blank38
        sta door_ptr+1
        lda #16
        sta door_x
        lda #$1E
        sta door_col

        ; If already inside a door, keep that door brightly lit!
        ldx in_door
        beq .scan_doors
        dex
        lda DoorX,x
        sta door_x
        lda #<DoorOn38
        sta door_ptr
        lda #>DoorOn38
        sta door_ptr+1
        lda #$2E                ; bright amber interior glow while inside!
        sta door_col
        jmp .pick_banner

.scan_doors
        ldx #0
.dl_lp  lda rider_x
        clc
        adc #4
        sec
        sbc DoorX,x
        bpl .dl_abs
        eor #$FF
        clc
        adc #1
.dl_abs cmp #11
        bcc .dl_hit
        inx
        cpx #4
        bne .dl_lp
        jmp .pick_banner

.dl_hit txa
        clc
        adc #1
        sta near_door           ; 1..4
        lda DoorX,x
        sta door_x
        lda mounted
        bne .pick_banner        ; only light door bright when on foot!
        lda #<DoorOn38
        sta door_ptr
        lda #>DoorOn38
        sta door_ptr+1

.pick_banner
        ; Choose 12-column status banner (0..10):
        ;   Inside door 1..4  -> banners 5..8 ("IN SALOON" .. "IN LIVERY")
        ;   On foot at door   -> banners 1..4 ("SALOON  UP" .. "LIVERY  UP")
        ;   On foot by horse  -> banner 9 ("FIRE: MOUNT ")
        ;   Mounted at door   -> banner 10 ("FIRE: HITCH ")
        ;   Otherwise         -> banner 0 ("REDWATER ST ")
        lda in_door
        beq .bn_out
        clc
        adc #4                  ; 1..4 -> 5..8
        jmp .bn_set
.bn_out
        lda mounted
        bne .bn_mnt
        lda near_door
        bne .bn_set             ; 1..4 -> "SALOON UP" .. "LIVERY UP"
        lda near_horse
        beq .bn_st
        lda #9                  ; "FIRE: MOUNT "
        jmp .bn_set
.bn_mnt
        lda near_door
        beq .bn_st
        lda #10                 ; "FIRE: HITCH "
        jmp .bn_set
.bn_st  lda #0                  ; "REDWATER ST "
.bn_set sta banner_id

        ; ---- Select street Horse (P0) & Rider (P1) sprites & colours ----
        lda tod
        cmp #2
        beq .spr_ngt
        lda #<HorseColDay
        sta p0_col
        lda #>HorseColDay
        sta p0_col+1
        jmp .spr_h_gfx
.spr_ngt
        lda #<HorseColNgt
        sta p0_col
        lda #>HorseColNgt
        sta p0_col+1

.spr_h_gfx
        lda mounted
        beq .horse_hitched
        lda moving
        beq .horse_still
        ; Mounted & trotting!
        lda anim
        lsr
        lsr
        lsr
        and #$03
        tax
        lda TrotLo,x
        sta p0_gfx
        lda TrotHi,x
        sta p0_gfx+1
        jmp .spr_rider
.horse_hitched
        ; Hitched horse gently shifts weight/tail every 32 frames
        lda frame
        and #$20
        bne .horse_still
        lda #<HorseIdle1
        sta p0_gfx
        lda #>HorseIdle1
        sta p0_gfx+1
        jmp .spr_rider
.horse_still
        lda #<HorseIdle0
        sta p0_gfx
        lda #>HorseIdle0
        sta p0_gfx+1

.spr_rider
        lda in_door
        beq .rider_vis
        ; Stepped inside building -> rider invisible on street!
        lda #<Blank20
        sta p1_gfx
        lda #>Blank20
        sta p1_gfx+1
        lda #<WalkColDay
        sta p1_col
        lda #>WalkColDay
        sta p1_col+1
        rts

.rider_vis
        lda mounted
        beq .rider_foot
        ; Mounted rider sitting in the saddle
        lda #<RiderMnt
        sta p1_gfx
        lda #>RiderMnt
        sta p1_gfx+1
        lda tod
        cmp #2
        beq .rm_ngt
        lda #<RiderMntColDay
        sta p1_col
        lda #>RiderMntColDay
        sta p1_col+1
        rts
.rm_ngt lda #<RiderMntColNgt
        sta p1_col
        lda #>RiderMntColNgt
        sta p1_col+1
        rts

.rider_foot
        ; On-foot walking rider (frame 0 = standing, 0..3 = walking)
        lda tod
        cmp #2
        beq .wf_ngt
        lda #<WalkColDay
        sta p1_col
        lda #>WalkColDay
        sta p1_col+1
        jmp .wf_gfx
.wf_ngt lda #<WalkColNgt
        sta p1_col
        lda #>WalkColNgt
        sta p1_col+1
.wf_gfx lda moving
        beq .wf_stand
        lda anim
        lsr
        lsr
        lsr
        and #$03
        tax
        lda WalkLo,x
        sta p1_gfx
        lda WalkHi,x
        sta p1_gfx+1
        rts
.wf_stand
        lda #<WalkF0
        sta p1_gfx
        lda #>WalkF0
        sta p1_gfx+1
        rts

; ------------------------------------------------------------------ DATA
        include "tables.inc"

        ECHO "ROM free:", [$FFFA - *]d, "bytes"

        ORG $FFFA
        .word Start, Start, Start
