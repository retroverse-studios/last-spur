; story.inc: Room 8 — 96x80 Illustrated Cut Scene Theater & Ghost Dispatch Spine (SL_STORY).
;
; Implements all 8 mainline waypoints & both endings (STORY_SPLICE=8, STORY_PULL=9)
; matching ../model/game.py:advance_story bit-for-bit, with 10 bespoke 96x48 woodcut
; illustrations (SL_ART0..3), animated living details + TIA Morse clicks, and the
; interactive WP8 Hidden Valley choice (SPLICE WIRE vs PULL POLES)!

STORY_SPLICE    = 8
STORY_PULL      = 9

; Landmark IDs from ../model/basin.py
LM_REDWATER     = 0
LM_BRIMSTONE    = 5
LM_LINEMAN      = 8
LM_RED_JACK     = 9
LM_POLE_TEN     = 20
LM_SPLICER_CAMP = 21
LM_DOWNED_RELAY = 22
LM_HIDDEN_VAL   = 23

; ------------------------------------------------------------------ StoryInit
        SUBROUTINE
StoryInit
        ; Returning victorious from WP6 Second Dispatch Showdown?
        ldy #ST_STORY_POST
        jsr StReadByte
        beq .normal
        lda #0
        jsr StWriteByte         ; clear post-showdown flag
        ldy #ST_DUEL_RES
        jsr StReadByte
        cmp #4                  ; 4 = TOO SLOW (collapsed -> didn't advance!)
        beq .post_go
        ; Survived WP6 ambush -> story = 6, mark Hidden Valley (23) known, +25 XP!
        lda #6
        ldy #ST_STORY
        jsr StWriteByte
        ldx #LM_HIDDEN_VAL
        jsr StSetKnownLm
        lda #25
        FAR_A SL_BASIN, BasinAddXP
.post_go
        lda #ROOM_RIDE
        sta nextroom
        rts

.normal ldy #ST_SCENE_ID
        jsr StReadByte
        cmp #10
        bcc .id_ok
        lda #0
.id_ok  sta sc_id
        ldy #ST_SCENE_RET
        jsr StReadByte
        sta sc_ret
        lda #0
        sta sc_row
        sta sc_tstep
        sta sc_sel
        sta sc_anim
        lda #$FF
        sta cur                 ; hide hardware ball cursor
        rts

; ------------------------------------------------------------------ StoryWork
        SUBROUTINE
StoryWork
        cmp #0
        beq .is_vbl
        rts                     ; Overscan idle (all blits/text run in clean VBLANK!)

.is_vbl jsr SyncDisplay

        ; RESET -> Western Title
        lda btnNew
        and #$01
        beq .chk_blit
        lda #ROOM_TITLE
        sta nextroom
        rts

.chk_blit
        ; Phase 1: Blit 48 rows of 96x48 woodcut illustration (3 rows/frame = 16 frames, 1000+ cyc margin!)
        lda sc_row
        cmp #48
        bcs .chk_txt
        TIME_LEFT 50
        bcc .ret_w
        lda #3
        sta sc_cnt
.bl_lp  lda sc_row
        cmp #48
        bcs .ret_w
        jsr BlitOneArtRow
        inc sc_row
        dec sc_cnt
        bne .bl_lp
.ret_w  rts

.chk_txt
        ; Phase 2: Draw 4 text rows beneath illustration (8 half-lines: 0..7)
        lda sc_tstep
        cmp #8
        bcs .live
        TIME_LEFT 54
        bcc .ret_w
        lda sc_tstep
        inc sc_tstep
        FAR_A SL_ART3, TxtDrawStory
        rts

.live   ; Phase 3: Living animated detail + TIA Morse click (WP1/WP6) + Player Input!
        jsr AnimateSceneDetail

        ; WP8 Hidden Valley (sc_id == 7): Left/Right toggles >SPLICE WIRE vs >PULL POLES!
        lda sc_id
        cmp #7
        bne .chk_fire
        lda joyNew
        and #$C0                ; LEFT or RIGHT
        beq .chk_fire
        lda sc_sel
        eor #1
        sta sc_sel
        lda #6                  ; redraw bottom choice row (half-lines 6 & 7) cleanly!
        sta sc_tstep
        rts

.chk_fire
        lda btnNew
        and #$80                ; FIRE
        bne .do_fire
        lda btnNew
        and #$02                ; SELECT (skip on non-choice scenes)
        beq .ret_w
        lda sc_id
        cmp #7
        beq .ret_w              ; must choose SPLICE or PULL at Hidden Valley!
        cmp #5
        beq .ret_w              ; must fight WP6 ambush!
        lda sc_ret
        sta nextroom
        rts

