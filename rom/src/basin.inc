; basin.inc: M1-exact Cinder Basin generator, travel & camp rules (SL_BASIN).
;
; Exact 6507 port of ../model/rng.py, ../model/basin.py, and ../model/game.py.
; Every routine here is called via FarCall from other slices.
;
; Public entry points:
;   BasinNewGame   init a fresh game for `seed` at Redwater (H-13)
;   GalSeed        reset LFSR to sector 0 for current `seed`
;   GalSeek        A = sector idx (0..255) -> walk LFSR to sector idx
;   DecodeSector   A = sector idx (0..255) -> sets sec_attr & sec_lm
;   FindLandmark   A = sector idx (0..255) -> A = landmark id (0..23) or $FF
;   SecHasWater    inspects sec_attr & sec_lm -> Carry set if water available
;   StepTravel     A = dir (0=N, 1=E, 2=S, 3=W) -> moves 1 sector, C=1 if moved,
;                  A = result (0=ok, 1=refilled, 2=collapsed)
;   MakeCamp       rests until next dawn (exact model/game.py:make_camp)
;   GetLmPos       X = landmark id (0..23) -> A = sector idx (y*16 + x)
;   GetLmFlags     X = landmark id (0..23) -> A = LmFlags[x]
;   GetSpanEnds    X = span id (0..7) -> A = SpanAx, Y = SpanAy, t0 = SpanBx, mb = SpanBy

; ------------------------------------------------------------------ LFSR ($B400)
; GalStep: one right-shift step of the 16-bit Galois LFSR (taps $B400).
        SUBROUTINE
GalStep lsr reg+1
        ror reg
        bcc .d
        lda reg+1
        eor #$B4
        sta reg+1
.d      rts

; GalBack: exact inverse of GalStep.
        SUBROUTINE
GalBack lda reg+1
        bpl .z
        eor #$B4
        sta reg+1
        sec
        rol reg
        rol reg+1
        rts
.z      asl reg
        rol reg+1
        rts

; GalStep8: advance LFSR 8 bits (1 sector forward). ~125 cycles! Preserves X, Y.
        SUBROUTINE
GalStep8
        stx t0
        ldx #8
        lda reg+1
.l      lsr
        ror reg
        bcc .n
        eor #$B4
.n      dex
        bne .l
        sta reg+1
        ldx t0
        rts

; GalBack8: step LFSR back 8 bits (exact inverse). ~145 cycles! Preserves X, Y.
; Proof: ((s ^ $B400) << 1) | 1 == ((s << 1) ^ $6800) | 1 (mod $10000).
        SUBROUTINE
GalBack8
        stx t0
        ldx #8
        lda reg+1
.l      asl reg
        rol
        bcc .n
        inc reg
        eor #$68
.n      dex
        bne .l
        sta reg+1
        ldx t0
        rts

; GalSeed: initialise reg to sector 0 = 8 steps from (seed or $ACE1).
        SUBROUTINE
GalSeed lda seed
        ora seed+1
        bne .ok
        lda #$E1
        sta reg
        lda #$AC
        sta reg+1
        jmp .go
.ok     lda seed
        sta reg
        lda seed+1
        sta reg+1
.go     jsr GalStep8
        lda #0
        sta regq
        rts

; GalSeekStep: walk reg from regq toward sector A (0..255), at most 12 sectors
; per call (~1,750 cycles max -> always safe inside VBLANK or Overscan!).
; Returns Carry SET when regq == A (arrived!), Carry CLEAR if more steps needed.
        SUBROUTINE
GalSeekStep
        cmp regq
        beq .arrived
        sta mb                  ; target idx
        ldy #8                  ; max 8 sectors per work phase (<= 1,200 cycles -> always safe!)
        bcc .back
.fwd    jsr GalStep8
        inc regq
        lda regq
        cmp mb
        beq .arrived
        dey
        bne .fwd
        clc
        rts
