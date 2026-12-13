; ride_logic.inc: Room 3 — Full-192-Line Horizon Ride logic, 40-col ridge packer,
; real Cinder Basin horizon landmark projector, Water/Stamina gauge builder,
; and dynamic 12-char solid 48-pixel banner builder (SL_RIDE_LOGIC).

        EMIT_RIDE_LM_POS

; ------------------------------------------------------------------ RideInitImpl
        SUBROUTINE
RideInitImpl
        lda #0
        sta rd_dist
        sta rd_msg
        sta rd_mtmr
        sta rd_nu
        lda #<LmEmpty
        sta rd_sp0
        sta rd_sp1
        lda #>LmEmpty
        sta rd_sp0+1
        sta rd_sp1+1
        lda #<MesaCol
        sta rd_sc0
        sta rd_sc1
        lda #>MesaCol
        sta rd_sc0+1
        sta rd_sc1+1
        lda #76
        sta rd_l0_x
        lda #120
        sta rd_l1_x
        lda #$01                ; bit 0 = rebuild 48px banner immediately!
        sta rd_hud
        bit gflags              ; arrived from Map's F:CAMP? Show "CAMPED  DAWN"!
        bpl .chk_hf
        lda #2
        sta rd_msg
        lda #100
        sta rd_mtmr
        bne .no_ic
.chk_hf lda gflags              ; arrived from Map cursor auto-face? Flash "HEAD: ..."!
        and #$20
        beq .no_ic
        lda gflags
        and #$DF
        sta gflags
        lda #5
        sta rd_msg
        lda #55
        sta rd_mtmr
.no_ic
        jsr UpdateSkyGnd
        jsr UpdateGauges
        ldx #0
        jmp CallPackTier        ; Tier 0 now (~1,150 cyc); Tier 1/2 & Landmarks next frames!

; ------------------------------------------------------------------ RideWorkImpl
; A = 0 (VBLANK, fresh input) or 1 (Overscan).
; Note: rd_dist bit 7 ($80) = pending sector move dir (bits 0..1: 0=N,1=E,2=S,3=W).
        SUBROUTINE
RideWorkImpl
        bit rd_dist
        bpl .no_pend
        jmp CompletePendingMove
.no_pend
        cmp #0
        beq .part0
        jmp .part1
.part0
        ; --- Part 0 (VBLANK): Input, Display Sync, Movement ---
        jsr SyncDisplay

        ; Deferred WitnessRider tick / camp settlement (runs in clean VBLANK, max 1 FAR deep!)
        ; Advances 4 steps/frame while camped -> settles <= 4 frames (~66ms) with 262-line lock!
        bit gflags
        bpl .chk_wt1
        ldy #ST_WIT_CNT
        jsr StReadByte
        beq .chk_wt1
        lda #4
        FAR_A SL_WIRE, WireTickWitnesses
        rts
.chk_wt1
        lda rd_hud
        and #$04
        beq .chk_sel_r
        lda rd_hud
        and #$FB
        sta rd_hud
        ldy #ST_WIT_CNT
        jsr StReadByte
        beq .chk_sel_r
        lda #1
        FAR_A SL_WIRE, WireTickWitnesses
        rts
.chk_sel_r

        ; SELECT -> 96x80 Territory Map (save player pos as cursor in RAM_STATE!)
        lda btnNew
        and #$02
        beq .chk_rst
        lda px
        ldy #ST_CURX
        jsr StWriteByte
        lda py
        ldy #ST_CURY
        jsr StWriteByte
        lda #ROOM_MAP
        sta nextroom
        rts

.chk_rst
        ; RESET -> Western Title Screen
        lda btnNew
        and #$01
        beq .chk_mtmr
        lda #ROOM_TITLE
        sta nextroom
        rts

.chk_mtmr
        lda rd_mtmr
        beq .chk_tp
        dec rd_mtmr
        bne .chk_camp
        lda #$01                ; message expired -> rebuild 48px banner!
        ora rd_hud
        sta rd_hud
        bne .chk_camp
.chk_tp ; Standing in a town (not camped)? Toggle banner between name & "FIRE: TOWN! "!
        bit gflags
        bmi .chk_camp
        lda sec_lm
        cmp #LM_TOWNS
        bcs .chk_camp
        lda frame
        and #$7F
        beq .tp_tog
        cmp #$50
        bne .chk_camp
