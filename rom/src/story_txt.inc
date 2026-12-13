; story_txt.inc: Text Deck & Ending Tally Renderer for Room 8 (hosted in SL_ART3!).
;
; Renders 4 crisp 24-column text rows (8 half-lines: A = 0..7) beneath the
; 96x48 bespoke Western woodcut illustration at screen Y = 50, 58, 66, 74!
; Reuses SL_TEXT:TxtFlush (zero font duplication) and fast inline StStr!

        SUBROUTINE
ScBegin sta g_tstart
        lda #0
        sta g_tlen
        lda #' 
        ldx #11
.c      sta g_txtbuf,x
        dex
        bpl .c
        rts

        SUBROUTINE
ScCh    sta mb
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
ScStr   ldy #0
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
ScDec2  ldx #'0
.t      cmp #10
        bcc .o
        sec
        sbc #10
        inx
        bne .t
.o      pha
        txa
        jsr ScCh
        pla
        clc
        adc #'0
        jmp ScCh

        SUBROUTINE
ScDec3  ldx #'0
.h      lda r0
        sec
        sbc #100
        sta t0
        lda r1
        sbc #0
        bcc .hd
        sta r1
        lda t0
        sta r0
        inx
        bne .h
.hd     txa
        jsr ScCh
        lda r0
        jmp ScDec2

; ------------------------------------------------------------------ TxtDrawStory
; Entry: A = half-line index (0..7 -> rows 0..3 at Y = 50, 58, 66, 74)
        SUBROUTINE
TxtDrawStory
        pha
        and #1
        beq .lf
        lda #12
.lf     jsr ScBegin
        pla
        lsr
        tax                     ; row = 0..3
        lda ScRowY,x
        pha                     ; push screen Y
        txa
        beq .r_title
        cmp #1
        beq .r_p1
        cmp #2
        bne .r_row3
        jmp .r_p2
.r_row3

        ; --- Row 3 (Y=74): Prompt, WP8 Choice, OR Ending Tally! ---
        lda sc_id
        cmp #7
        beq .r_wp8
        cmp #8
        bcs .r_tally
        cmp #5
        beq .r_wp6
        lda #<StrScCont
        ldy #>StrScCont
        jmp .print_fl
.r_wp6  lda #<StrScDuel
        ldy #>StrScDuel
        jmp .print_fl
.r_wp8  lda sc_sel
        bne .wp8_p
        lda #<StrOptSpl
        ldy #>StrOptSpl
        jmp .print_fl
.wp8_p  lda #<StrOptPul
        ldy #>StrOptPul
        jmp .print_fl

.r_tally
        ; Ending Tally: "$XXX RK:X DUELS:XX FIRE!"
        lda #'$
        jsr ScCh
        ldy #ST_CASH_LO
        jsr StReadByte
        sta r0
        ldy #ST_CASH_HI
        jsr StReadByte
        sta r1
        jsr ScDec3
        lda #<StrTRk
        ldy #>StrTRk
        jsr .pr
        ldy #ST_RANK
        jsr StReadByte
        clc
        adc #'0
        jsr ScCh
        lda #<StrTDl
        ldy #>StrTDl
        jsr .pr
        ldy #ST_SHOWS_WON
        jsr StReadByte
        jsr ScDec2
        lda #<StrTFi
        ldy #>StrTFi
        jmp .print_fl

.r_title
        ldx sc_id
        lda ScTitLo,x
        ldy ScTitHi,x
        jmp .print_fl
.r_p1   ldx sc_id
        lda ScP1Lo,x
        ldy ScP1Hi,x
        jmp .print_fl
.r_p2   ldx sc_id
        lda ScP2Lo,x
        ldy ScP2Hi,x
.print_fl
        jsr .pr
        pla
        FAR_A SL_TEXT, TxtFlush
        rts
.pr     sta mw
        sty mw+1
        jmp ScStr

ScRowY  .byte 50, 58, 66, 74

; ------------------------------------------------------------------ 10 Cut-Scene Story Texts (<= 24 chars!)
StrScCont .byte "PRESS FIRE TO CONTINUE",0
StrScDuel .byte "FIRE: DRAW ON AMBUSH!",0
StrOptSpl .byte ">SPLICE WIRE  PULL POLES",0
StrOptPul .byte " SPLICE WIRE >PULL POLES",0
StrTRk    .byte " RK:",0
StrTDl    .byte " WIN:",0
StrTFi    .byte " F:OK",0

ScTitLo .byte <ST0,<ST1,<ST2,<ST3,<ST4,<ST5,<ST6,<ST7,<ST8,<ST9
ScTitHi .byte >ST0,>ST1,>ST2,>ST3,>ST4,>ST5,>ST6,>ST7,>ST8,>ST9
ST0     .byte "WP1: THE GHOST DISPATCH",0
ST1     .byte "WP2: POLE TEN THE BREAK",0
ST2     .byte "WP3: RETIRED LINEMAN",0
ST3     .byte "WP4: THE DOWNED RELAY",0
ST4     .byte "WP5: SEALED SURVEY MAP",0
ST5     .byte "WP6: SECOND DISPATCH!",0
ST6     .byte "WP7: THE SALT REACH",0
ST7     .byte "WP8: MERCER'S VALLEY",0
ST8     .byte "ENDING: SPLICED THE WIRE",0
ST9     .byte "ENDING: PULLED THE POLES",0

ScP1Lo  .byte <SP10,<SP11,<SP12,<SP13,<SP14,<SP15,<SP16,<SP17,<SP18,<SP19
ScP1Hi  .byte >SP10,>SP11,>SP12,>SP13,>SP14,>SP15,>SP16,>SP17,>SP18,>SP19
SP10    .byte "CLARA HANDS YOU A STRIP",0
SP11    .byte "THE COPPER WIRE IS CUT,",0
SP12    .byte "HE RECALLS MERCER'S KEY",0
SP13    .byte "YOU TRACE BURIED COPPER",0
SP14    .byte "MERCER FOUND SWEET WATER",0
SP15    .byte "A SPLICER BRIDGES POLE10",0
SP16    .byte "BLINDING WHITE ALKALI!",0
SP17    .byte "SILAS MERCER LIVES HERE",0
SP18    .byte "RAIL & GOLD FLOOD NORTH.",0
SP19    .byte "THE WIRE BURNS TO ASH.",0

ScP2Lo  .byte <SP20,<SP21,<SP22,<SP23,<SP24,<SP25,<SP26,<SP27,<SP28,<SP29
ScP2Hi  .byte >SP20,>SP21,>SP22,>SP23,>SP24,>SP25,>SP26,>SP27,>SP28,>SP29
SP20    .byte "FROM THE DEAD NORTH LINE",0
SP21    .byte "YET WARM WAX & HOOVES!",0
SP22    .byte "NORTH TO DOWNED RELAY.",0
SP23    .byte "CHECK BRIMSTONE OR JACK.",0
SP24    .byte "NORTH! RIDE TO SPLICER.",0
SP25    .byte "SYNDICATE RIDERS CLOSE!",0
SP26    .byte "HIDDEN VALLEY AHEAD H-1!",0
SP27    .byte "SPLICE LINE OR PULL IT?",0
SP28    .byte "THE LAST RANGE IS GONE.",0
SP29    .byte "VALLEY STAYS OFF MAPS.",0
