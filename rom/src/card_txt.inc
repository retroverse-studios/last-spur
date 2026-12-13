; card_txt.inc: 96x80 Warm Ivory-Gold Card Deck & Renderer (SL_CARD_TXT).
;
; Renders 9 rows (18 half-lines: A = 0..17) for Room 7 (SL_CARD):
;   Row 0 (Y=4):  Card Title
;   Row 1 (Y=12): Live HUD ("$XXX DXX RK:X  H:X/X")
;   Row 2 (Y=22): Prose line 1
;   Row 3 (Y=30): Prose line 2
;   Row 4 (Y=38): Choice 0
;   Row 5 (Y=46): Choice 1
;   Row 6 (Y=54): Choice 2 (or blank)
;   Row 7 (Y=64): Outcome / Status Message (cd_msg)
;   Row 8 (Y=72): Controls legend ("UP/DN:SEL FIRE:OK SEL:GO" or "PRESS FIRE TO CONTINUE")
;
; Reuses SL_TEXT:TxtFlush (zero font duplication) and fast inline CdStr!

        MAC CSTR
        lda #<{1}
        ldx #>{1}
        jsr CdStrAX
        ENDM

        SUBROUTINE
CdBegin sta g_tstart
        lda #0
        sta g_tlen
        lda #' 
        ldx #11
.c      sta g_txtbuf,x
        dex
        bpl .c
        rts

        SUBROUTINE
CdCh    sta mb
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

; Fast inline string writer (~250 cycles faster than jsr CdCh per char!)
        SUBROUTINE
CdStrAX sta mw
        stx mw+1
CdStr   ldy #0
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
CdDec2  ldx #'0
.t      cmp #10
        bcc .o
        sec
        sbc #10
        inx
        bne .t
.o      pha
        txa
        jsr CdCh
        pla
        clc
        adc #'0
        jmp CdCh

        SUBROUTINE
CdDec3  ldx #'0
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
        jsr CdCh
        lda r0
        jmp CdDec2

        SUBROUTINE
CdCursor
        cmp cd_sel
        bne .sp
        lda #'>
        jsr CdCh
        lda #' 
        jmp CdCh
.sp     lda #' 
        jsr CdCh
        lda #' 
        jmp CdCh

; ------------------------------------------------------------------ TxtDrawCard
; Entry: A = half-line index (0..17)
        SUBROUTINE
TxtDrawCard
        pha
        and #1
        beq .lf
        lda #12
.lf     jsr CdBegin
        pla
        lsr
        tax                     ; row = 0..8
        lda CdRowY,x
        pha                     ; push screen Y
        txa
        bne .chk1

        ; --- Row 0: Card Title ---
        ldx cd_id
        lda CdTitLo,x
        ldy CdTitHi,x
        jsr CdPrintAY
        jmp CdFlDone

.chk1   cmp #1
        bne .chk7
        ; --- Row 1: "$XXX DXX RK:X  H:W/R" ---
        lda #'$
        jsr CdCh
        ldy #ST_CASH_LO
        jsr StReadByte
        sta r0
        ldy #ST_CASH_HI
        jsr StReadByte
        sta r1
        jsr CdDec3
        lda #' 
        jsr CdCh
        lda #'D
        jsr CdCh
        lda day
        jsr CdDec2
        CSTR StrRk
        ldy #ST_RANK
        jsr StReadByte
        clc
        adc #'0
        jsr CdCh
        CSTR StrHt
        ldy #ST_HEAT
        jsr StReadByte
        pha
        and #$0F
        clc
        adc #'0
        jsr CdCh
        lda #'/
        jsr CdCh
        pla
        lsr
        lsr
        lsr
        lsr
        clc
        adc #'0
        jsr CdCh
        jmp CdFlDone

.chk7   cmp #7
        bne .chk8
        ; --- Row 7: Outcome Message ---
        ldx cd_msg
        beq CdFlDone
        lda CdMsgLo,x
        ldy CdMsgHi,x
        jsr CdPrintAY
        jmp CdFlDone