.back   jsr GalBack8
        dec regq
        lda regq
        cmp mb
        beq .arrived
        dey
        bne .back
        clc
        rts
.arrived
        sec
        rts

; GalSeek: walk reg from regq to sector A (0..255). Preserves Y.
; Only call directly when |A - regq| <= 16 (e.g., StepTravel 1-sector move)!
        SUBROUTINE
GalSeek cmp regq
        beq .done
        sta mb                  ; target idx
        bcc .back
.fwd    jsr GalStep8
        inc regq
        lda regq
        cmp mb
        bne .fwd
        rts
.back   jsr GalBack8
        dec regq
        lda regq
        cmp mb
        bne .back
.done   rts

; ------------------------------------------------------------------ Landmarks
; FindLandmark: A = sector idx (0..255). Returns A = 0..23 or $FF.
        SUBROUTINE
FindLandmark
        ldx #LM_COUNT-1
.l      cmp LmPos,x
        beq .found
        dex
        bpl .l
        lda #$FF
        rts
.found  txa
        rts

GetLmPos
        lda LmPos,x
        rts

GetLmFlags
        lda LmFlags,x
        rts

; GetSpanPts: X = span (0..7) -> r0=Ax, r1=Ay, r2=Bx, t0=By
        SUBROUTINE
GetSpanPts
        lda SpanAx,x
        sta r0
        lda SpanAy,x
        sta r1
        lda SpanBx,x
        sta r2
        lda SpanBy,x
        sta t0
        rts

; ------------------------------------------------------------------ DecodeSector
; DecodeSector: A = sector idx (y*16 + x).
; Matches model/basin.py:sector(seed, pos) bit-for-bit!
; Sets:
;   sec_lm   = 0..23 or $FF
;   sec_attr = (encounter<<6) | (hazard<<4) | (water<<2) | biome
;              biome: 0=alkali, 1=canyon, 2=prairie, 3=pine
;              water: 0=none,   1=dry_wash, 2=creek, 3=spring
        SUBROUTINE
DecodeSector
        pha                     ; save idx
        jsr FindLandmark
        sta sec_lm
        pla
        pha
        jsr GalSeek             ; reg = lo, reg+1 = hi
        pla
        lsr
        lsr
        lsr
        lsr                     ; A = y (0..15)
        cmp #SALT_REACH_ROWS
        bcs .basin

        ; --- Salt Reach (y = 0..3): always alkali, water=none ---
        ; hazard = 2 + (lo & 1), encounter = hi & 1
        lda reg
        and #1
        ora #2                  ; hazard (2 or 3)
        asl
        asl
        asl
        asl                     ; hazard << 4
        sta t0
        lda reg+1
        and #1
        beq .sr_e0
        lda #$40                ; encounter << 6
.sr_e0  ora t0                  ; biome=0, water=0
        sta sec_attr
        rts

.basin  ; --- Rows 4..15 ---
        cmp #7
        bcs .settled
        ; Rows 4..6: biome = lo & 3
        lda reg
        and #3
        jmp .got_bio
.settled
        ; Rows 7..15: ("prairie", "canyon", "prairie", "pine")[lo & 3]
        lda reg
        and #3
        tax
        lda SettledBio,x
.got_bio
        sta sec_attr            ; bits 0..1 = biome

        ; water from wroll = (lo >> 4) & 7
        lda reg
        lsr
        lsr
        lsr
        lsr
        and #7
        tax                     ; X = wroll (0..7)
        lda sec_attr
        bne .non_alk
        ; alkali: dry_wash (1) if wroll == 0 else none (0)
        cpx #0
        bne .wat_done           ; water = 0 already
        lda #$04                ; water = 1 << 2
        ora sec_attr
        sta sec_attr
        jmp .wat_done
.non_alk
        lda WaterLut,x          ; pre-shifted water << 2
        ora sec_attr
        sta sec_attr