.do_fire
        ; Scene 5 (WP6 Second Dispatch): Fire launches live Gunhand Showdown!
        lda sc_id
        cmp #5
        bne .chk_wp8
        lda #1                  ; Gunhand difficulty
        ldy #ST_DUEL_DIFF
        jsr StWriteByte
        lda #0                  ; Contract / story duel
        ldy #ST_DUEL_TYPE
        jsr StWriteByte
        lda #ROOM_STORY         ; return to StoryInit with ST_STORY_POST=1!
        ldy #ST_DUEL_RET
        jsr StWriteByte
        lda #1
        ldy #ST_STORY_POST
        jsr StWriteByte
        lda #ROOM_SHOW
        sta nextroom
        rts

.chk_wp8
        ; Scene 7 (WP8 Hidden Valley): apply player's final Western choice!
        cmp #7
        bne .exit_scene
        lda #40                 ; +40 XP for finishing The Ghost Dispatch!
        FAR_A SL_BASIN, BasinAddXP
        lda sc_sel
        bne .do_pull
        ; --- ENDING A: SPLICE THE WIRE (+$250 Syndicate fortune!) ---
        lda #STORY_SPLICE
        ldy #ST_STORY
        jsr StWriteByte
        lda #250
        FAR_A SL_BASIN, BasinAddCash
        lda #8                  ; Scene 8 = Ending A: SPLICE THE WIRE!
        jmp .switch_scene
.do_pull
        ; --- ENDING B: PULL THE POLES (Quiet valley forever!) ---
        lda #STORY_PULL
        ldy #ST_STORY
        jsr StWriteByte
        lda #9                  ; Scene 9 = Ending B: PULL THE POLES!
.switch_scene
        sta sc_id
        ldy #ST_SCENE_ID
        jsr StWriteByte
        lda #0
        sta sc_row
        sta sc_tstep
        sta sc_anim
        rts

.exit_scene
        lda sc_ret
        sta nextroom
        rts

; ------------------------------------------------------------------ BlitOneArtRow
; Dispatches sc_id (0..9) + row A (0..47) to SL_ART0..SL_ART3!
        SUBROUTINE
BlitOneArtRow
        lda sc_id
        cmp #3
        bcc .s0
        cmp #6
        bcc .s1
        cmp #9
        bcc .s2
        ldx #0
        lda sc_row
        FAR_A SL_ART3, ArtBlitRow3
        rts
.s0     tax
        lda sc_row
        FAR_A SL_ART0, ArtBlitRow0
        rts
.s1     sec
        sbc #3
        tax
        lda sc_row
        FAR_A SL_ART1, ArtBlitRow1
        rts
.s2     sec
        sbc #6
        tax
        lda sc_row
        FAR_A SL_ART2, ArtBlitRow2
        rts

; ------------------------------------------------------------------ AnimateSceneDetail
; Toggles one bespoke living 1-bit detail per cut scene every 16 frames!
; Plays crisp authentic TIA Morse click on WP1 (Scene 0) & WP6 (Scene 5)!
        SUBROUTINE
AnimateSceneDetail
        ; Decay brief TIA Morse sounder click
        lda sc_anim
        and #$03
        beq .aud_off
        dec sc_anim
        bne .chk_tick
.aud_off
        lda #0
        sta AUDV0

.chk_tick
        lda frame
        and #$0F
        bne .done
        ldx sc_id
        lda AnimRow,x
        sta r1                  ; screen row (0..47)
        lda AnimMask,x
        pha
        lda AnimCol,x
        tax
        pla
        jsr PicXorByte

        ; Crisp TIA brass Morse sounder click on WP1 (Scene 0) & WP6 (Scene 5)!
        lda sc_id
        beq .morse_clk
        cmp #5
        bne .done
.morse_clk
        lda #$0C
        sta AUDC0
        lda #$06
        sta AUDF0
        lda #4
        sta AUDV0
        lda #3
        sta sc_anim
.done   rts

; Living detail coordinates (col 0..11, row 0..47, XOR pixel mask) for Scenes 0..9:
;   0 WP1: ticking sounder arm       1 WP2: dripping wax bead      2 WP3: cabin lantern flame
;   3 WP4: buried wire spark         4 WP5: survey table lantern   5 WP6: bridged pole Morse spark
;   6 WP7: alkali mirage shimmer     7 WP8: rising chimney smoke   8 EndA: train steam puff
;   9 EndB: dancing campfire flame
AnimCol  .byte  4,  8,  6,  8, 10,  4,  3,  8,  5,  7
AnimRow  .byte 12, 26, 27, 34, 28, 12, 30, 10,  9, 28
AnimMask .byte $3C,$0C,$18,$18,$18,$3C,$7E,$18,$3C,$18

