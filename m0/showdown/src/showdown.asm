; Last Spur, M0-3 test ROM: High Noon Showdown (SPEC.md, "M0").
;
; Plain 4K NTSC cartridge (262 scanlines locked, zero flicker).
; Two towering multi-colour Western gunslingers facing off across a
; dust-banded canyon street, with authentic 2-channel TIA audio (desert wind,
; quickening heartbeat, bluff rustle, draw snap, and six-shooter gunshot),
; randomized standoff timer + false-twitch bluffs, and reaction-timed draw!
;
; Controls:
;   Fire            : start standoff -> WAIT for opponent's real twitch -> draw!
;                     (Draw before the real twitch = SHOT FIRST! Wait too long = TOO SLOW!)
;                     Press Fire after result to face a new standoff.
;   Select          : cycle opponent & lighting (Drifter/Noon -> Gunhand/Sunset -> Deadeye/Dusk)
;   Left Difficulty : B (default) = solid 60fps banner text; A = scanline banner text

        processor 6502
        include "vcs.h"

XFIX            = 8
TX              = 56            ; 48-dot status banner left edge (centred)
PLAYER_X        = 30            ; left gunslinger (2x = 30..45)
OPP_X           = 114           ; right gunslinger (2x = 114..129)

; Duel state machine
ST_READY        = 0             ; waiting for Fire to begin standoff
ST_WAIT         = 1             ; standoff tension (random wait + possible bluff)
ST_TWITCH       = 2             ; opponent real twitch tell! reaction window open!
ST_RESULT       = 3             ; shot fired, winner stands, loser down

; Pose indices (match PoseLo/PoseHi in tables.inc)
P_STANCE        = 0
P_BLUFF         = 1
P_TWITCH        = 2
P_FIRE          = 3
P_DOWN          = 4

; ------------------------------------------------------------------ RAM ($80-$FF)
        SEG.U vars
        ORG $80

frame           ds 1
rng             ds 1            ; 8-bit Galois LFSR (never 0)
preset          ds 1            ; 0=Drifter/Noon, 1=Gunhand/Sunset, 2=Deadeye/Dusk
state           ds 1            ; ST_READY..ST_RESULT
wait_lo         ds 1            ; countdown frames until real twitch
bluff_at        ds 1            ; frame threshold to trigger optional bluff (0=no bluff)
bluff_cnt       ds 1            ; frames remaining in false-twitch bluff pose
react           ds 1            ; frames elapsed since real twitch began
res_timer       ds 1            ; settle timer in ST_RESULT before Fire restarts
outcome         ds 1            ; 0=clean, 1=lightning, 2=early, 3=slow
shot_sfx        ds 1            ; gunshot audio/flash timer (20 -> 0)
bullet_x        ds 1            ; bullet tracer X position
bullet_dir      ds 1            ; 0=none, 1=left->right (player), 2=right->left (opp)
hb_timer        ds 1            ; heartbeat cadence counter
tumble_x        ds 1            ; slowly rolling horizon tumbleweed X

p0_pose         ds 1            ; current player pose (0..4)
p1_pose         ds 1            ; current opponent pose (0..4)
banner_id       ds 1            ; 0..7 status banner index

fire_prev       ds 1
sel_prev        ds 1

; Per-frame pointers & colours
p0_gfx          ds 2
p1_gfx          ds 2
p0_col          ds 2
p1_col          ds 2
flash_col       ds 1            ; 0 normal, $0E brief muzzle-flash sky glare

