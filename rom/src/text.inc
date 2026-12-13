; text.inc: Font, 96x80 DrawStr, 48px PackBan48Impl & Options UI (SL_TEXT).
;
; Hosts font.inc (320B) outside the fixed slice so ls_fixed.inc stays roomy!
; Public entry points (called via FarCall):
;   PackBan48Impl  packs 12 ASCII chars at (tptr) into 30-byte ZP `ban_buf`
;   TxtDrawOpts    A = half-line (0..13) -> Options & Seed screen (Room 1)

        include "font.inc"

; ------------------------------------------------------------------ PackBan48Impl
; Packs 12 ASCII chars at (tptr) into 30-byte ZP `ban_buf` (6 cols x 5 bottom-up rows).
        SUBROUTINE
PackBan48Impl
        lda #0
        sta r2                  ; dest col offset: 0, 5, 10, 15, 20, 25
        sta tcol                ; src char offset: 0, 2, 4, 6, 8, 10
.pair   ldy tcol
        lda (tptr),y
        sec
        sbc #32
        sta g1
        iny
        lda (tptr),y
        sec
        sbc #32
        sta g2
        ldy r2
        ldx g1
        lda FontR0,x
        asl
        asl
        asl
        asl
        ldx g2
        ora FontR0,x
        sta ban_buf+4,y
        ldx g1
        lda FontR1,x
        asl
        asl
        asl
        asl
        ldx g2
        ora FontR1,x
        sta ban_buf+3,y
        ldx g1
        lda FontR2,x
        asl
        asl
        asl
        asl
        ldx g2
        ora FontR2,x
        sta ban_buf+2,y
        ldx g1
        lda FontR3,x
        asl
        asl
        asl
        asl
        ldx g2
        ora FontR3,x
        sta ban_buf+1,y
        ldx g1
        lda FontR4,x
        asl
        asl
        asl
        asl
        ldx g2
        ora FontR4,x
        sta ban_buf+0,y
        lda r2
        clc
        adc #5
        sta r2
        inc tcol
        inc tcol
        lda tcol
        cmp #12
        bne .pair
        rts

; ------------------------------------------------------------------ 96x80 DrawStr
; Local DrawStr reading FontR0..FontR4 directly in SL_TEXT and calling Put5Rows!
        SUBROUTINE
DrawStr ldy #0
.p      lda (tptr),y
        sec
        sbc #32
        sta mw                  ; save c1 in mw (Put5Rows uses wp=mw after we read font!)
        iny
        lda (tptr),y
        sec
        sbc #32
        sta mw+1                ; save c2 in mw+1
        iny
        tya
        pha                     ; save string index on stack

        ldx mw
        ldy mw+1
        lda FontR0,x
        asl
        asl
        asl
        asl
        ora FontR0,y
        sta mb
        lda FontR1,x
        asl
        asl
        asl
        asl
        ora FontR1,y
        sta r0
        lda FontR2,x
        asl
        asl
        asl
        asl
        ora FontR2,y
        sta r1
        lda FontR3,x
        asl
        asl
        asl
        asl
        ora FontR3,y
        sta r2
        lda FontR4,x
        asl
        asl
        asl
        asl
        ora FontR4,y
        sta t0
        jsr Put5Rows

        pla
        tay
        cpy tlen
        bne .p
        rts

; ------------------------------------------------------------------ Core buffer
        SUBROUTINE
TxtBegin
        sta g_tstart
        lda #0
        sta g_tlen
        lda #' 
        ldx #11
.c      sta g_txtbuf,x
        dex
        bpl .c
        rts

        SUBROUTINE
TxtCh   sta mb
        lda g_tlen
        inc g_tlen
        sec
        sbc g_tstart
        bcc .skip
        cmp #12
        bcs .skip
        stx t0
        tax
        lda mb
        sta g_txtbuf,x
        ldx t0
.skip   rts

        SUBROUTINE
TxtStr  ldy #0
.l      lda (mw),y
        beq .d
        jsr TxtCh
        iny
        bne .l
.d      rts

        SUBROUTINE
TxtTab  sta g_tlen
        rts

        SUBROUTINE
TxtHexByte
        pha
        lsr
        lsr
        lsr
        lsr
        jsr .nib
        pla
        and #$0F
.nib    tax
        lda HexDigits,x
        jmp TxtCh

HexDigits .byte "0123456789ABCDEF"

        SUBROUTINE
TxtFlush
        sta trow
        lda g_tstart
        sta tcol
        lda #<g_txtbuf
        sta tptr
        lda #>g_txtbuf
        sta tptr+1
        lda #12
        sta tlen
        jmp DrawStr

; ------------------------------------------------------------------ Options Lines
; TxtDrawOpts: A = half-line index (0..13):
        SUBROUTINE
TxtDrawOpts
        pha
        and #1
        beq .left
        lda #12
.left   jsr TxtBegin
        pla
        lsr
        tax
        lda OpRow,x
        pha
        txa
        bne .n0
        lda #<StrOpHdr
        sta mw
        lda #>StrOpHdr
        sta mw+1
        jsr TxtStr
        jmp .fl