; ================================================================== Mainline Story Dispatcher
; StoryTryBldg: called from SL_BLDG (Redwater Depot item 3 OR Brimstone Sheriff item 2)!
; Out: A = 0 if Cut Scene launched (nextroom = ROOM_STORY), else bg_msg code!
        SUBROUTINE
StoryTryBldg
        ldy #ST_STORY
        jsr StReadByte
        sta r2                  ; current story stage (0..9)
        ldy #ST_TOWN_ID
        jsr StReadByte
        sta r0                  ; town id (0..6)
        ldy #ST_BLDG_ID
        jsr StReadByte          ; 1=Depot, 2=Sheriff
        cmp #1
        beq .chk_dep
        ; --- Sheriff: WP5 Marshal's Archive at Brimstone (town 5) when story == 4 ---
        lda r0
        cmp #LM_BRIMSTONE
        bne .unavail
        lda r2
        cmp #4
        bne .unavail
        ldy #ST_REP
        jsr StReadByte
        and #$0F                ; rep_iron >= 2?
        cmp #2
        bcs .do_wp5_iron
        lda #8                  ; "NEED HIGHER RANK/REP!"
        rts
.do_wp5_iron
        lda #5
        ldy #ST_STORY
        jsr StWriteByte
        ldx #LM_SPLICER_CAMP
        jsr StSetKnownLm
        lda #20
        FAR_A SL_BASIN, BasinAddXP
        lda #4                  ; Scene 4 = WP5 Marshal's Archive!
        ldx #ROOM_BLDG
        jmp LaunchStoryScene

.chk_dep
        ; --- Depot: WP1 at Redwater (story==0) OR WP5 Archive at Brimstone (story==4, rep_iron>=2)! ---
        lda r0
        cmp #LM_REDWATER
        bne .dep_brim
        lda r2
        bne .unavail
        lda #1
        ldy #ST_STORY
        jsr StWriteByte
        ldx #LM_POLE_TEN
        jsr StSetKnownLm
        lda #10
        FAR_A SL_BASIN, BasinAddXP
        lda #0                  ; Scene 0 = WP1 Redwater Depot!
        ldx #ROOM_BLDG
        jmp LaunchStoryScene
.dep_brim
        cmp #LM_BRIMSTONE
        bne .unavail
        lda r2
        cmp #4
        bne .unavail
        ldy #ST_REP
        jsr StReadByte
        and #$0F
        cmp #2
        bcs .do_wp5_iron
        lda #8                  ; NEED HIGHER RANK/REP!
        rts

.unavail
        lda #3                  ; "UNAVAILABLE HERE"
        rts

; ------------------------------------------------------------------ StoryTryRideFire
; Called from SL_RIDE_LOGIC when player presses FIRE on Horizon Ride at any non-town!
; Out: A = 1 if Cut Scene launched (nextroom = ROOM_STORY), 2 if missing WP4 tool, 0 if none!
        SUBROUTINE
StoryTryRideFire
        lda sec_lm
        cmp #LM_TOWNS
        bcs .not_twn
        ; Standing in an Iron Line town (0..6) -> enter Room 4 Town Street!
        ldy #ST_TOWN_ID
        jsr StWriteByte
        lda #36
        ldy #ST_STREET_X
        jsr StWriteByte
        lda #ROOM_STREET
        sta nextroom
        lda #1
        rts
.not_twn
        ldy #ST_STORY
        jsr StReadByte
        sta r2                  ; story stage (0..9)
        lda sec_lm

        ; WP2: Pole Ten (20) when story == 1
        cmp #LM_POLE_TEN
        bne .chk_wp3
        lda r2
        cmp #1
        beq .do_wp2
        cmp #5                  ; WP6 can also trigger at Pole Ten!
        beq .go_wp6
        jmp .none
.go_wp6 jmp .do_wp6
.do_wp2 lda #2
        ldy #ST_STORY
        jsr StWriteByte
        ldx #LM_LINEMAN
        jsr StSetKnownLm
        lda #15
        FAR_A SL_BASIN, BasinAddXP
        lda #1                  ; Scene 1 = WP2 Pole Ten!
        jmp .launch_ride

.chk_wp3
        ; WP3: Retired Lineman (8) when story == 2
        cmp #LM_LINEMAN
        bne .chk_wp4
        lda r2
        cmp #2
        beq .do_wp3
        jmp .none
.do_wp3 lda #3
        ldy #ST_STORY
        jsr StWriteByte
        ldx #LM_DOWNED_RELAY
        jsr StSetKnownLm
        lda #15
        FAR_A SL_BASIN, BasinAddXP
        lda #2                  ; Scene 2 = WP3 Retired Lineman!
        jmp .launch_ride