; Kernel scratch
zp_g0           ds 1
zp_g1           ds 1
zp_c0           ds 1
zp_c1           ds 1
ban_row         ds 1
ban_cnt         ds 1
tmp             ds 1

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

        lda #$A7                ; non-zero LFSR seed
        sta rng
        lda #$80
        sta fire_prev
        lda #$02
        sta sel_prev
        lda #24
        sta tumble_x

        jsr ResetDuel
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

        ; VBLANK = 37 scanlines. 44 * 64 = 2816 cycles.
        lda #44
        sta TIM64T

        inc frame
        jsr StepRNG             ; stir RNG every frame so player timing seeds duels!

        ; Reset TIA & position Sky/Horizon objects (Sun in BL, Tumbleweed in M0)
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
        lda #$21                ; reflected PF + 4-clock Ball (crisp Sun disc!)
        sta CTRLPF
        lda #$20                ; 4-clock M0 (tumbleweed!)
        sta NUSIZ0
        lda #$00
        sta NUSIZ1

        ; Position Sun (BL) centred high in the canyon sky (X=78)
        lda #78
        ldx #4
        jsr Pos
        ; Position rolling horizon tumbleweed (M0)
        lda tumble_x
        ldx #2
        jsr Pos

        sta WSYNC
        sta HMOVE

        ldx preset
        lda SunCol,x
        sta COLUPF              ; Sun colour during upper sky
        lda #$22
        sta COLUP0              ; dusty brown tumbleweed (M0)

.vbw    lda INTIM
        bne .vbw
        sta WSYNC               ; end of VBLANK -> visible line 0, cycle 0
        sta HMCLR
        lda #0
        sta VBLANK

; ================================================================== KERNEL
; 192 visible scanlines exact:
;   Zone 1: High-Noon Dust Sky & Sun       (64 lines: 0..63)
;   Zone 2: Reflected Canyon Mesas Horizon (32 lines: 64..95)
;   Zone 3: Far Ground + Gunslinger Pos    (12 lines: 96..107)
;   Zone 4: Two-Gunslinger Showdown Arena  (60 lines: 108..167)
;   Zone 5: Shadow + 48px Banner Pos       (10 lines: 168..177)
;   Zone 6: Solid 60fps 12-Col Banner      (14 lines: 178..191)
;   Total: 64 + 32 + 12 + 60 + 10 + 14 = 192 scanlines.
; ==================================================================

; ------------------------------------------------------------------
; ZONE 1: HIGH-NOON DUST SKY & SUN (64 lines: 8 bands x 8 lines, 0..63)
; ------------------------------------------------------------------
        ldx preset
        ; Band 0 (0..7)
        lda SkyB0,x
        ora flash_col
        sta COLUBK
        ldy #8
.sk0    sta WSYNC
        dey
        bne .sk0
        ; Band 1 (8..15)
        lda SkyB1,x
        ora flash_col
        sta COLUBK
        ldy #8
.sk1    sta WSYNC
        dey
        bne .sk1
        ; Band 2 (16..23): Blazing Sun disc in BL (lines 17..22 = 6 lines!)
        lda SkyB2,x
        ora flash_col
        sta COLUBK
        sta WSYNC               ; 16
        lda #2
        sta ENABL
        ldy #6
.sk2    sta WSYNC               ; 17..22
        dey
        bne .sk2
        lda #0
        sta ENABL
        sta WSYNC               ; 23
        ; Band 3 (24..31)
        lda SkyB3,x
        ora flash_col
        sta COLUBK
        ldy #8
.sk3    sta WSYNC
        dey
        bne .sk3
        ; Band 4 (32..39)
        lda SkyB4,x
        ora flash_col
        sta COLUBK
        ldy #8
.sk4    sta WSYNC
        dey
        bne .sk4
        ; Band 5 (40..47)
        lda SkyB5,x
        ora flash_col
        sta COLUBK
        ldy #8
.sk5    sta WSYNC
        dey
        bne .sk5
        ; Band 6 (48..55)
        lda SkyB6,x
        ora flash_col
        sta COLUBK
        ldy #8
.sk6    sta WSYNC
        dey
        bne .sk6
        ; Band 7 (56..63)
        lda SkyB7,x
        ora flash_col
        sta COLUBK
        ldy #8
.sk7    sta WSYNC
        dey
        bne .sk7

