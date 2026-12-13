; map_logic.inc: Room 2 — Colour Territory Map Logic, Trail Ride & 48px Banners (SL_MAP_LOGIC).

        EMIT_MAP_DATA

; ------------------------------------------------------------------ MapInitImpl
        SUBROUTINE
MapInitImpl
        jsr UpdateMapPalette
        jmp UpdateMapGauges

        SUBROUTINE
UpdateMapPalette
        ldx ovl
        lda OvlColA,x
        sta m_col_a
        lda OvlColB,x
        sta m_col_b
        rts

OvlColA .byte $1E, $0E, $1E     ; TERRAIN: gold towns, WIRE: ivory towns, WATER: gold towns
OvlColB .byte $DA, $2C, $9C     ; TERRAIN: sage-tan,   WIRE: copper wire, WATER: spring cyan

        SUBROUTINE
UpdateMapGauges
        lda water
        jsr .clmp
        sta m_wat_pf
        lda stamina
        lsr
        jsr .clmp
        sta m_stm_pf
        rts
.clmp   cmp #9
        bcc .ok
        lda #8
.ok     tax
        lda MpBarMask,x
        rts

MpBarMask .byte $00,$80,$C0,$E0,$F0,$F8,$FC,$FE,$FF

; ------------------------------------------------------------------ MapWorkImpl
        SUBROUTINE
MapWorkImpl
        ; --- Returning to Horizon Ride: seek LFSR to (px, py) incrementally ---
        bit m_flags
        bpl .not_ret
        TIME_LEFT 26
        bcc .ret_w
        lda py
        asl
        asl
        asl
        asl
        ora px
        pha
        FAR_A SL_BASIN, GalSeekStep
        pla
        bcc .ret_w
        tax
        lda m_flags
        and #$10
        bne .ret_cmp
        txa
        FAR_A SL_BASIN, DecodeSector
        lda m_flags
        and #$20                ; F:TOWN -> enter Town Street!
        beq .ret_go
        lda sec_lm
        ldy #ST_TOWN_ID
        jsr StWriteByte
        lda #36
        ldy #ST_STREET_X
        jsr StWriteByte
        lda #ROOM_STREET
        bne .ret_set
.ret_cmp
        FAR SL_BASIN, MakeCamp
.ret_go lda #ROOM_RIDE
.ret_set
        sta nextroom
        lda #0
        sta m_flags
.ret_w  rts

.not_ret
        ; --- Animated Trail Ride in progress (bit 6 set)! ---
        bit m_flags
        bvc .interactive
        jmp TrailRideWork

.interactive
        cmp #0
        beq .part0
        jmp MapBuildWork
.part0
        jsr SyncDisplay

        ; Blink player marker colour ($44 crimson <-> $0E bright white every 8 frames)
        ldx #$44
        lda frame
        and #$08
        beq .p0_s
        ldx #$0E
.p0_s   stx m_p0_col

        ; RESET -> Western Title Screen
        lda btnNew
        and #$01
        beq .chk_sel
        lda #ROOM_TITLE
        sta nextroom
        rts

.chk_sel
        ; SELECT -> cycle overlays 0 -> 1 -> 2 -> 0!
        lda btnNew
        and #$02
        beq .chk_fire
        inc ovl
        lda ovl
        cmp #3
        bcc .ovl_ok
        lda #0
        sta ovl
.ovl_ok ldy #ST_OVL
        jsr StWriteByte
        jsr UpdateMapPalette
        lda #0
        sta m_step
        sta m_sec
        lda #$09                ; rebuild B2 & B1
        ora m_flags
        sta m_flags
        rts

.chk_fire
        ; FIRE -> F:RIDE (b1), F:TOWN (b5), F:CAMP (b4), or F:BACK (auto-face cursor -> Ride)!
        lda btnNew
        and #$80
        beq .chk_joy
        lda m_flags
        and #$02
        bne .go_ride
        lda m_flags
        and #$30                ; bit 5 (F:TOWN) or bit 4 (F:CAMP)?
        bne .go_exit
        ; F:BACK: if cursor is on another square, auto-face toward cursor!
        jsr AutoFaceCursor
        lda #0
.go_exit
        ora #$80                ; bit 7 = seek LFSR & exit Map
        sta m_flags
        rts
.go_ride
        lda #$48                ; bit 6 = Trail Ride active, bit 3 = rebuild B2 ("TRAIL RIDING")
        sta m_flags
        lda #0
        sta m_tr_tmr
        sta m_tr_dir
        rts