.wat_done
        ; hazard = (lo >> 2) & 3 -> shift left 2 to land in bits 4..5!
        lda reg
        and #$0C                ; (lo & $0C) = hazard << 2
        asl
        asl                     ; hazard << 4
        ora sec_attr
        sta sec_attr
        ; encounter = (hi >> 4) & 3 -> shift left 2 to land in bits 6..7!
        lda reg+1
        and #$30                ; (hi & $30) = encounter << 4
        asl
        asl                     ; encounter << 6
        ora sec_attr
        sta sec_attr
        rts

SettledBio  .byte 2, 1, 2, 3                ; prairie, canyon, prairie, pine
WaterLut    .byte $00,$00,$04,$04,$08,$08,$08,$0C ; <2:none, <4:dry_wash, <7:creek, 7:spring

; SecHasWater: Carry SET if current decoded sector (sec_attr, sec_lm) has water.
        SUBROUTINE
SecHasWater
        ldx sec_lm
        bmi .chk_nat
        lda LmFlags,x
        and #$02                ; landmark.has_water
        bne .yes
.chk_nat
        lda sec_attr
        and #$0C                ; water << 2
        cmp #$08                ; creek (2) or spring (3)?
        rts                     ; C=1 if >= 2, else C=0
.yes    sec
        rts

; ------------------------------------------------------------------ NewGame
; BasinNewGame: initialize fresh game at Redwater (H-13) matching model/game.py.
        SUBROUTINE
BasinNewGame
        jsr StClear
BasinInitState
        jsr GalSeed

        lda #START_X
        sta px
        ldy #ST_CURX
        jsr StWriteByte
        lda #START_Y
        sta py
        ldy #ST_CURY
        jsr StWriteByte
        lda #0
        sta az                  ; facing North toward the Dead Line!
        sta tick
        sta gear                ; horse=0, canteen=0 (StClear already zeroed RAM_STATE!)
        lda #1
        sta day
        lda #35
        ldy #ST_CASH_LO
        jsr StWriteByte
        lda #$11                ; rep_iron=1, rep_range=1 (matching model/game.py)
        ldy #ST_REP
        jsr StWriteByte
        lda #$FF                ; no active delivery job
        ldy #ST_JOB_DST
        jsr StWriteByte
        lda #36                 ; default Town Street entry X
        ldy #ST_STREET_X
        jsr StWriteByte
        lda HorseStam           ; 8
        sta stamina
        lda CanteenCap          ; 4
        sta water
        lda #$FF
        sta intact              ; all 8 telegraph spans intact
        lda #$40                ; game_started=1, at_camp=0
        sta gflags

        ; Chart all 7 Iron Line towns & mark them known + Pole Ten known
        ldx #LM_TOWNS-1
.tloop  stx mb
        lda LmPos,x
        tax
        jsr StSetCharted
        ldx mb
        jsr StSetKnownLm
        ldx mb
        dex
        bpl .tloop

        ldx #POLE_TEN_ID
        jsr StSetKnownLm
        ; NOTE: Caller seeks regq -> START_POS via GalSeekStep, then calls DecodeSector!
        rts

; ------------------------------------------------------------------ Travel & Camp
; AdvanceTime: A = ticks to add. Handles day rollover (24 ticks/day) + lineman repairs!
        SUBROUTINE
AdvanceTime
        clc
        adc tick
        ldx #0                  ; rolled_day flag
.wrap   cmp #TICKS_PER_DAY
        bcc .ok
        sec
        sbc #TICKS_PER_DAY
        inc day
        inx
        jmp .wrap
.ok     sta tick
        cpx #0
        beq .done
        jsr BasinCheckRepairs
.done   rts

; BasinCheckRepairs: mends any cut span whose repair_due <= day (0 extra FAR stack!)
        SUBROUTINE
BasinCheckRepairs
        lda intact
        cmp #$FF
        beq .done               ; all 8 spans already live!
        ldx #SPAN_COUNT-1
