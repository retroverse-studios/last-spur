; trail_txt.inc: M7 96x80 Warm Ivory-Gold Trail Log Renderer (SL_TRAIL_TXT).
;
; Renders 9 rows (18 half-lines: A = 0..17) for Room 9 (SL_TRAIL):
;   Row 0 (Y=4):  "TRAIL LOG - SAVE CODE" / "TRAIL LOG - LOAD CODE"
;   Row 1 (Y=12): "WRITE DOWN 25 DIGITS:" / "L/R:POS U/D:DIG F:LOAD"
;   Row 2 (Y=22): "  XXXXX   XXXXX" (groups 1 & 2: digits 0..4, 5..9)
;   Row 3 (Y=30): Caret '^' under active digit 0..9 (Load mode) or blank
;   Row 4 (Y=38): "  XXXXX   XXXXX" (groups 3 & 4: digits 10..14, 15..19)
;   Row 5 (Y=46): Caret '^' under active digit 10..19 (Load mode) or blank
;   Row 6 (Y=54): "  XXXXX   POS XX/25" (group 5: digits 20..24) or "  XXXXX   CAMPED DAWN"
;   Row 7 (Y=64): Caret '^' under active digit 20..24 OR status msg (READY/INVALID/OK)
;   Row 8 (Y=72): Footer ("FIRE/SEL: BACK TO CAMP" / "FIRE:LOAD  SEL:CANCEL")

        MAC TSTR
        lda #<{1}
        ldx #>{1}
        jsr TlStrAX
        ENDM

        SUBROUTINE
TlBegin sta g_tstart
        lda #0
        sta g_tlen
        lda #' 
        ldx #11
.c      sta g_txtbuf,x
        dex
        bpl .c
        rts

        SUBROUTINE
TlCh    sta mb
        lda g_tlen
        inc g_tlen
        sec
        sbc g_tstart
        bcc .sk
        cmp #12
        bcs .sk
        stx t0
        tax
        lda mb
        sta g_txtbuf,x
        ldx t0
.sk     rts

        SUBROUTINE
TlStrAX sta mw
        stx mw+1
TlStr   ldy #0
.l      lda (mw),y
        beq .d
        sta mb
        lda g_tlen
        inc g_tlen
        sec
        sbc g_tstart
        bcc .nx
        cmp #12
        bcs .nx
        tax
        lda mb
        sta g_txtbuf,x
.nx     iny
        bne .l
.d      rts

        SUBROUTINE
TlDec2  ldx #'0
.t      cmp #10
        bcc .o
        sec
        sbc #10
        inx
        bne .t
.o      pha
        txa
        jsr TlCh
        pla
        clc
        adc #'0
        jmp TlCh

; TlGroup5: prints 5 decimal digits from RAM_STATE[ST_LOG_DIG + A .. A+4]
        SUBROUTINE
TlGroup5
        sta r1                  ; start digit index
        lda #5
        sta r2
.lp     lda r1
        clc
        adc #ST_LOG_DIG
        tay
        jsr StReadByte
        clc
        adc #'0
        jsr TlCh
        inc r1
        dec r2
        bne .lp
        rts

; TlCaretRow: A = base digit index (0, 10, or 20), X = count (10 or 5).
; If tl_mode == 1 and tl_pos is in [A, A+X-1], places '^' at exact digit column!
        SUBROUTINE
TlCaretRow
        stx r2
        sta r1
        lda tl_mode
        beq .done
        lda tl_pos
        sec
        sbc r1
        bcc .done
        cmp r2
        bcs .done               ; tl_pos not in this row
        ; Column = 2 + offset (if offset < 5) or 5 + offset (if offset >= 5, after 3 spaces)
        cmp #5
        bcc .first_grp
        clc
        adc #3
.first_grp
        clc
        adc #2
        sta g_tlen
        lda #'^
        jmp TlCh
.done   rts

; ------------------------------------------------------------------ TxtDrawTrail
; Entry: A = half-line index (0..17)
        SUBROUTINE
TxtDrawTrail
        pha
        and #1
        beq .lf
        lda #12
.lf     jsr TlBegin
        pla
        lsr
        tax                     ; row = 0..8
        lda TlRowY,x
        pha                     ; push screen Y
        lda tl_mode
        cmp #2
        bcc .code_rows
        jmp DrawSaveKeyRow
.code_rows
        txa
        bne .r1

        ; --- Row 0: Header ---
        lda tl_mode
        bne .r0_ld
        TSTR StrTlSavH
        jmp TlFlDone
.r0_ld  TSTR StrTlLdH
        jmp TlFlDone

.r1     cmp #1
        bne .r2
        ; --- Row 1: Subheader ---
        lda tl_mode
        bne .r1_ld
        TSTR StrTlSavS
        jmp TlFlDone
.r1_ld  TSTR StrTlLdS
        jmp TlFlDone

.r2     cmp #2
        bne .r3
        ; --- Row 2: Digits 0..4 and 5..9 ---
        lda #2
        sta g_tlen
        lda #0
        jsr TlGroup5
        lda #10
        sta g_tlen
        lda #5
        jsr TlGroup5
        jmp TlFlDone