.chk8   cmp #8
        bne .body
        ; --- Row 8: Controls Footer ---
        lda cd_done
        bne .f_done
        CSTR StrCdFoot
        jmp CdFlDone
.f_done CSTR StrCdCont
        jmp CdFlDone

.body   ; Rows 2..6:
        ;   row 2 = Prose 1 (cd_id)
        ;   row 3 = Prose 2 (cd_id)
        ;   row 4 = Choice 0 (if 0 < cd_max)
        ;   row 5 = Choice 1 (if 1 < cd_max)
        ;   row 6 = Choice 2 (if 2 < cd_max)
        cmp #4
        bcs .choice
        cmp #2
        bne .prose2
        ldx cd_id
        lda CdP1Lo,x
        ldy CdP1Hi,x
        jsr CdPrintAY
        jmp CdFlDone
.prose2 ldx cd_id
        lda CdP2Lo,x
        ldy CdP2Hi,x
        jsr CdPrintAY
        jmp CdFlDone

.choice sec
        sbc #4                  ; choice idx (0..2)
        cmp cd_max
        bcs CdFlDone            ; unused choice row -> blank!
        pha
        jsr CdCursor
        pla                     ; A = choice idx (0..2)
        ; table index = cd_id * 3 + choice_idx
        sta r0
        lda cd_id
        asl
        clc
        adc cd_id
        adc r0
        tax
        lda CdChLo,x
        ldy CdChHi,x
        jsr CdPrintAY

CdFlDone
        pla                     ; pop screen Y
        FAR_A SL_TEXT, TxtFlush
        rts

CdPrintAY
        sta mw
        sty mw+1
        jmp CdStr

CdRowY  .byte 4, 12, 22, 30, 38, 46, 54, 64, 72

; ------------------------------------------------------------------ Card Deck Strings (<= 24 chars!)
StrRk     .byte " RK:",0
StrHt     .byte "  H:",0
StrCdFoot .byte "UP/DN:SEL FIRE:OK SEL:GO",0
StrCdCont .byte "PRESS FIRE TO CONTINUE",0

; Titles (8 cards)
CdTitLo .byte <T0,<T1,<T2,<T3,<T4,<T5,<T6,<T7
CdTitHi .byte >T0,>T1,>T2,>T3,>T4,>T5,>T6,>T7
T0      .byte "MARSHAL CONTRACT",0
T1      .byte "SALOON RUMOR",0
T2      .byte "RANGE SMUGGLER",0
T3      .byte "TRAIL AMBUSH!",0
T4      .byte "BOUNTY HUNTER!",0
T5      .byte "OUTLAW CAMP",0
T6      .byte "OPEN RANGE SITE",0
T7      .byte "CAMP & TRAIL LOG",0

; Prose Line 1 (8 cards)
CdP1Lo  .byte <P1_0,<P1_1,<P1_2,<P1_3,<P1_4,<P1_5,<P1_6,<P1_7
CdP1Hi  .byte >P1_0,>P1_1,>P1_2,>P1_3,>P1_4,>P1_5,>P1_6,>P1_7
P1_0    .byte "WANTED GUNMAN ON SPUR.",0
P1_1    .byte "DROVER SAW CAMP SMOKE",0
P1_2    .byte "SLIP A RANGE PACKET",0
P1_3    .byte "A RIDER BLOCKS THE PASS",0
P1_4    .byte "A HUNTER KNOWS YOUR",0
P1_5    .byte "OFF-WIRE OUTLAW CAMP.",0
P1_6    .byte "YOU SEARCH THE LONELY",0
P1_7    .byte "RESTED BY THE CAMPFIRE.",0