.tp_tog lda #$01
        ora rd_hud
        sta rd_hud

.chk_camp
        ; DOWN: toggle Camp mode anywhere!
        lda joyNew
        and #$20                ; DOWN
        bne .do_camp
        ; FIRE: if camped -> break camp; if standing in an Iron Line town -> ENTER TOWN STREET!
        ; Otherwise -> Make Camp!
        lda btnNew
        and #$80                ; FIRE
        beq .chk_pan
        bit gflags
        bmi .break_camp
        lda sec_lm
        cmp #LM_TOWNS
        bcs .do_camp
        ldy #ST_TOWN_ID
        jsr StWriteByte
        lda #36
        ldy #ST_STREET_X
        jsr StWriteByte
        lda #ROOM_STREET
        sta nextroom
        rts
.do_camp
        bit gflags
        bmi .break_camp
        FAR SL_BASIN, MakeCamp
        lda #2                  ; "CAMPED  DAWN"
        sta rd_msg
        lda #100
        sta rd_mtmr
        lda #$01
        sta rd_hud
        jsr UpdateSkyGnd
        jsr UpdateGauges
        rts

.break_camp
        jsr ClearCamp
        jmp .part0_end

ClearCamp
        lda gflags
        and #$7F
        sta gflags
        lda #0
        sta rd_mtmr
        lda #$01
        sta rd_hud
        jmp UpdateSkyGnd

.chk_pan
        lda joy
        and #$C0                ; LEFT ($40) or RIGHT ($80)?
        beq .chk_up
        lda az
        clc
        adc #32
        rol
        rol
        rol
        and #3
        sta r0                  ; previous cardinal dir (0..3)
        lda joy
        and #$40                ; LEFT
        beq .pan_r
        lda az
        sec
        sbc #2
        jmp .pan_st
.pan_r  lda az
        clc
        adc #2
.pan_st sta az
        clc
        adc #32
        rol
        rol
        rol
        and #3
        cmp r0
        bne .pan_h
        lda rd_mtmr
        beq .pan_h
        lda rd_msg
        cmp #5
        beq .pan_tm
.pan_h  lda #5                  ; "HEAD: NORTH/EAST/SOUTH/WEST"
        sta rd_msg
        lda #$01
        ora rd_hud
        sta rd_hud
.pan_tm lda #45                 ; ~0.75s heading display after stopping turn
        sta rd_mtmr

.chk_up ; UP: ride forward! (breaks camp if camped)
        lda joy
        and #$10
        bne .do_up
        jmp .part0_end
.do_up  bit gflags
        bpl .riding_fwd
        jsr ClearCamp
.riding_fwd
        ; Alkali drags at half speed (1 vs 2)!
        lda sec_attr
        and #3
        bne .spd_norm
        inc rd_scr
        inc rd_scr
        inc rd_dist
        jmp .chk_step
.spd_norm
        lda rd_scr
        clc
        adc #3
        sta rd_scr
        inc rd_dist
        inc rd_dist

.chk_step
        lda rd_dist
        cmp #64
        bcc .part0_end

        ; Nearest cardinal direction: (az + 32) >> 6 -> 0=N, 1=E, 2=S, 3=W
        lda az
        clc
        adc #32
        rol
        rol
        rol
        and #3
        ora #$80
        sta rd_dist
        jmp CompletePendingMove

.part0_end
        jsr UpdateSkyGnd
        jsr UpdateGauges
        lda rd_hud
        and #$01
        beq .p0_ridge
        jmp BuildRideBanner     ; ~650 cycles -> fits easily in VBLANK!
.p0_ridge
        ; Pack ridge Tier 0 on even frames, Tier 1 on odd frames (<= 1,150 cycles -> tons of VBLANK margin!)
        lda frame
        and #1
        tax
        jmp CallPackTier