.lp     lda intact
        and BitMask,x
        bne .nx
        txa
        clc
        adc #ST_REPAIR
        tay
        jsr StReadByte
        beq .nx
        cmp day
        beq .fix
        bcs .nx
.fix    lda intact
        ora BitMask,x
        sta intact
        txa
        clc
        adc #ST_REPAIR
        tay
        lda #0
        jsr StWriteByte
.nx     dex
        bpl .lp
.done   rts

; NearestTown: finds closest Iron Line town (0..6) to (px, py) by Manhattan dist.
; Returns X = town id (0..6).
        SUBROUTINE
NearestTown
        lda #$FF
        sta r0                  ; best_dist
        lda #0
        sta r1                  ; best_id
        ldx #0
.l      ; |px - TownX[x]|
        lda px
        sec
        sbc TownX,x
        bpl .dxp
        eor #$FF
        clc
        adc #1
.dxp    sta t0
        ; |py - TownY[x]|
        lda py
        sec
        sbc TownY,x
        bpl .dyp
        eor #$FF
        clc
        adc #1
.dyp    clc
        adc t0                  ; Manhattan distance
        cmp r0                  ; strictly less? (ties keep lower town id!)
        bcs .next
        sta r0
        stx r1
.next   inx
        cpx #LM_TOWNS
        bne .l
        ldx r1
        rts

; StepTravel: A = cardinal direction (0=N, 1=E, 2=S, 3=W).
; Exact match to model/game.py:move_step(dx, dy, gallop=False).
; Out: Carry SET if moved (A = 0 ok, 1 refilled, 2 collapsed), Carry CLEAR if blocked at edge.
        SUBROUTINE
StepTravel
        tax
        lda px
        clc
        adc DirDX,x
        bmi .blocked
        cmp #16
        bcs .blocked
        sta r0                  ; nx
        lda py
        clc
        adc DirDY,x
        bmi .blocked
        cmp #16
        bcs .blocked
        sta r1                  ; ny
        jmp .do_move
.blocked
        clc
        rts

.do_move
        ; Clear at_camp
        lda gflags
        and #$7F
        sta gflags

        ; Move to (nx, ny) and decode destination sector
        lda r0
        sta px
        lda r1
        sta py
        asl
        asl
        asl
        asl
        ora px
        pha
        jsr DecodeSector
        pla
        tax
        jsr StSetCharted
        ldx sec_lm
        bmi .no_lm
        jsr StSetKnownLm
.no_lm
        ; Check alkali vs normal & night penalty
        lda #0
        sta r2                  ; result code (0=ok)
        lda tick
        cmp #DAYLIGHT_TICKS
        lda #0
        rol                     ; A = 1 if night (tick >= 12) else 0
        sta mb                  ; night flag

        lda sec_attr
        and #3
        bne .normal

        ; --- Alkali: 4 ticks, 2 water, 3 + night stamina ---
        lda water
        sec
        sbc #2
        bcs .aw_ok
        lda #0
.aw_ok  sta water
        lda #3
        clc
        adc mb
        sta t0
        lda stamina
        sec
        sbc t0
        bcs .as_ok
        lda #0
.as_ok  sta stamina
        lda #ALKALI_TICKS
        jsr AdvanceTime
        jmp .after_cost

.normal ; --- Free Ride: 2 ticks, 1 water, 1 + night stamina ---
        lda water
        beq .nw_ok
        dec water
.nw_ok  lda #1
        clc
        adc mb
        sta t0
        lda stamina
        sec
        sbc t0
        bcs .ns_ok
        lda #0
.ns_ok  sta stamina
        lda #FREE_RIDE_TICKS
        jsr AdvanceTime

.after_cost
        ; Auto-refill at creeks/springs/towns
        jsr SecHasWater
        bcc .chk_collapse
        lda gear
        lsr
        lsr
        lsr
        lsr
        and #3
        tax
        lda CanteenCap,x
        cmp water
        beq .chk_collapse       ; already full
        sta water
        lda #1                  ; result = REFILLED
        sta r2