; ------------------------------------------------------------------
; ZONE 2: REFLECTED CANYON MESAS HORIZON (32 lines: 16 rows x 2, 64..95)
; Rolling tumbleweed (M0) drifts along the canyon rim on rows 3..2!
; ------------------------------------------------------------------
        ldx preset
        lda HorizBk,x
        ora flash_col
        sta COLUBK
        lda RidgePF,x
        sta COLUPF
        ldy #15
.can_lp
        lda CanyonPF0,y
        sta PF0
        lda CanyonPF1,y
        sta PF1
        lda CanyonPF2,y
        sta PF2
        ; Show rolling tumbleweed right above the canyon floor (rows 3..2)!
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

; ------------------------------------------------------------------
; ZONE 3: FAR GROUND + GUNSLINGER REPOSITION (12 lines: 96..107)
; ------------------------------------------------------------------
        ldx preset
        lda GndFar,x
        sta COLUBK
        lda #0
        sta PF0
        sta PF1
        sta PF2
        sta ENAM0
        sta ENAM1
        lda #$35                ; 2x players (16px wide!) + 8-clock missiles (bullet tracer!)
        sta NUSIZ0
        sta NUSIZ1
        lda #0
        sta REFP0               ; Player faces RIGHT
        lda #8
        sta REFP1               ; Opponent faces LEFT!

        ; 2 lines of sun-baked far desert floor (96..97)
        sta WSYNC               ; 96
        sta WSYNC               ; 97

        ; Reposition P0 (Player=30), P1 (Opponent=114), M0 (Bullet tracer=any X 0..159)
        ; Extra WSYNC after P1 guarantees constant scanline count for ALL bullet_x!
        lda #PLAYER_X
        ldx #0
        jsr Pos                 ; 98 (finishes ~cyc 34)
        lda #OPP_X
        ldx #1
        jsr Pos                 ; 99 (X=114 -> finishes ~cyc 68)
        sta WSYNC               ; 100 (cleanly resets beam to cyc 0!)
        lda bullet_x
        ldx #2
        jsr Pos                 ; 101 (starts cyc 0 -> finishes <= cyc 70 for any X!)
        sta WSYNC               ; 102: single arena HMOVE
        sta HMOVE
        ldx preset
        lda GndMid,x
        sta COLUBK
        sta WSYNC               ; 103
        sta HMCLR
        ; Preload top row (y = 29) of both gunslingers on lines 104..107
        ldy #29
        lda (p0_gfx),y
        sta zp_g0
        lda (p1_gfx),y
        sta zp_g1
        lda (p0_col),y
        sta zp_c0
        lda (p1_col),y
        sta zp_c1
        sta WSYNC               ; 105
        sta WSYNC               ; 106
        sta WSYNC               ; 107

; ------------------------------------------------------------------
; ZONE 4: SHOWDOWN ARENA — TWO TOWERING GUNSLINGERS (60 lines: 108..167)
; 30 rows (y = 29 down to 0) x 2 lines. Zero flicker!
; Bullet tracer / muzzle flash streaks across at barrel height (y = 20..19)!
; ------------------------------------------------------------------
.duel_lp
        sta WSYNC               ; Line A (row Y)
        lda zp_g0               ; 3
        sta GRP0                ; 6   HBLANK
        lda zp_g1               ; 9
        sta GRP1                ; 12  HBLANK
        lda zp_c0               ; 15
        sta COLUP0              ; 18  HBLANK
        lda zp_c1               ; 21
        sta COLUP1              ; 24  safe (P0 at X=30, P1 at X=114!)

        ; Ground depth band transition halfway down the gunslingers' boots (y = 8)
        cpy #8
        bne .no_gnd_chg
        ldx preset
        lda GndNear,x
        sta COLUBK
.no_gnd_chg

        ; Enable bright yellow bullet streak (y=20..19) OR holster steel-glint flash on real twitch (y=18..17)!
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
        sta ENAM1
        jmp .duel_B