.chk_wp4
        ; WP4: Downed Relay (22) when story == 3 (needs Splicer $02 OR Field Glasses $04!)
        cmp #LM_DOWNED_RELAY
        bne .chk_wp5r
        lda r2
        cmp #3
        beq .do_wp4
        jmp .none
.do_wp4 ldy #ST_TOOLS
        jsr StReadByte
        and #$06                ; Splicer ($02) or Glasses ($04)?
        bne .wp4_ok
        lda #2                  ; hint: need Splicer or Glasses!
        rts
.wp4_ok lda #4
        ldy #ST_STORY
        jsr StWriteByte
        ldx #LM_BRIMSTONE
        jsr StSetKnownLm
        ldx #LM_RED_JACK
        jsr StSetKnownLm
        lda #20
        FAR_A SL_BASIN, BasinAddXP
        lda #3                  ; Scene 3 = WP4 Downed Relay!
        jmp .launch_ride

.chk_wp5r
        ; WP5 (Outlaw path): Red Jack's Roost (9) when story == 4 & rep_range >= 2!
        cmp #LM_RED_JACK
        bne .chk_wp6s
        lda r2
        cmp #4
        bne .none
        ldy #ST_REP
        jsr StReadByte
        lsr
        lsr
        lsr
        lsr                     ; rep_range >= 2?
        cmp #2
        bcc .none               ; fall through to Outlaw Camp card if rep_range < 2
        lda #5
        ldy #ST_STORY
        jsr StWriteByte
        ldx #LM_SPLICER_CAMP
        jsr StSetKnownLm
        lda #20
        FAR_A SL_BASIN, BasinAddXP
        lda #4                  ; Scene 4 = WP5 Outlaw Ledger!
        jmp .launch_ride

.chk_wp6s
        ; WP6: Splicer's Camp (21) when story == 5
        cmp #LM_SPLICER_CAMP
        bne .chk_wp8
        lda r2
        cmp #5
        bne .none
.do_wp6 lda #5                  ; Scene 5 = WP6 Second Dispatch -> launches Showdown!
        jmp .launch_ride

.chk_wp8
        ; WP8: Hidden Valley (23) when story == 7 (or story == 6 if reached via Trail Ride!)
        cmp #LM_HIDDEN_VAL
        bne .none
        lda r2
        cmp #6
        beq .wp7_first
        cmp #7
        bne .none
        lda #7                  ; Scene 7 = WP8 Hidden Valley Choice!
.launch_ride
        ldx #ROOM_RIDE
        jsr LaunchStoryScene
        lda #1
        rts
.wp7_first
        lda #7
        ldy #ST_STORY
        jsr StWriteByte
        lda #15
        FAR_A SL_BASIN, BasinAddXP
        lda #6                  ; Scene 6 = WP7 Alkali Crossing first!
        jmp .launch_ride
.none   ; Tail-jump to SL_WIRE:WireOpenRangeFire (0 extra stack bytes!)
        lda #<WireOpenRangeFire
        sta fvec
        lda #>WireOpenRangeFire
        sta fvec+1
        ldy #SL_WIRE
        jmp FarJump

; ------------------------------------------------------------------ StoryCheckSaltReach
; Called from SL_RIDE_LOGIC right after StepTravel finishes cleanly!
; Exact model/game.py:235: if story == 6 && py <= 2 && water > 0 && stamina > 0 -> story=7, +15 XP!
; Otherwise tail-jumps via FarJump to SL_WIRE:WireCheckAmbush (0 extra stack bytes!).
        SUBROUTINE
StoryCheckSaltReach
        ldy #ST_STORY
        jsr StReadByte
        cmp #6
        bne .no_sr
        lda py
        cmp #3                  ; py <= 2?
        bcs .no_sr
        lda water
        beq .no_sr
        lda stamina
        beq .no_sr
        lda #7
        ldy #ST_STORY
        jsr StWriteByte
        lda #15
        FAR_A SL_BASIN, BasinAddXP
        lda #6                  ; Scene 6 = WP7 The Alkali Crossing!
        ldx #ROOM_RIDE
        jsr LaunchStoryScene
        lda #1
        rts
.no_sr  lda #<WireCheckAmbush
        sta fvec
        lda #>WireCheckAmbush
        sta fvec+1
        ldy #SL_WIRE
        jmp FarJump

; Helper: A = scene_id (0..9), X = return_room
LaunchStoryScene
        ldy #ST_SCENE_ID
        jsr StWriteByte
        txa
        ldy #ST_SCENE_RET
        jsr StWriteByte
        lda #ROOM_STORY
        sta nextroom
        lda #0
        rts