.chk_joy
        lda #0
        sta r2
        lda joyNew
        and #$10                ; UP
        beq .j_dn
        lda cury
        beq .j_dn
        dec cury
        inc r2
.j_dn   lda joyNew
        and #$20                ; DOWN
        beq .j_lt
        lda cury
        cmp #15
        bcs .j_lt
        inc cury
        inc r2
.j_lt   lda joyNew
        and #$40                ; LEFT
        beq .j_rt
        lda curx
        beq .j_rt
        dec curx
        inc r2
.j_rt   lda joyNew
        and #$80                ; RIGHT
        beq .j_done
        lda curx
        cmp #15
        bcs .j_done
        inc curx
        inc r2
.j_done lda r2
        beq .do_bg
        lda curx
        ldy #ST_CURX
        jsr StWriteByte
        lda cury
        ldy #ST_CURY
        jsr StWriteByte
        lda #$0D                ; bit 3=B2, bit 2=decode cursor, bit 0=B1
        ora m_flags
        sta m_flags
.do_bg  jmp MapBuildWork

; AutoFaceCursor: if (curx, cury) != (px, py), sets az to cardinal N/E/S/W toward cursor
; and sets gflags bit 5 ($20) so Horizon Ride flashes "HEAD: ..." on entry!
        SUBROUTINE
AutoFaceCursor
        lda curx
        sec
        sbc px
        sta r0                  ; signed dx
        bpl .dxp
        eor #$FF
        clc
        adc #1
.dxp    sta r2                  ; |dx|
        lda cury
        sec
        sbc py
        sta r1                  ; signed dy
        bpl .dyp
        eor #$FF
        clc
        adc #1
.dyp    sta t0                  ; |dy|
        ora r2
        beq .done               ; same square -> keep existing az!
        lda r2
        cmp t0
        bcc .vert               ; |dx| < |dy| -> face N or S
        lda #64                 ; East
        bit r0
        bpl .set_az
        lda #192                ; West
        bne .set_az
.vert   lda #128                ; South
        bit r1
        bpl .set_az
        lda #0                  ; North
.set_az sta az
        lda gflags
        ora #$20                ; flash "HEAD: ..." banner on Ride entry!
        sta gflags
.done   rts

; ------------------------------------------------------------------ Trail Ride Engine
        SUBROUTINE
TrailRideWork
        cmp #0
        bne .tr_os
        ; VBLANK (once per frame):
        lda #$0E
        sta m_p0_col
        lda m_flags
        and #$08                ; rebuild Banner 2 ("TRAIL RIDING") first
        beq .tr_b1
        TIME_LEFT 35
        bcc .tr_wait_b
        jmp BuildMapBan2
.tr_b1  lda m_flags
        and #$01                ; restore Banner 1 after PackBan48 overwrote ban_buf
        beq .tr_tick
        TIME_LEFT 27
        bcc .tr_wait_b
        jmp BuildMapBan1
.tr_tick
        lda m_tr_tmr
        beq .tr_fin
        dec m_tr_tmr
        cmp #9
        bne .tr_wait_b
        lda #1
        FAR_A SL_WIRE, WireTickWitnesses
        rts
.tr_fin lda m_flags
        and #$10                ; bit 4 = arrival/stop pause finished -> enter Horizon Ride!
        beq .tr_step
        lda #$80
        sta m_flags
        rts
.tr_os  ; Overscan: NEVER bypass m_tr_tmr or banners!
        lda m_tr_tmr
        bne .tr_wait_b
        lda m_flags
        and #$19
        bne .tr_wait_b
        jmp .tr_step
.tr_wait_b
        rts

.tr_step
        bit m_tr_dir
        bmi .do_seek

        ldx curx
        lda cury
        FAR_A SL_BASIN, TrailNextDir
        bcs .arm_dir
        ; Arrived or low water/stamina -> brief pause on map so player sees arrival!
        lda #$50                ; bit 6 = Trail Ride + bit 4 = pause before Ride
        sta m_flags
        lda #24                 ; ~0.4s arrival pause
        sta m_tr_tmr
        rts

.arm_dir
        ora #$80
        sta m_tr_dir