.r3     cmp #3
        bne .r4
        ; --- Row 3: Caret for digits 0..9 ---
        lda #0
        ldx #10
        jsr TlCaretRow
        jmp TlFlDone

.r4     cmp #4
        bne .r5
        ; --- Row 4: Digits 10..14 and 15..19 ---
        lda #2
        sta g_tlen
        lda #10
        jsr TlGroup5
        lda #10
        sta g_tlen
        lda #15
        jsr TlGroup5
        jmp TlFlDone

.r5     cmp #5
        bne .r6
        ; --- Row 5: Caret for digits 10..19 ---
        lda #10
        ldx #10
        jsr TlCaretRow
        jmp TlFlDone

.r6     cmp #6
        bne .r7
        ; --- Row 6: Digits 20..24 + Info ---
        lda #2
        sta g_tlen
        lda #20
        jsr TlGroup5
        lda #10
        sta g_tlen
        lda tl_mode
        bne .r6_ld
        TSTR StrCampDawn
        jmp TlFlDone
.r6_ld  TSTR StrPos
        lda tl_pos
        clc
        adc #1
        jsr TlDec2
        TSTR StrOf25
        jmp TlFlDone

.r7     cmp #7
        bne .r8
        ; --- Row 7: Caret (if Load & pos>=20 & no msg) OR Status Message ---
        lda tl_msg
        beq .r7_car
        cmp #1
        beq .m1
        cmp #2
        beq .m2
        TSTR StrMsgOk
        jmp TlFlDone
.m1     TSTR StrMsgReady
        jmp TlFlDone
.m2     TSTR StrMsgBad
        jmp TlFlDone
.r7_car lda #20
        ldx #5
        jsr TlCaretRow
        jmp TlFlDone

.r8     ; --- Row 8: Footer ---
        lda tl_mode
        bne .r8_ld
        TSTR StrFtSav
        jmp TlFlDone
.r8_ld  TSTR StrFtLd

TlFlDone
        pla
        FAR_A SL_TEXT, TxtFlush
        rts

TlRowY       .byte 4, 12, 22, 30, 38, 46, 54, 64, 72

StrTlSavH    .byte " TRAIL LOG - SAVE CODE",0
StrTlLdH     .byte " TRAIL LOG - LOAD CODE",0
StrTlSavS    .byte "WRITE DOWN 25 DIGITS:",0
StrTlLdS     .byte "L/R:POS U/D:DIG F:LOAD",0
StrCampDawn  .byte "CAMPED AT DAWN",0
StrPos       .byte "POS ",0
StrOf25      .byte "/25",0
StrMsgReady  .byte "TRAIL LOG READY!",0
StrMsgBad    .byte "INVALID LOG CODE!",0
StrMsgOk     .byte "CODE OK! LOADING...",0
StrFtSav     .byte "FIRE/SEL: BACK TO CAMP",0
StrFtLd      .byte "FIRE:LOAD  SEL:CANCEL",0

; ------------------------------------------------------------------ SaveKey / AtariVox Screen (Modes 2 & 3)
        SUBROUTINE
DrawSaveKeyRow
        txa
        bne .sk1
        TSTR StrSkHdr
        jmp TlFlDone
.sk1    cmp #1
        bne .sk2
        TSTR StrSkSub
        jmp TlFlDone
.sk2    cmp #2
        bne .sk3
        TSTR StrSkInfo1
        jmp TlFlDone
.sk3    cmp #3
        bne .sk4
        TSTR StrSkInfo2
        jmp TlFlDone
.sk4    cmp #4
        bne .sk6
        TSTR StrSkInfo3
        jmp TlFlDone
.sk6    cmp #6
        bne .sk8
        lda tl_msg
        cmp #5
        beq .m5
        cmp #6
        beq .m6
        cmp #8
        beq .m8
        cmp #7
        beq .m7
        TSTR StrSkSav
        jmp TlFlDone
.m5     TSTR StrSkSaved
        jmp TlFlDone
.m6     TSTR StrSkNone
        jmp TlFlDone
.m7     TSTR StrSkLd
        jmp TlFlDone
.m8     TSTR StrSkBad
        jmp TlFlDone
.sk8    cmp #8
        bne .sk_bl
        TSTR StrSkFoot
.sk_bl  jmp TlFlDone

StrSkHdr     .byte "  SAVEKEY / ATARIVOX",0
StrSkSub     .byte "PORT 2 EEPROM ($3000)",0
StrSkInfo1   .byte "FULL 128-BYTE SAVE:",0
StrSkInfo2   .byte "MAP + LANDMARKS + GEAR",0
StrSkInfo3   .byte "CASH + REP + WIRE + JOB",0
StrSkSav     .byte "SAVING TO SAVEKEY...",0
StrSkSaved   .byte "SAVED TO SAVEKEY!",0
StrSkNone    .byte "NO SAVEKEY FOUND!",0
StrSkLd      .byte "LOADING SAVEKEY...",0
StrSkBad     .byte "NO VALID SAVE DATA!",0
StrSkFoot    .byte "FIRE/SEL: CONTINUE",0
