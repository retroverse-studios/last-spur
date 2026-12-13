; options.inc: Room 1 — 96x80 Warm Ivory-Gold Options & Seed Screen (SL_OPTS).
;
; Reached from the Western Title's "OPTIONS" menu (or SELECT on Title).
; Uses MODE_HIRES ($1E warm ivory-gold) so the player can preview Scanlines
; vs 30Hz Flicker live on screen!
;
; Menu items (op_sel = 0..3):
;   0 = SEED: XXXX     (Left/Right steps seed; Fire randomizes from frame)
;   1 = DISP: SCAN/FLK (Left/Right or Fire toggles Scanlines vs 30Hz Flicker)
;   2 = NEW GAME       (Fire initializes basin for SEED & enters Horizon Ride)
;   3 = BACK TO TITLE  (Fire or Reset returns to full-colour Western Title)

        SUBROUTINE
OptsInit
        lda #0
        sta op_sel
        sta op_step
        sta op_dirty
        sta op_tmp              ; 0 = LOAD TRAIL LOG (code), 1 = LOAD SAVEKEY (P2)
        lda #$FF
        sta cur
        rts

        SUBROUTINE
OptsWork
        ; If seeking START_POS to start a new game, step incrementally!
        bit op_dirty
        bpl .not_seek
        TIME_LEFT 36
        bcc .s_wait
        lda #START_POS
        FAR_A SL_BASIN, GalSeekStep
        bcc .s_wait
        lda #START_POS
        FAR_A SL_BASIN, DecodeSector
        lda #0
        sta op_dirty
        lda #ROOM_RIDE
        sta nextroom
.s_wait rts

.not_seek
        cmp #0
        beq .part0
        jmp .draw
.part0
        ; Live Left Difficulty switch sync -> redraw display row if changed
        lda flicker
        pha
        jsr SyncDisplay
        pla
        cmp flicker
        beq .no_sw
        lda #$01
        ora op_dirty
        sta op_dirty
.no_sw
        ; RESET -> back to Western Title
        lda btnNew
        and #$01
        beq .chk_sel
        lda #ROOM_TITLE
        sta nextroom
        rts

.chk_sel
        ; SELECT -> resume active game directly (if started!)
        lda btnNew
        and #$02
        beq .chk_up
        lda gflags
        and #$40
        beq .chk_up
        lda #ROOM_RIDE
        sta nextroom
        rts

.chk_up lda joyNew
        and #$10                ; UP
        beq .chk_dn
        lda op_sel
        beq .chk_dn
        dec op_sel
        lda #$01
        ora op_dirty
        sta op_dirty
.chk_dn lda joyNew
        and #$20                ; DOWN
        beq .chk_lr
        lda op_sel
        cmp #4
        bcs .chk_lr
        inc op_sel
        lda #$01
        ora op_dirty
        sta op_dirty

.chk_lr lda joyNew
        and #$C0
        beq .chk_fire
        ldx op_sel
        beq .chg_seed
        cpx #1
        beq .tog_disp
        cpx #4
        beq .tog_load
        jmp .chk_fire
.tog_load
        lda op_tmp
        eor #1
        sta op_tmp
        lda #$01
        ora op_dirty
        sta op_dirty
        jmp .draw

.chg_seed
        lda joyNew
        and #$80                ; RIGHT (+1)
        beq .s_dec
        inc seed
        bne .s_ok
        inc seed+1
        jmp .s_ok
.s_dec  lda seed
        bne .s_d1
        dec seed+1
.s_d1   dec seed
.s_ok   lda seed
        ora seed+1
        bne .s_mark
        inc seed
.s_mark lda #$01
        ora op_dirty
        sta op_dirty
        jmp .draw

.tog_disp
        lda flicker
        eor #1
        sta flicker
        lda #$01
        ora op_dirty
        sta op_dirty
        jmp .draw

.chk_fire
        lda btnNew
        and #$80                ; FIRE
        beq .draw
        lda op_sel
        beq .rand_seed
        cmp #1
        beq .tog_disp
        cmp #2
        beq .new_game
        cmp #4
        beq .load_log
        ; op_sel == 3: RESUME GAME (if game started) or BACK TO TITLE!
        lda gflags
        and #$40
        bne .resume_g
        lda #ROOM_TITLE
        sta nextroom
        rts
.resume_g
        lda #ROOM_RIDE
        sta nextroom
        rts
.load_log
        lda #1                  ; Load / Enter 25-digit Trail Log
        ldx op_tmp
        beq .ll_go
        lda #3                  ; Load full 128-byte save from Port 2 SaveKey!
.ll_go  ldy #ST_LOG_MODE
        jsr StWriteByte
        lda #ROOM_OPTS
        ldy #ST_LOG_RET
        jsr StWriteByte
        lda #ROOM_TRAIL
        sta nextroom
        rts

.rand_seed
        lda frame
        eor #$5A
        adc seed
        sta seed
        lda frame
        adc seed+1
        eor #$A5
        sta seed+1
        lda seed
        ora seed+1
        bne .rs_ok
        inc seed
.rs_ok  lda #$01
        ora op_dirty
        sta op_dirty
        jmp .draw

.new_game
        FAR SL_BASIN, BasinNewGame
        lda #$80
        sta op_dirty
        rts

; --- Incremental 96x80 text drawing (16 half-lines = 8 rows!) ---
.draw   lda op_step
        cmp #16
        bcc .init_draw
        lda op_dirty
        beq .done
        TIME_LEFT HUD_TICKS
        bcc .done
        ; Sweep interactive menu rows: half-lines 2..11 (op_step 16..25)!
        lda op_step
        cmp #26
        bcc .sweep
        lda #16
        sta op_step
.sweep  sec
        sbc #14                 ; 16->2 .. 25->11
        inc op_step
        FAR_A SL_TEXT, TxtDrawOpts
        lda op_step
        cmp #26
        bcc .done
        lda #0
        sta op_dirty
        lda #16
        sta op_step
.done   rts

.init_draw
        TIME_LEFT HUD_TICKS
        bcc .done
        lda op_step
        inc op_step
        FAR_A SL_TEXT, TxtDrawOpts
        rts