.chk_glint
        ; During first 8 frames of ST_TWITCH, flash bright steel glint at opponent's holster!
        lda state
        cmp #ST_TWITCH
        bne .bul_off
        lda react
        cmp #9
        bcs .bul_off
        lda #$0E                ; bright steel-white glint!
        sta COLUP0
        lda #2
        sta ENAM0
        jmp .duel_B
.chk_bul
        lda bullet_dir
        beq .bul_off
        ; M0 bright golden-white bullet tracer (used for both player & opp shots!)
        lda #$1E
        sta COLUP0
        lda #2
        sta ENAM0
        jmp .duel_B
.bul_off
        lda #0
        sta ENAM0

.duel_B
        sta WSYNC               ; Line B (row Y)
        dey
        bmi .duel_done
        lda (p0_gfx),y
        sta zp_g0
        lda (p1_gfx),y
        sta zp_g1
        lda (p0_col),y
        sta zp_c0
        lda (p1_col),y
        sta zp_c1
        jmp .duel_lp
.duel_done

; ------------------------------------------------------------------
; ZONE 5: SHADOW & 48-PIXEL BANNER SETUP (10 lines: 168..177)
; ------------------------------------------------------------------
        sta WSYNC               ; 168
        lda #0
        sta GRP0
        sta GRP1
        sta ENAM0
        sta ENAM1
        sta REFP0
        sta REFP1
        lda #$10                ; dusty dark shadow strip
        sta COLUBK
        sta WSYNC               ; 169
        sta WSYNC               ; 170
        sta WSYNC               ; 171: crisp black banner frame
        lda #0
        sta COLUBK
        lda #3                  ; 3 copies close (48-dot solid text!)
        sta NUSIZ0
        sta NUSIZ1
        lda #1
        sta VDELP0
        sta VDELP1
        ; Pick banner colour by state/outcome (gold ready, bright white/green win, red loss/early)
        lda #$1E                ; default warm frontier gold
        ldx state
        cpx #ST_RESULT
        bne .bc_ok
        ldx outcome
        cpx #2                  ; SHOT FIRST! -> fiery orange
        beq .bc_early
        cpx #3                  ; TOO SLOW... -> crimson
        beq .bc_slow
        lda #$CE                ; CLEAN DRAW / LIGHTNING -> bright frontier mint-gold!
        jmp .bc_ok
.bc_early
        lda #$3A
        jmp .bc_ok
.bc_slow
        lda #$48
.bc_ok  sta COLUP0
        sta COLUP1

        lda #TX
        ldx #0
        jsr Pos                 ; 172 (1 WSYNC)
        lda #TX+8
        ldx #1
        jsr Pos                 ; 173 (1 WSYNC)
        sta WSYNC               ; 174
        sta HMOVE
        sta WSYNC               ; 175
        sta HMCLR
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
        sta WSYNC               ; 176
        sta WSYNC               ; 177
        bit SWCHB               ; Left Diff B(0)=Solid 60fps, A(1)=Scanline
        bvs .go_scan
        jmp .ban_solid_A
.go_scan
        jmp .ban_scan_A

; ------------------------------------------------------------------
; ZONE 6: 48-PIXEL 12-COLUMN STATUS BANNER (14 lines: 178..191)
; Solid 60fps zero-flicker default (Left Diff B), Scanline option (Left Diff A).
; ------------------------------------------------------------------
        ALIGN 256