; Prose Line 2 (8 cards)
CdP2Lo  .byte <P2_0,<P2_1,<P2_2,<P2_3,<P2_4,<P2_5,<P2_6,<P2_7
CdP2Hi  .byte >P2_0,>P2_1,>P2_2,>P2_3,>P2_4,>P2_5,>P2_6,>P2_7
P2_0    .byte "DUEL HIM FOR $30 + REP.",0
P2_1    .byte "MARK IT OR DUEL DRIFTER.",0
P2_2    .byte "FOR $30 OR DUEL DEADEYE.",0
P2_3    .byte "HAND ON HIS IRON.",0
P2_4    .byte "PRICE. NO EASY ESCAPE.",0
P2_5    .byte "SWAP COAT OR DRAW IRON.",0
P2_6    .byte "FRONTIER LANDMARK SITE.",0
P2_7    .byte "SAVE LOG, OPT, OR RIDE:",0

; Choices (8 cards x 3 slots = 24 pointers)
CdChLo  .byte <C00,<C01,<C01
        .byte <C10,<C11,<C11
        .byte <C20,<C21,<C22
        .byte <C30,<C31,<C32
        .byte <C40,<C41,<C41
        .byte <C50,<C51,<C52
        .byte <C60,<C61,<C62
        .byte <C70,<C71,<C72
CdChHi  .byte >C00,>C01,>C01
        .byte >C10,>C11,>C11
        .byte >C20,>C21,>C22
        .byte >C30,>C31,>C32
        .byte >C40,>C41,>C41
        .byte >C50,>C51,>C52
        .byte >C60,>C61,>C62
        .byte >C70,>C71,>C72

C00     .byte "DRAW IRON! (GUNHAND)",0
C01     .byte "PASS",0

C10     .byte "MARK CHART (+8 XP)",0
C11     .byte "DUEL DRIFTER ($20)",0

C20     .byte "TAKE $30 (WIRE HOT!)",0
C21     .byte "DUEL DEADEYE ($40)",0
C22     .byte "WALK AWAY",0

C30     .byte "DRAW IRON! (SHOWDOWN)",0
C31     .byte "RIDE AWAY (HORSE T2)",0
C32     .byte "PARLEY (RK2 OR $20)",0

C40     .byte "DRAW IRON! (GUNHAND)",0
C41     .byte "PAY $30 BRIBE",0

C50     .byte "COOL BOUNTY      $35",0
C51     .byte "OUTLAW DUEL (DEADEYE)",0
C52     .byte "MAKE CAMP UNTIL DAWN",0

C60     .byte "SEARCH SITE (+$25)",0
C61     .byte "MAKE CAMP UNTIL DAWN",0
C62     .byte "RIDE ON",0

C70     .byte "SAVE TRAIL LOG (CODE)",0
C71     .byte "SAVE TO SAVEKEY (P2)",0
C72     .byte "OPTIONS (DISP / SEED)",0

; Outcome Messages (1..11)
CdMsgLo .byte 0,<CM1,<CM2,<CM3,<CM4,<CM5,<CM6,<CM7,<CM8,<CM9,<CM10,<CM11
CdMsgHi .byte 0,>CM1,>CM2,>CM3,>CM4,>CM5,>CM6,>CM7,>CM8,>CM9,>CM10,>CM11
CM1     .byte "SITE MARKED ON MAP!",0
CM2     .byte "ALL SITES KNOWN! +8 XP",0
CM3     .byte "PAID $30! WIRE IS HOT!",0
CM4     .byte "PARLEY WORKED! +4 XP",0
CM5     .byte "PAID $20 TOLL. CLEAR!",0
CM6     .byte "OUTRAN THEM CLEANLY!",0
CM7     .byte "HUNTER BOUGHT OFF!",0
CM8     .byte "BOUNTY COOLED! (-$35)",0
CM9     .byte "NEED $35 CASH!",0
CM10    .byte "FOUND $25 CACHE! +12 XP",0
CM11    .byte "SITE ALREADY SEARCHED",0