.do_seek
        TIME_LEFT 24
        bcc .tr_wait
        lda m_tr_dir
        and #3
        tax
        lda px
        clc
        adc MpDirDX,x
        sta r0
        lda py
        clc
        adc MpDirDY,x
        asl
        asl
        asl
        asl
        ora r0
        FAR_A SL_BASIN, GalSeekStep
        bcc .tr_wait
        TIME_LEFT 18
        bcc .tr_wait
        lda m_tr_dir
        and #3
        pha
        lda #0
        sta m_tr_dir
        pla
        FAR_A SL_BASIN, StepTravel
        pha
        ldx px
        ldy py
        lda #$81                ; plot trail live onto Layer B!
        jsr MapPlotCell
        jsr UpdateMapGauges
        lda #10                 ; visible animated trot (~6 sectors/sec)
        sta m_tr_tmr
        pla
        cmp #2                  ; collapsed in alkali -> stop and wake at town
        bne .tr_wait
        lda #$50
        sta m_flags
        lda #24
        sta m_tr_tmr
.tr_wait
        rts

MpDirDX .byte 0, 1, 0, $FF
MpDirDY .byte $FF, 0, 1, 0

; ------------------------------------------------------------------ Map & Banner Builder
        SUBROUTINE
CurSecIdx
        lda cury
        asl
        asl
        asl
        asl
        ora curx
        rts

        SUBROUTINE
MapBuildWork
        lda m_flags
        and #$04
        bne .has_dec
        jmp .chk_ban
.has_dec
        TIME_LEFT 28
        bcc .mret
        jsr CurSecIdx
        pha
        FAR_A SL_BASIN, GalSeekStep
        pla
        bcc .mret
        pha
        TIME_LEFT 14
        bcs .dec_go
        pla
.mret   rts
.dec_go pla
        FAR_A SL_BASIN, DecodeSector
        lda m_flags
        and #$C9                ; clear b5 (town), b4 (camp), b2 (decode), b1 (valid)
        sta m_flags
        lda curx
        cmp px
        bne .diff_pos
        lda cury
        cmp py
        bne .diff_pos
        ; On own square: if standing in a town, offer F:TOWN!
        lda sec_lm
        cmp #LM_TOWNS
        bcs .mret
        lda #$20
        bne .set_f
.diff_pos
        jsr CurSecIdx
        tax
        jsr StCharted
        bne .is_valid
        lda sec_lm
        bmi .mret
        tax
        jsr StKnownLm
        beq .mret
.is_valid
        lda stamina
        cmp #4
        bcc .need_camp
        lda water
        cmp #3
        bcc .need_camp
        lda #$02                ; valid Trail Ride destination with supplies!
        bne .set_f
.need_camp
        lda #$10                ; valid destination, but low water/stamina -> CAMP!
.set_f  ora m_flags
        sta m_flags
        rts

.chk_ban
        ; Priority 2a: rebuild Banner 2 (~2,000 cyc -> run in VBLANK!)
        lda m_flags
        and #$08
        beq .chk_ban1
        TIME_LEFT 35
        bcc .done
        jmp BuildMapBan2
.chk_ban1
        ; Priority 2b: rebuild Banner 1 (~1,550 cyc)
        lda m_flags
        and #$01
        beq .grid_work
        TIME_LEFT 27
        bcc .done
        jmp BuildMapBan1

.grid_work
        lda m_step
        cmp #11
        bcc .gw_go
        rts
.gw_go  cmp #0
        beq .do_clear
        cmp #1
        beq .do_sectors
        cmp #10
        beq .do_deadline
        TIME_LEFT 28
        bcc .done
        lda m_step
        inc m_step
        sec
        sbc #2
        jmp MapDrawSpanColor

.do_clear
        TIME_LEFT 24
        bcc .done
        jsr MapClearGrid
        inc m_step
        lda #0
        sta m_sec
.done   rts

.do_sectors
        jmp MapScanSectors

.do_deadline
        TIME_LEFT 20
        bcc .done
        inc m_step
        lda ovl
        cmp #2
        beq .done
        ldy #9
.dl     sty r2
        ldx #7
        lda #$81
        jsr MapPlotCell
        ldy r2
        iny
        cpy #12
        bne .dl
        ; On WIRE overlay (ovl == 1), also plot active WitnessRiders as bright ivory pips!
        lda ovl
        cmp #1
        bne .done
        ldy #ST_WIT_CNT
        jsr StReadByte
        beq .done
        sta r2
        dec r2