.ban_solid_A
        sta WSYNC               ; Line A
        ldy ban_row             ; 3
        lda BanC0,y             ; 7
        sta GRP0                ; 10
        lda BanC1,y             ; 14
        sta GRP1                ; 17
        lda BanC2,y             ; 21
        sta GRP0                ; 24
        lda BanC5,y             ; 28
        sta tmp                 ; 31
        ldx BanC4,y             ; 35
        lda BanC3,y             ; 39
        ldy tmp                 ; 42
        sta GRP1                ; 45  timed
        stx GRP0                ; 48  timed
        sty GRP1                ; 51  timed
        sta GRP0                ; 54  timed
        sta WSYNC               ; Line B (19 cycles headroom!)
        ldy ban_row             ; 3
        lda BanC0,y             ; 7
        sta GRP0                ; 10
        lda BanC1,y             ; 14
        sta GRP1                ; 17
        lda BanC2,y             ; 21
        sta GRP0                ; 24
        lda BanC5,y             ; 28
        sta tmp                 ; 31
        ldx BanC4,y             ; 35
        lda BanC3,y             ; 39
        ldy tmp                 ; 42
        sta GRP1                ; 45  timed
        stx GRP0                ; 48  timed
        sty GRP1                ; 51  timed
        sta GRP0                ; 54  timed
        dec ban_row             ; 59
        dec ban_cnt             ; 64
        bne .ban_solid_A        ; 67 -> WSYNC at 70 <= 76!
        jmp .ban_done

.ban_scan_A
        sta WSYNC               ; Line A (blank)
        lda #0                  ; 2
        sta GRP0                ; 5
        sta GRP1                ; 8
        sta GRP0                ; 11
        ldy ban_row             ; 14
        ldx #7                  ; 16
.ban_w  dex                     ; +34 -> 50
        bne .ban_w              ; 50
        lda BanC0,y             ; 54
        sta GRP0                ; 57
        lda BanC1,y             ; 61
        sta GRP1                ; 64
        lda BanC2,y             ; 68
        sta GRP0                ; 71
        sta WSYNC               ; Line B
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
        sta GRP1                ; 45
        stx GRP0                ; 48
        sty GRP1                ; 51
        sta GRP0                ; 54
        dec ban_row             ; 59
        dec ban_cnt             ; 64
        bne .ban_scan_A         ; 67
        IF >.ban_solid_A != >*
            ECHO "Banner loop crosses page!"
            ERR
        ENDIF
.ban_done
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
        sta WSYNC               ; end of line 191 -> Overscan
        lda #2
        sta VBLANK
        lda #36
        sta TIM64T

        jsr UpdateDuel
        jsr UpdateAudio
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
; StepRNG: 8-bit maximal-length Galois LFSR (polynomial $B8, 255 states)
; ------------------------------------------------------------------
        SUBROUTINE
StepRNG lda rng
        lsr
        bcc .no_xor
        eor #$B8
.no_xor sta rng
        rts

; ------------------------------------------------------------------
; ResetDuel: stand both gunslingers back up in ST_READY
; ------------------------------------------------------------------
        SUBROUTINE
ResetDuel
        lda #ST_READY
        sta state
        lda #P_STANCE
        sta p0_pose
        sta p1_pose
        lda #0
        sta bluff_cnt
        sta react
        sta shot_sfx
        sta bullet_dir
        sta flash_col
        lda #60
        sta bullet_x
        rts

; ------------------------------------------------------------------
; UpdateDuel: SELECT preset cycle + Fire edge + standoff state machine
; ------------------------------------------------------------------
        SUBROUTINE
UpdateDuel
        ; Slowly roll horizon tumbleweed across the canyon floor!
        lda frame
        and #$03
        bne .tw_done
        inc tumble_x
        lda tumble_x
        cmp #150
        bcc .tw_done
        lda #10
        sta tumble_x
.tw_done

        ; Advance bullet streak if flying
        lda bullet_dir
        beq .bul_done
        cmp #1
        beq .bul_r
        ; Right -> Left (opponent bullet)
        lda bullet_x
        sec
        sbc #8
        cmp #PLAYER_X+8
        bcc .bul_stop
        sta bullet_x
        jmp .bul_done
.bul_r  ; Left -> Right (player bullet)
        lda bullet_x
        clc
        adc #8
        cmp #OPP_X
        bcs .bul_stop
        sta bullet_x
        jmp .bul_done
.bul_stop
        lda #0
        sta bullet_dir