; --- Part 1 (Overscan, 29-30 lines = ~2,176 cycles): 4 ultra-light phases (<= 1,580 cyc each!) ---
;   frame&3 == 0: PackOneTier(2)              (~1,150 cyc)
;   frame&3 == 1: ProjectLandmarks0 (0..7)    (~1,200 cyc)
;   frame&3 == 2: ProjectLandmarks1 (8..15)   (~1,200 cyc)
;   frame&3 == 3: ProjectLandmarks2 (16..23) + ProjectApply (~1,580 cyc)
.part1  lda frame
        and #3
        beq .p1_t2
        cmp #1
        beq .p1_lm0
        cmp #2
        beq .p1_lm1
        lda rd_hud
        and #$02
        beq .p1_done
        jmp ProjectLandmarks2   ; landmarks 16..23 + apply
.p1_lm0 lda rd_hud
        ora #$02                ; mark scan chain valid
        sta rd_hud
        jmp ProjectLandmarks0   ; landmarks 0..7
.p1_lm1 lda rd_hud
        and #$02
        beq .p1_done
        jmp ProjectLandmarks1   ; landmarks 8..15
.p1_t2  ldx #2
CallPackTier
        FAR SL_BASIN, PackOneTier
.p1_done
        rts

; ------------------------------------------------------------------ Pending Sector Move
        SUBROUTINE
CompletePendingMove
        lda rd_dist
        and #3
        tax
        lda px
        clc
        adc RdDirDX,x
        bmi .blocked
        cmp #16
        bcs .blocked
        sta r0                  ; nx
        lda py
        clc
        adc RdDirDY,x
        bmi .blocked
        cmp #16
        bcs .blocked
        asl
        asl
        asl
        asl
        ora r0
        FAR_A SL_BASIN, GalSeekStep
        bcc .still_seeking
        ; Only run StepTravel now if >= 18 ticks (~1,150 cycles) remain! Else run next phase (0 seek)!
        TIME_LEFT 18
        bcc .still_seeking
        lda rd_dist
        and #3
        pha
        lda #0
        sta rd_dist
        pla
        FAR_A SL_BASIN, StepTravel
        cmp #1
        beq .m_ref
        cmp #2
        beq .m_col
        jmp .m_hud
.m_ref  lda #1                  ; "CANTEEN FULL"
        sta rd_msg
        lda #90
        sta rd_mtmr
        jmp .m_hud
.m_col  lda #3                  ; "WOKE IN TOWN"
        sta rd_msg
        lda #120
        sta rd_mtmr
.m_hud  lda #$05                ; bit 0 = rebuild banner, bit 2 = tick witnesses (1 step)!
        sta rd_hud
        jsr UpdateSkyGnd
        jmp UpdateGauges

.blocked
        lda #0
        sta rd_dist
        lda #4                  ; "BASIN BORDER"
        sta rd_msg
        lda #80
        sta rd_mtmr
        lda #$01
        sta rd_hud
.still_seeking
        rts

RdDirDX .byte 0, 1, 0, $FF
RdDirDY .byte $FF, 0, 1, 0

; ------------------------------------------------------------------ Sky, Ground & Gauges
        SUBROUTINE
UpdateSkyGnd
        ldx tick
        cpx #24
        bcc .ok
        ldx #0
.ok     lda TickToSky,x
        sta rd_sky
        lda TickToLight,x
        sta t0
        lda sec_attr
        and #3
        asl
        asl
        ora t0
        sta rd_gnd
        rts

TickToSky
        .byte 0, 1, 2, 3, 4, 5, 5, 6, 7, 8, 9, 10
        .byte 11, 12, 13, 14, 15, 15, 14, 13, 12, 12, 11, 0
TickToLight
        .byte 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 2
        .byte 2, 3, 3, 3, 3, 3, 3, 3, 3, 3, 2, 0

; UpdateGauges: converts `water` (0..16) -> left PF1 bar (0..8 pips)
; and `stamina` (0..20) -> right PF1 bar (0..8 pips).
        SUBROUTINE
UpdateGauges
        lda water
        cmp #9
        bcc .w_ok
        lda #8
.w_ok   tax
        lda BarMask,x
        sta rd_cmp_l
        lda stamina
        lsr                     ; 0..10 -> 0..8
        cmp #9
        bcc .s_ok
        lda #8
.s_ok   tax
        lda BarMask,x
        sta rd_cmp_r
        rts