.n0     cmp #1
        bne .n1
        lda #0
        jsr .cursor
        lda #<StrSeed
        sta mw
        lda #>StrSeed
        sta mw+1
        jsr TxtStr
        lda seed+1
        jsr TxtHexByte
        lda seed
        jsr TxtHexByte
        lda #18
        jsr TxtTab
        lda #<StrLR
        sta mw
        lda #>StrLR
        sta mw+1
        jsr TxtStr
        jmp .fl
.n1     cmp #2
        bne .n2
        lda #1
        jsr .cursor
        lda #<StrDisp
        sta mw
        lda #>StrDisp
        sta mw+1
        jsr TxtStr
        lda flicker
        bne .flk
        lda #<StrScan
        sta mw
        lda #>StrScan
        sta mw+1
        jsr TxtStr
        jmp .fl
.flk    lda #<StrFlick
        sta mw
        lda #>StrFlick
        sta mw+1
        jsr TxtStr
        jmp .fl
.n2     cmp #3
        bne .n3
        lda #2
        jsr .cursor
        lda #<StrNewGame
        sta mw
        lda #>StrNewGame
        sta mw+1
        jsr TxtStr
        jmp .fl
.n3     cmp #4
        bne .n4
        lda #3
        jsr .cursor
        lda gflags
        and #$40
        bne .res_lbl
        lda #<StrBack
        sta mw
        lda #>StrBack
        sta mw+1
        jmp .pr_b
.res_lbl
        lda #<StrResume
        sta mw
        lda #>StrResume
        sta mw+1
.pr_b   jsr TxtStr
        jmp .fl
.n4     cmp #5
        bne .n5
        lda #4
        jsr .cursor
        lda op_tmp
        bne .ld_sk
        lda #<StrLoadLog
        sta mw
        lda #>StrLoadLog
        sta mw+1
        jmp .pr_ld
.ld_sk  lda #<StrLoadSk
        sta mw
        lda #>StrLoadSk
        sta mw+1
.pr_ld  jsr TxtStr
        jmp .fl
.n5     cmp #6
        bne .n6
        lda #<StrOpCtl1
        ldx #>StrOpCtl1
        jmp .direct
.n6     lda #<StrOpCtl2
        ldx #>StrOpCtl2
.direct ; Direct ROM DrawStr (skips TxtCh loop -> saves ~950 cycles!)
        clc
        adc g_tstart            ; +0 for left half, +12 for right half
        sta tptr
        txa
        adc #0
        sta tptr+1
        pla
        sta trow
        lda g_tstart
        sta tcol
        lda #12
        sta tlen
        jmp DrawStr

.fl     pla
        jmp TxtFlush

.cursor cmp op_sel
        bne .sp
        lda #'>
        jsr TxtCh
        lda #' 
        jmp TxtCh
.sp     lda #' 
        jsr TxtCh
        lda #' 
        jmp TxtCh

OpRow   .byte 4, 14, 22, 30, 38, 46, 62, KN_ROW

StrOpHdr     .byte "   LAST SPUR OPTIONS",0
StrSeed      .byte "SEED: ",0
StrLR        .byte "<L/R>",0
StrDisp      .byte "DISP: ",0
StrScan      .byte "SCANLINES <L/R>",0
StrFlick     .byte "FLICKER   <L/R>",0
StrNewGame   .byte "NEW GAME",0
StrBack      .byte "BACK TO TITLE",0
StrResume    .byte "RESUME GAME",0
StrLoadLog   .byte "LOAD: TRAIL LOG <L/R>",0
StrLoadSk    .byte "LOAD: SAVEKEY   <L/R>",0
StrOpCtl1    .byte "RIDE:UP CAMP:DN  MAP:SEL",0
StrOpCtl2    .byte "FIRE:OK L/R:CHG  SW:DISP",0

; ------------------------------------------------------------------ Bldg Status Messages (M3/M4)
; TxtDrawBldgMsg: A = msg id (0..13), g_tstart = 0 or 12. Formats & flushes row ST_ROW!
        SUBROUTINE
TxtDrawBldgMsg
        tax
        lda BMsgLo,x
        sta mw
        lda BMsgHi,x
        sta mw+1
        jsr TxtStr
        lda #ST_ROW
        jmp TxtFlush

BMsgLo  .byte <BM0,<BM1,<BM2,<BM3,<BM4,<BM5,<BM6,<BM7,<BM8,<BM9,<BM10,<BM11,<BM12,<BM13
BMsgHi  .byte >BM0,>BM1,>BM2,>BM3,>BM4,>BM5,>BM6,>BM7,>BM8,>BM9,>BM10,>BM11,>BM12,>BM13
BM0     .byte " ",0
BM1     .byte "BOUGHT!",0
BM2     .byte "NOT ENOUGH CASH!",0
BM3     .byte "UNAVAILABLE / OWNED",0
BM4     .byte "RESTED UNTIL DAWN!",0
BM5     .byte "JOB TAKEN! CHECK MAP",0
BM6     .byte "JOB PAID! +16 XP",0
BM7     .byte "BOUNTY FINE PAID!",0
BM8     .byte "NEED RANK 2 (GUN)!",0
BM9     .byte "WIRE CUT! (5D REPAIR)",0
BM10    .byte "NEED WIRE CUTTERS!",0
BM11    .byte "WIRE MENDED! +$25",0
BM12    .byte "NEED SPLICER KIT!",0
BM13    .byte "HEIST +$45! WIRE HOT!",0