.bul_done

        ; Decay gunshot SFX & muzzle flash
        lda #0
        sta flash_col
        lda shot_sfx
        beq .sfx_done
        dec shot_sfx
        cmp #19                 ; 2-frame bright muzzle flash!
        bcc .sfx_done
        lda #$0E
        sta flash_col
.sfx_done

        ; SELECT edge: cycle Drifter/Noon -> Gunhand/Sunset -> Deadeye/Dusk
        lda SWCHB
        and #$02
        cmp sel_prev
        beq .no_sel
        sta sel_prev
        cmp #0
        bne .no_sel
        inc preset
        lda preset
        cmp #3
        bcc .sel_rst
        lda #0
        sta preset
.sel_rst
        jsr ResetDuel
.no_sel

        ; Read Fire button edge (tmp = 1 if freshly pressed this frame!)
        lda #0
        sta tmp
        lda INPT4
        and #$80
        cmp fire_prev
        beq .no_fire
        sta fire_prev
        cmp #0
        bne .no_fire
        lda #1
        sta tmp
.no_fire

        ; ---- State Machine ----
        lda state
        cmp #ST_READY
        beq .do_ready
        cmp #ST_WAIT
        beq .do_wait
        cmp #ST_TWITCH
        bne .go_res
        jmp .do_twitch
.go_res jmp .do_result

; --- ST_READY: press Fire to start standoff ---
.do_ready
        lda tmp
        beq .ud_ret
        lda #ST_WAIT
        sta state
        lda #P_STANCE
        sta p0_pose
        sta p1_pose
        lda #0
        sta bluff_cnt
        sta react
        lda #50
        sta hb_timer
        ; Random standoff wait: 110..237 frames (~1.8 to 4.0 seconds)
        jsr StepRNG
        lda rng
        and #$7F
        clc
        adc #110
        sta wait_lo
        ; Drifter (preset 0) never bluffs so you learn the clean real flinch!
        ; Gunhand (1) and Deadeye (2) have a ~50% chance of a false-twitch bluff!
        lda preset
        beq .no_bluff_roll
        jsr StepRNG
        lda rng
        and #$01
        beq .no_bluff_roll
        lda wait_lo
        lsr                     ; bluff happens around halfway through wait!
        clc
        adc #10
        sta bluff_at
        rts
.no_bluff_roll
        lda #0
        sta bluff_at
.ud_ret rts

; --- ST_WAIT: tension builds; optional bluff; drawing early = SHOT FIRST! ---
.do_wait
        lda tmp
        beq .wait_tick
        ; Player drew BEFORE the real twitch -> SHOT FIRST!
        lda #2                  ; outcome = SHOT FIRST
        sta outcome
        lda #P_FIRE
        sta p0_pose
        lda #P_DOWN
        sta p1_pose
        lda #1
        sta bullet_dir
        lda #PLAYER_X+14
        sta bullet_x
        lda #20
        sta shot_sfx
        lda #45
        sta res_timer
        lda #ST_RESULT
        sta state
        rts

.wait_tick
        ; Handle active bluff pose countdown (14 frames of false twitch)
        lda bluff_cnt
        beq .chk_bluff_trig
        dec bluff_cnt
        bne .wait_dec
        lda #P_STANCE           ; return from bluff back to stance!
        sta p1_pose
        jmp .wait_dec
.chk_bluff_trig
        lda bluff_at
        beq .wait_dec
        cmp wait_lo
        bne .wait_dec
        ; Trigger false-twitch bluff!
        lda #0
        sta bluff_at
        lda #14
        sta bluff_cnt
        lda #P_BLUFF
        sta p1_pose

.wait_dec
        dec wait_lo
        bne .ud_ret
        ; REAL TWITCH TELL!! Opponent reaches for iron!
        ; Place M0 right beside opponent's holster for the gleaming steel-glint tell!
        lda #ST_TWITCH
        sta state
        lda #P_TWITCH
        sta p1_pose
        lda #OPP_X-6
        sta bullet_x
        lda #0
        sta react
        sta bluff_cnt
        rts