BarMask .byte $00, $80, $C0, $E0, $F0, $F8, $FC, $FE, $FF

; ------------------------------------------------------------------ Dynamic 12-Char 48px Banner!
; BuildRideBanner: formats a 12-char string into a tiny scratch buffer and packs
; it into ZP `ban_buf` via fixed-slice `PackBan48`!
; Note: uses ban_buf+0..11 briefly? NO — PackBan48 writes to ban_buf, so we build
; the 12 ASCII chars in `ban_buf+18..29`? Wait: PackBan48 writes 0..29 sequentially
; (pair 0 -> 0..4, pair 1 -> 5..9, ... pair 5 -> 25..29)!
; Even cleaner: we have 12 bytes of RAM_STATE scratch at $38..$43? No, PackBan48 reads
; from ROM or ZP! Look: if we write the 12 ASCII chars into `ban_buf+18..29`?
; Pair 0 reads +18,+19 and writes 0..4 (safe!)
; Pair 1 reads +20,+21 and writes 5..9 (safe!)
; Pair 2 reads +22,+23 and writes 10..14 (safe!)
; Pair 3 reads +24,+25 and writes 15..19 (safe!)
; Pair 4 reads +26,+27 and writes 20..24 (safe!)
; Pair 5 reads +28,+29 and writes 25..29 (reads BOTH bytes BEFORE writing 25..29 -> 100% SAFE!)
; ZERO EXTRA ZP BYTES NEEDED!!
BAN_STR = ban_buf + 18

        SUBROUTINE
BuildRideBanner
        lda rd_hud
        and #$FC                ; clear bit 0 (banner built) & bit 1 (half-0 invalidated)
        sta rd_hud

        ; Fill BAN_STR (12 chars) with spaces
        lda #' 
        ldx #11
.clr    sta BAN_STR,x
        dex
        bpl .clr

        ; Check temporary message first
        lda rd_mtmr
        beq .norm
        ldx rd_msg
        beq .norm
        cpx #5                  ; 5 = live "HEAD: NORTH/EAST/SOUTH/WEST"!
        beq .do_head
        dex
        lda RdMsgLo,x
        ldy RdMsgHi,x
        sty mw+1
        sta mw
        bne .cp12m

.do_head
        ldy #5
.hd_c   lda StrHead6,y
        sta BAN_STR,y
        dey
        bpl .hd_c
        lda az
        clc
        adc #32
        rol
        rol
        rol
        and #3
        tax
        lda DirOff4,x
        tax
        ldy #0
.hd_d   lda DirStr20,x
        sta BAN_STR+6,y
        inx
        iny
        cpy #5
        bne .hd_d
        jmp .pack

.norm   ; Camped?
        bit gflags
        bpl .chk_twp
        lda #<RMsg2             ; "CAMPED  DAWN"
        ldx #>RMsg2
        bne .cp12
.chk_twp
        ; In an Iron Line town? Alternate town name & "FIRE: TOWN! " every ~1.5s!
        lda sec_lm
        cmp #LM_TOWNS
        bcs .riding
        lda frame
        and #$7F
        cmp #$50
        bcc .riding
        lda #<RMsg5             ; "FIRE: TOWN! "
        ldx #>RMsg5
.cp12   sta mw
        stx mw+1
.cp12m  ldy #11
.cc     lda (mw),y
        sta BAN_STR,y
        dey
        bpl .cc
        jmp .pack

.riding ; Format "X-YY NNNNNNN" (e.g. "H-13 REDWATR" or "H-9  POLE 10" or "G-10 PRAIRIE")
        lda px
        clc
        adc #'A
        sta BAN_STR+0
        lda #'-
        sta BAN_STR+1
        lda py
        clc
        adc #1                  ; 1..16
        cmp #10
        bcc .y1
        sec
        sbc #10
        clc
        adc #'0
        sta BAN_STR+3
        lda #'1
        sta BAN_STR+2
        jmp .name
.y1     clc
        adc #'0
        sta BAN_STR+2

.name   lda sec_lm
        bmi .bio
        tax
        lda RdLmNameLo,x
        sta mw
        lda RdLmNameHi,x
        sta mw+1
        jmp .copy7