.wl     lda r2
        clc
        adc #ST_WIT_X
        tay
        jsr StReadByte
        pha
        lda r2
        clc
        adc #ST_WIT_Y
        tay
        jsr StReadByte
        tay
        pla
        tax
        lda #$80                ; Layer A bright ivory pip!
        jsr MapPlotCell
        dec r2
        bpl .wl
        rts

        SUBROUTINE
MapScanSectors
.loop   TIME_LEFT 16
        bcs .ok
        rts
.ok     lda m_sec
        sta m_x0
        FAR_A SL_BASIN, FindLandmark
        sta sec_lm

        lda ovl
        cmp #1
        bne .not_w
        lda sec_lm
        bpl .plot_sec
        jmp .adv

.not_w  ldx m_x0
        jsr StCharted
        bne .chk_dec
        lda sec_lm
        bpl .chk_klm
        jmp .adv
.chk_klm
        tax
        jsr StKnownLm
        bne .chk_dec
        jmp .adv

.chk_dec
        lda ovl
        cmp #2
        bne .plot_sec
        TIME_LEFT 28
        bcs .seek_go
        rts
.seek_go
        lda m_x0
        FAR_A SL_BASIN, GalSeekStep
        bcs .dec_go
        rts
.dec_go TIME_LEFT 20
        bcs .dec_now
        rts
.dec_now
        lda m_x0
        FAR_A SL_BASIN, DecodeSector

.plot_sec
        lda m_x0
        and #$0F
        sta m_y0
        lda m_x0
        lsr
        lsr
        lsr
        lsr
        sta m_x1

        lda ovl
        cmp #1
        bne .chk_o2
        jmp .o_wire
.chk_o2 cmp #2
        bne .o_terr
        jmp .o_water

.o_terr lda sec_lm
        bmi .t_wild
        tax
        jsr StKnownLm
        beq .t_wild
        lda #$00                ; Layer A bold gold landmark!
        beq .plot_adv
.t_wild lda #$01                ; Layer B sage-tan charted terrain!
        bne .plot_adv

.o_wire lda sec_lm
        bmi .adv
        cmp #LM_TOWNS
        bcc .w_town
        tax
        jsr StKnownLm
        beq .adv
.w_town lda #$00                ; Layer A gleaming ivory town/marker!
        beq .plot_adv

.o_water
        lda sec_lm
        bmi .wa_chk
        cmp #LM_TOWNS
        bcs .wa_chk
        ldx m_y0
        ldy m_x1
        lda #$80                ; Layer A thin gold town pip
        jsr MapPlotCell
.wa_chk FAR SL_BASIN, SecHasWater
        bcc .adv
        lda #$01                ; Layer B vivid spring cyan!
.plot_adv
        ldx m_y0
        ldy m_x1
        jsr MapPlotCell

.adv    inc m_sec
        beq .done_scan
        jmp .loop
.done_scan
        inc m_step
        lda m_flags
        ora #$04
        sta m_flags
        rts

        SUBROUTINE
MapDrawSpanColor
        tax
        lda ovl
        cmp #1
        bne .skip
        lda MpSpanBit,x
        and intact
        beq .skip
        lda MpSpanX0,x
        sta m_x0
        lda MpSpanY0,x
        sta m_y0
        lda MpSpanX1,x
        sta m_x1
        lda MpSpanY1,x
        sta m_y1
        FAR SL_MAP, MapBresenham
.skip   rts

MpSpanBit .byte $01,$02,$04,$08,$10,$20,$40,$80

; ------------------------------------------------------------------ Solid 48px Banner Builders
MP_BSTR = ban_buf + 18

        SUBROUTINE
BuildMapBan2
        lda m_flags
        and #$F7                ; clear bit 3 (B2 built)
        sta m_flags

        jsr ClrBStr
        bit m_flags
        bvc .b2_norm
        lda #$1E
        sta m_b2_col
        ldy #11
.rc     lda StrRiding12,y
        sta MP_BSTR,y
        dey
        bpl .rc
        jmp .b2_pack

.b2_norm
        ldx ovl
        lda OvlTagLo,x
        sta mw
        lda OvlTagHi,x
        sta mw+1
        ldy #3
.ot     lda (mw),y
        sta MP_BSTR,y
        dey
        bpl .ot

        lda m_flags
        and #$02
        beq .b2_chk_t
        lda #$1E                ; bright gold -> F:RIDE!
        sta m_b2_col
        lda #<StrFRide
        ldx #>StrFRide
        jmp .b2_copy6