; --- ST_TWITCH: reaction window open! Watch the opponent's tell & draw! ---
.do_twitch
        lda tmp
        beq .twitch_tick
        ; Player drew cleanly during the reaction window!
        lda #0                  ; CLEAN DRAW!
        ldx react
        cpx #13                 ; <= 12 frames (~200ms) -> LIGHTNING!
        bcs .clean_set
        lda #1                  ; LIGHTNING!
.clean_set
        sta outcome
        lda #P_FIRE
        sta p0_pose
        lda #P_DOWN
        sta p1_pose
        lda #1
        sta bullet_dir
        lda #PLAYER_X+14
        sta bullet_x
        lda #20
        sta shot_sfx
        lda #45
        sta res_timer
        lda #ST_RESULT
        sta state
        rts

.twitch_tick
        inc react
        ldx preset
        lda react
        cmp OppWindow,x         ; exceeded opponent's draw speed?
        bcs .opp_wins
        rts
.opp_wins
        ; TOO SLOW! Opponent whips iron and fires first!
        lda #3                  ; outcome = TOO SLOW
        sta outcome
        lda #P_DOWN
        sta p0_pose
        lda #P_FIRE
        sta p1_pose
        lda #2
        sta bullet_dir
        lda #OPP_X-4
        sta bullet_x
        lda #20
        sta shot_sfx
        lda #45
        sta res_timer
        lda #ST_RESULT
        sta state
        rts

; --- ST_RESULT: smoke clears, then Fire resets for fresh standoff ---
.do_result
        lda res_timer
        beq .res_ready
        dec res_timer
        rts
.res_ready
        lda tmp
        beq .res_ret
        jsr ResetDuel
.res_ret
        rts

; ------------------------------------------------------------------
; UpdateAudio: 2-channel TIA sound design
;   Ch 0: Frontier desert wind (soft noise sweep) OR gunshot crack
;   Ch 1: Tension heartbeat (lub-dub, quickening) OR bluff rustle / draw snap / boom
; ------------------------------------------------------------------
        SUBROUTINE
UpdateAudio
        ; Priority 1: Booming Six-Shooter Gunshot!
        lda shot_sfx
        beq .aud_no_shot
        lda #$08                ; bright white noise crack
        sta AUDC0
        lda #22
        sec
        sbc shot_sfx            ; sweeping downward echo pitch!
        sta AUDF0
        lda shot_sfx
        lsr                     ; volume decays 10 -> 0
        sta AUDV0

        ; Low-end punch on Channel 1 for first 12 frames of shot
        lda shot_sfx
        cmp #8
        bcc .shot_c1_off
        lda #$07
        sta AUDC1
        lda #$1A
        sta AUDF1
        lda shot_sfx
        lsr
        sta AUDV1
        rts
.shot_c1_off
        lda #0
        sta AUDV1
        rts

.aud_no_shot
        ; Priority 2: ST_TWITCH — wind cuts dead + unmistakable metallic hammer-cock / leather snap!
        lda state
        cmp #ST_TWITCH
        bne .aud_wind
        lda #0
        sta AUDV0               ; wind cuts dead on the tell!
        lda react
        cmp #7
        bcs .tw_quiet
        cmp #3
        bcc .tw_click
        ; Frames 3..6: crisp leather draw slap
        lda #$08
        sta AUDC1
        lda #$04
        sta AUDF1
        lda #6
        sta AUDV1
        rts
.tw_click
        ; Frames 0..2: sharp metallic hammer click!
        lda #$0C
        sta AUDC1
        lda #$02
        sta AUDF1
        lda #7
        sta AUDV1
        rts
.tw_quiet
        lda #0
        sta AUDV1
        rts