.chk_collapse
        ; Dehydration / exhaustion collapse in alkali (model/game.py:241-246)
        lda sec_attr
        and #3
        bne .done               ; only alkali collapses
        lda water
        bne .chk_stam
        jsr SecHasWater
        bcc .do_collapse
.chk_stam
        lda stamina
        bne .done

.do_collapse
BasinCollapse
        jsr NearestTown         ; X = town id
        lda gflags
        and #$7F                ; clear at_camp
        sta gflags
        lda TownX,x
        sta px
        lda TownY,x
        sta py
        ; cash = max(0, cash - DOCTOR_LOSS) in RAM_STATE
        ldy #ST_CASH_LO
        jsr StReadByte
        sec
        sbc #DOCTOR_LOSS
        sta r0
        ldy #ST_CASH_HI
        jsr StReadByte
        sbc #0
        bcs .c_ok
        lda #0
        sta r0
.c_ok   ldy #ST_CASH_HI
        jsr StWriteByte
        lda r0
        ldy #ST_CASH_LO
        jsr StWriteByte
        inc day
        lda #0
        sta tick
        jsr BasinCheckRepairs
        lda gear
        and #3
        tax
        lda HorseStam,x
        sta stamina
        lda gear
        lsr
        lsr
        lsr
        lsr
        and #3
        tax
        lda CanteenCap,x
        sta water
        lda py
        asl
        asl
        asl
        asl
        ora px
        pha
        jsr DecodeSector
        pla
        tax
        jsr StSetCharted
        lda #2                  ; result = COLLAPSED
        sec
        rts

.done   lda r2
        sec
        rts

DirDX   .byte 0, 1, 0, $FF      ; N, E, S, W
DirDY   .byte $FF, 0, 1, 0

; MakeCamp: exact match to model/game.py:make_camp(cold=False).
        SUBROUTINE
MakeCamp
        lda py
        asl
        asl
        asl
        asl
        ora px
        jsr DecodeSector

        ; Water: refill if water here, else dry camp costs 1
        jsr SecHasWater
        bcc .dry
        lda gear
        lsr
        lsr
        lsr
        lsr
        and #3
        tax
        lda CanteenCap,x
        sta water
        jmp .rest
.dry    lda water
        beq .rest
        dec water
.rest   ; Restore full horse stamina
        lda gear
        and #3
        tax
        lda HorseStam,x
        sta stamina
        ; Advance cleanly to next dawn (tick 0, day + 1) & check lineman repairs!
        lda #0
        sta tick
        inc day
        jsr BasinCheckRepairs
        ; Set at_camp flag
        lda gflags
        ora #$80
        sta gflags
        rts

; ------------------------------------------------------------------ Trail Ride helper
; TrailNextDir: X = target_x (0..15), A = target_y (0..15) — passed via FAR_A!
; Exact match to model/game.py:trail_ride stop check + model/wire.py:step_toward!
; Out:
;   Carry CLEAR -> stop! (A = 0 arrived, 1 low water/stamina)
;   Carry SET   -> step in direction A (0=N, 1=E, 2=S, 3=W)!
        SUBROUTINE
TrailNextDir
        sta r0                  ; target_y
        ; Already arrived?
        cpx px
        bne .chk_res
        cmp py
        bne .chk_res
        lda #0
        clc
        rts

.chk_res
        ; model/game.py:261: if self.stamina <= 3 or self.water <= 2: break
        lda stamina
        cmp #4
        bcc .low
        lda water
        cmp #3
        bcc .low

        ; model/wire.py:step_toward(px, py, tx, ty): X axis first, then Y axis!
        stx t0
        lda px
        cmp t0
        bcc .go_e               ; px < tx -> East (1)
        bne .go_w               ; px > tx -> West (3)
        lda py
        cmp r0
        bcc .go_s               ; py < ty -> South (2)
        lda #0                  ; py > ty -> North (0)
        sec
        rts