.b2_chk_t
        lda m_flags
        and #$20
        beq .b2_chk_c
        lda #$1E                ; bright gold -> F:TOWN!
        sta m_b2_col
        lda #<StrFTown
        ldx #>StrFTown
        jmp .b2_copy6

.b2_chk_c
        lda m_flags
        and #$10
        beq .b2_back
        lda #$3A                ; warm coral-amber -> CAMP! (low water/stamina)
        sta m_b2_col
        lda #<StrCamp6
        ldx #>StrCamp6
        jmp .b2_copy6

.b2_back
        lda #$2A
        sta m_b2_col
        lda ovl
        cmp #1
        beq .b2_wire
        lda #<StrFBack
        ldx #>StrFBack
.b2_copy6
        sta mw
        stx mw+1
        ldy #5
.c6     lda (mw),y
        sta MP_BSTR+6,y
        dey
        bpl .c6
        jmp .b2_pack

.b2_wire
        lda intact
        ldx #0
        ldy #8
.wc     lsr
        bcc .wn
        inx
.wn     dey
        bne .wc
        txa
        clc
        adc #'0
        sta MP_BSTR+6
        ldy #4
.wo     lda StrOf8Ok,y
        sta MP_BSTR+7,y
        dey
        bpl .wo

.b2_pack
        lda #<MP_BSTR
        sta tptr
        lda #>MP_BSTR
        sta tptr+1
        jsr PackBan48
        jsr BanCopyToRam
        ; Since PackBan48 overwrote ban_buf, mark bit 0 so Banner 1 refreshes next phase!
        lda m_flags
        ora #$01
        sta m_flags
        rts

        SUBROUTINE
BuildMapBan1
        lda m_flags
        and #$FE                ; clear bit 0 (B1 built)
        sta m_flags

        jsr ClrBStr
        lda curx
        clc
        adc #'A
        sta MP_BSTR+0
        lda #'-
        sta MP_BSTR+1
        lda cury
        clc
        adc #1
        cmp #10
        bcc .y1
        sec
        sbc #10
        clc
        adc #'0
        sta MP_BSTR+3
        lda #'1
        sta MP_BSTR+2
        jmp .b1_name
.y1     clc
        adc #'0
        sta MP_BSTR+2

.b1_name
        jsr CurSecIdx
        tax
        jsr StCharted
        bne .b1_known
        lda sec_lm
        bmi .b1_unch
        tax
        jsr StKnownLm
        bne .b1_known

.b1_unch
        lda #<StrSalt7
        ldx #>StrSalt7
        ldy cury
        cpy #SALT_REACH_ROWS
        bcc .b1_set7
        lda #<StrUnk7
        ldx #>StrUnk7
.b1_set7
        sta mw
        stx mw+1
        bne .b1_copy7

.b1_known
        lda sec_lm
        bmi .b1_bio
        tax
        lda MpLmNameLo,x
        sta mw
        lda MpLmNameHi,x
        sta mw+1
        jmp .b1_copy7
.b1_bio lda sec_attr
        and #3
        tax
        lda MpBioLo,x
        sta mw
        lda MpBioHi,x
        sta mw+1
.b1_copy7
        ldy #6
.c7     lda (mw),y
        sta MP_BSTR+5,y
        dey
        bpl .c7

        lda #<MP_BSTR
        sta tptr
        lda #>MP_BSTR
        sta tptr+1
        jmp PackBan48

        SUBROUTINE
ClrBStr lda #' 
        ldx #11
.c      sta MP_BSTR,x
        dex
        bpl .c
        rts

StrRiding12 .byte "TRAIL RIDING"
StrFRide    .byte "F:RIDE"
StrFBack    .byte "F:BACK"
StrCamp6    .byte "F:CAMP"
StrFTown    .byte "F:TOWN"
StrOf8Ok    .byte "/8 OK"
StrSalt7    .byte "SALTRCH"
StrUnk7     .byte "UNKNOWN"

OvlTagLo .byte <OTag0,<OTag1,<OTag2
OvlTagHi .byte >OTag0,>OTag1,>OTag2
OTag0    .byte "TERR"
OTag1    .byte "WIRE"
OTag2    .byte "WATR"

MpBioLo  .byte <MBio0,<MBio1,<MBio2,<MBio3
MpBioHi  .byte >MBio0,>MBio1,>MBio2,>MBio3
MBio0    .byte "ALKALI "
MBio1    .byte "CANYON "
MBio2    .byte "PRAIRIE"
MBio3    .byte "PINE   "