.aud_wind
        ; Channel 0: Soft desert wind breathing gently across the canyon
        lda #$08                ; polynomial white noise
        sta AUDC0
        ; Slow triangle wave for wind pitch ($17..$1E)
        lda frame
        lsr
        lsr
        lsr
        and #$0F
        cmp #8
        bcc .w_up
        eor #$0F
.w_up   clc
        adc #$17
        sta AUDF0
        ; Gentle wind volume (1..2 in ready/result, 2..3 during tense standoff)
        lda state
        cmp #ST_WAIT
        beq .w_tense
        lda #1
        sta AUDV0
        lda #0
        sta AUDV1
        rts
.w_tense
        lda frame
        lsr
        lsr
        lsr
        lsr
        and #$01
        clc
        adc #1
        sta AUDV0

        ; Channel 1 during ST_WAIT: Bluff spur rustle OR ominous LUB-DUB heartbeat!
        lda bluff_cnt
        cmp #11
        bcc .aud_hb
        lda #$08
        sta AUDC1
        lda #$06
        sta AUDF1
        lda #3
        sta AUDV1
        rts

.aud_hb
        dec hb_timer
        bne .hb_play
        ; Reload heartbeat period: 54 frames normally, quickens to 36 as wait < 64!
        lda #54
        ldx wait_lo
        cpx #64
        bcs .hb_set
        lda #36
.hb_set sta hb_timer
.hb_play
        lda hb_timer
        cmp #15
        bcs .hb_off
        cmp #10
        bcs .hb_lub
        cmp #7
        bcs .hb_off
        cmp #2
        bcs .hb_dub
.hb_off lda #0
        sta AUDV1
        rts
.hb_lub ; First thump (LUB)
        lda #$0C
        sta AUDC1
        lda #$1F
        sta AUDF1
        lda #5
        sta AUDV1
        rts
.hb_dub ; Second thump (DUB, slightly stronger & higher)
        lda #$0C
        sta AUDC1
        lda #$1B
        sta AUDF1
        lda #6
        sta AUDV1
        rts

; ------------------------------------------------------------------
; PrepFrame: sets gunslinger sprite/colour pointers & status banner!
; ------------------------------------------------------------------
        SUBROUTINE
PrepFrame
        ldx p0_pose
        lda PoseLo,x
        sta p0_gfx
        lda PoseHi,x
        sta p0_gfx+1

        ldx p1_pose
        lda PoseLo,x
        sta p1_gfx
        lda PoseHi,x
        sta p1_gfx+1

        lda #<PlayerCol
        sta p0_col
        lda #>PlayerCol
        sta p0_col+1

        ; Opponent uses gleaming eyes/holster palette during real TWITCH tell!
        lda p1_pose
        cmp #P_TWITCH
        beq .opp_tw_col
        lda #<OppCol
        sta p1_col
        lda #>OppCol
        sta p1_col+1
        jmp .pick_ban
.opp_tw_col
        lda #<OppTwitchCol
        sta p1_col
        lda #>OppTwitchCol
        sta p1_col+1

.pick_ban
        lda state
        cmp #ST_READY
        bne .pb_not_rdy
        lda preset              ; 0=DRIFTER FIRE, 1=GUNHAND FIRE, 2=DEADEYE FIRE
        sta banner_id
        rts
.pb_not_rdy
        cmp #ST_RESULT
        beq .pb_res
        ; Both ST_WAIT and ST_TWITCH keep "HOLD STEADY " so you watch the
        ; opponent's physical twitch tell with your own eyes!
        lda #3
        sta banner_id
        rts
.pb_res
        lda outcome
        clc
        adc #4                  ; 0..3 -> 4=CLEAN DRAW, 5=LIGHTNING, 6=SHOT FIRST, 7=TOO SLOW
        sta banner_id
        rts

; ------------------------------------------------------------------ DATA
        include "tables.inc"

        ECHO "ROM free:", [$FFFA - *]d, "bytes"

        ORG $FFFA
        .word Start, Start, Start