.bio    lda sec_attr
        and #3
        tax
        lda RdBioLo,x
        sta mw
        lda RdBioHi,x
        sta mw+1
.copy7  ldy #6
.c7     lda (mw),y
        sta BAN_STR+5,y
        dey
        bpl .c7

.pack   lda #<BAN_STR
        sta tptr
        lda #>BAN_STR
        sta tptr+1
        jmp PackBan48

RdMsgLo    .byte <RMsg1,<RMsg2,<RMsg3,<RMsg4
RdMsgHi    .byte >RMsg1,>RMsg2,>RMsg3,>RMsg4
RMsg1      .byte "CANTEEN FULL"
RMsg2      .byte "CAMPED  DAWN"
RMsg3      .byte "WOKE IN TOWN"
RMsg4      .byte "BASIN BORDER"
RMsg5      .byte "FIRE: TOWN! "
StrHead6   .byte "HEAD: "
DirOff4    .byte 0, 5, 10, 15
DirStr20   .byte "NORTHEAST SOUTH"
           .byte "WEST "

RdBioLo    .byte <RBio0,<RBio1,<RBio2,<RBio3
RdBioHi    .byte >RBio0,>RBio1,>RBio2,>RBio3
RBio0      .byte "ALKALI "
RBio1      .byte "CANYON "
RBio2      .byte "PRAIRIE"
RBio3      .byte "PINE   "

; ------------------------------------------------------------------ Horizon Landmarks (3x8 slices)
        SUBROUTINE
ProjectLandmarks0
        lda #0
        sta rd_lm_slots+0
        sta rd_lm_slots+3
        lda #$FF
        sta rd_lm_slots+1
        sta rd_lm_slots+4
        ldx #0
        lda #8
        sta fsave
        jmp ProjectScanRange

ProjectLandmarks1
        ldx #8
        lda #16
        sta fsave
        jmp ProjectScanRange

ProjectLandmarks2
        ldx #16
        lda #LM_COUNT
        sta fsave
        jsr ProjectScanRange
        jmp ProjectApply

        SUBROUTINE
ProjectScanRange
.scan   stx mb
        lda RdLmPos,x
        sta t0
        and #$0F
        sec
        sbc px
        sta r0
        lda t0
        lsr
        lsr
        lsr
        lsr
        sec
        sbc py
        sta r1

        ora r0
        bne .has_d
        jmp .next_lm
.has_d  lda r0
        bpl .ax
        eor #$FF
        clc
        adc #1
.ax     sta r2
        lda r1
        bpl .ay
        eor #$FF
        clc
        adc #1
.ay     clc
        adc r2
        cmp #7
        bcc .dist_ok
        jmp .next_lm
.dist_ok sta r2

        jsr CalcBearing
        sec
        sbc az
        bpl .pos_d
        cmp #$D4
        bcc .next_lm
        jmp .in_fov
.pos_d  cmp #45
        bcs .next_lm

.in_fov sta t0
        cmp #$80
        ror
        clc
        adc t0
        clc
        adc #76
        cmp #16
        bcs .x_lo
        lda #16
.x_lo   cmp #140
        bcc .x_ok
        lda #140
.x_ok   sta t0

        ldx mb
        lda RdLmFlags,x
        pha
        and #$30
        beq .is_town
        pla
        and #$08
        bne .is_smoke
        lda mb
        cmp #20
        bcs .is_smoke
        lda #1
        jmp .got_type
.is_town
        pla
        lda #3
        jmp .got_type
.is_smoke
        lda #2

.got_type
        pha
        lda r2
        cmp rd_lm_slots+1
        bcs .try_s1
        lda rd_lm_slots+0
        sta rd_lm_slots+3
        lda rd_lm_slots+1
        sta rd_lm_slots+4
        lda rd_lm_slots+2
        sta rd_lm_slots+5
        pla
        sta rd_lm_slots+0
        lda r2
        sta rd_lm_slots+1
        lda t0
        sta rd_lm_slots+2
        jmp .next_lm

.try_s1 lda r2
        cmp rd_lm_slots+4
        bcs .drop
        pla
        sta rd_lm_slots+3
        lda r2
        sta rd_lm_slots+4
        lda t0
        sta rd_lm_slots+5
        jmp .next_lm