.go_e   lda #1
        sec
        rts
.go_w   lda #3
        sec
        rts
.go_s   lda #2
        sec
        rts
.low    lda #1
        clc
        rts

; ------------------------------------------------------------------ Cash & XP Helpers (M3)
; BasinAddCash: adds 8-bit A dollars to 16-bit ST_CASH, clamped to CASH_MAX ($0276 = 630).
        SUBROUTINE
BasinAddCash
        sta r0
        ldy #ST_CASH_LO
        jsr StReadByte
        clc
        adc r0
        sta r0
        ldy #ST_CASH_HI
        jsr StReadByte
        adc #0
        sta r1
        ; Clamp to CASH_MAX ($0276 = 630)
        cmp #CASH_MAX_HI
        bcc .ok
        bne .clamp
        lda r0
        cmp #CASH_MAX_LO
        bcc .ok
.clamp  lda #CASH_MAX_LO
        sta r0
        lda #CASH_MAX_HI
        sta r1
.ok     lda r0
        ldy #ST_CASH_LO
        jsr StWriteByte
        lda r1
        ldy #ST_CASH_HI
        jsr StWriteByte
        rts

; BasinSubCash: tries to subtract 16-bit (A=lo, X=hi) from ST_CASH.
; Out: Carry SET if affordable & deducted; Carry CLEAR if insufficient funds!
        SUBROUTINE
BasinSubCash
        sta r0
        stx r1
        ldy #ST_CASH_LO
        jsr StReadByte
        sec
        sbc r0
        sta r0
        ldy #ST_CASH_HI
        jsr StReadByte
        sbc r1
        bcc .no
        sta r1
        lda r0
        ldy #ST_CASH_LO
        jsr StWriteByte
        lda r1
        ldy #ST_CASH_HI
        jsr StWriteByte
        sec
        rts
.no     clc
        rts

; BasinAddXP: adds A to ST_XP (clamped 255) and recomputes ST_RANK (0..4) from RankXP.
        SUBROUTINE
BasinAddXP
        sta r0
        ldy #ST_XP
        jsr StReadByte
        clc
        adc r0
        bcc .nc
        lda #$FF
.nc     ldy #ST_XP
        jsr StWriteByte
        sta r0
        ldx #4
.rlp    lda r0
        cmp RankXP,x
        bcs .gotr
        dex
        bne .rlp
.gotr   txa
        ldy #ST_RANK
        jsr StWriteByte
        rts

; ------------------------------------------------------------------ 40-Col Ridge Packer (in SL_BASIN)
        EMIT_RIDGE_PROF

        SUBROUTINE
PackOneTier
        stx t0
        inx
        stx r0                  ; threshold = tier + 1
        lda az
        lsr
        lsr
        sta r1

        ldy #4
        jsr PackRor
        ldx t0
        sta rl0,x
        ldy #8
        jsr PackRol
        ldx t0
        sta rl1,x
        ldy #8
        jsr PackRor
        ldx t0
        sta rl2,x
        ldy #4
        jsr PackRor
        ldx t0
        sta rr0,x
        ldy #8
        jsr PackRol
        ldx t0
        sta rr1,x
        ldy #8
        jsr PackRor
        ldx t0
        sta rr2,x
        rts

        SUBROUTINE
PackRor lda #0
        sta r2
.l      ldx r1
        lda RidgeProf,x
        cmp r0
        ror r2
        inc r1
        lda r1
        and #63
        sta r1
        dey
        bne .l
        lda r2
        rts

        SUBROUTINE
PackRol lda #0
        sta r2
.l      ldx r1
        lda RidgeProf,x
        cmp r0
        rol r2
        inc r1
        lda r1
        and #63
        sta r1
        dey
        bne .l
        lda r2
        rts