.drop   pla

.next_lm
        ldx mb
        inx
        cpx fsave
        bcs .done_scan
        jmp .scan
.done_scan
        rts

        SUBROUTINE
ProjectApply
        lda rd_lm_slots+0
        bne .set_s0
        lda #24
        sec
        sbc az
        bpl .fb_p
        cmp #$D4
        bcc .set_s0
        jmp .fb_in
.fb_p   cmp #45
        bcs .set_s0
.fb_in  clc
        adc #76
        sta rd_lm_slots+2
        lda #1
        sta rd_lm_slots+0
        lda #5
        sta rd_lm_slots+1

.set_s0 lda rd_lm_slots+0
        ldx rd_lm_slots+1
        jsr ResolveSprite
        lda mw
        sta rd_sp0
        lda mw+1
        sta rd_sp0+1
        lda fvec
        sta rd_sc0
        lda fvec+1
        sta rd_sc0+1
        lda r0
        sta rd_nu               ; low nibble = NUSIZ0 ($00 or $05)
        lda rd_lm_slots+2
        bne .x0_ok
        lda #76
.x0_ok  sta rd_l0_x

        lda rd_lm_slots+3
        ldx rd_lm_slots+4
        jsr ResolveSprite
        lda mw
        sta rd_sp1
        lda mw+1
        sta rd_sp1+1
        lda fvec
        sta rd_sc1
        lda fvec+1
        sta rd_sc1+1
        lda r0
        asl
        asl
        asl
        asl
        ora rd_nu               ; high nibble = NUSIZ1
        sta rd_nu
        lda rd_lm_slots+5
        bne .x1_ok
        lda #120
.x1_ok  sta rd_l1_x
        rts

        SUBROUTINE
CalcBearing
        lda r0
        bpl .dxp
        eor #$FF
        clc
        adc #1
.dxp    sta mw
        lda r1
        bpl .dyp
        eor #$FF
        clc
        adc #1
.dyp    sta mw+1

        lda mw
        beq .vert
        lda mw+1
        beq .horiz
        lda mw
        lsr
        cmp mw+1
        bcs .horiz
        lda mw+1
        lsr
        cmp mw
        bcs .vert

        lda r1
        bmi .dn
        lda r0
        bmi .dsw
        lda #96
        rts
.dsw    lda #160
        rts
.dn     lda r0
        bmi .dnw
        lda #32
        rts
.dnw    lda #224
        rts

.vert   lda r1
        bmi .vn
        lda #128
        rts
.vn     lda #0
        rts

.horiz  lda r0
        bmi .hw
        lda #64
        rts
.hw     lda #192
        rts

        SUBROUTINE
ResolveSprite
        cmp #0
        beq .empty
        ldy #0
        sty r0
        cpx #2
        bcc .s_near
        cpx #4
        bcc .s_mid
        ldy #0
        jmp .lookup
.s_near ldy #$05
        sty r0
        ldy #2
        jmp .lookup
.s_mid  ldy #1

.lookup sec
        sbc #1
        tax
        lda TypeColLo,x
        sta fvec
        lda TypeColHi,x
        sta fvec+1
        tya
        clc
        adc TypeBase,x
        tax
        lda SprGfxLo,x
        sta mw
        lda SprGfxHi,x
        sta mw+1
        rts

.empty  lda #<LmEmpty
        sta mw
        lda #>LmEmpty
        sta mw+1
        lda #<MesaCol
        sta fvec
        lda #>MesaCol
        sta fvec+1
        lda #0
        sta r0
        rts

TypeBase  .byte 0, 3, 6
TypeColLo .byte <MesaCol, <SmokeCol, <TowerCol
TypeColHi .byte >MesaCol, >SmokeCol, >TowerCol
SprGfxLo
        .byte <MesaFar,  <MesaMid,  <MesaNear
        .byte <SmokeFar, <SmokeMid, <SmokeNear
        .byte <TowerFar, <TowerMid, <TowerNear
SprGfxHi
        .byte >MesaFar,  >MesaMid,  >MesaNear
        .byte >SmokeFar, >SmokeMid, >SmokeNear
        .byte >TowerFar, >TowerMid, >TowerNear
