; savekey.inc: M7 SaveKey / AtariVox 24LC256 I2C EEPROM Driver (SL_SAVEKEY, Port 2).
;
; Hardware interface (Atari 2600/7800 Port 2 & Stella `-rc savekey`):
;   RIOT SWCHA ($0280) output latch kept at $00; open-drain lines driven via SWACNT ($0281):
;     Bit 2 ($04) = SDA (Right Port Left / Pin 3)
;     Bit 3 ($08) = SCL (Right Port Right / Pin 4)
;     Bits 4..7   = Left Joystick (always 0 = input)
;     Bits 0..1   = AtariVox SpeakJet (always 0 = input)
;
; EEPROM Slot: $3000..$307F (128 bytes, standard Atari 2600 homebrew scratchpad,
; 64-byte page-aligned; edit SK_ADDR_HI / SK_ADDR_LO for an allocated block).
;
; 128-Byte Binary Save Layout ($00..$7F in RAM_STATE+$0100 staging buffer):
;   $00..$03 : "LSP1" magic signature ($4C,$53,$50,$31)
;   $04..$0F : 12 persistent ZP bytes (seed, seed+1, px, py, az, day, tick=0,
;              water, stamina, gear, intact, gflags|$C0)
;   $10..$73 : Full RAM_STATE[$00..$63] (100 bytes: complete charted 16x16 map,
;              all 24 discovered landmarks, repair timers, exact cash/XP/rank,
;              tools, rep, heat, delivery job, story, town heats, side bits!)
;   $74..$7E : Reserved zeros (11 bytes)
;   $7F      : 8-bit rotl-xor checksum over bytes $00..$7E (init $5A)
;
; Every public routine runs in <= 2,200 cycles so NTSC 262 scanlines stay 100% locked!

SK_ADDR_HI      = $30           ; $3000..$307F (homebrew scratchpad)
SK_ADDR_LO      = $00
SK_DEV_WR       = $A0           ; 24LC256 I2C Write control byte
SK_DEV_RD       = $A1           ; 24LC256 I2C Read control byte

; Open-drain SWACNT bus states (with SWCHA = $00):
;   0 = input (pulled HIGH), 1 = output (driven LOW)
BUS_H_H         = $00           ; SCL=H, SDA=H (idle / released)
BUS_H_L         = $04           ; SCL=H, SDA=L (Start / Stop)
BUS_L_H         = $08           ; SCL=L, SDA=H (clock low, release SDA)
BUS_L_L         = $0C           ; SCL=L, SDA=L (clock low, drive SDA low)

; ================================================================== Low-Level I2C Bit-Bang
        SUBROUTINE
I2cStart
        lda #0
        sta SWCHA               ; keep output latch bits 2..3 = 0
        lda #BUS_H_H            ; SCL=1, SDA=1 (also valid Repeated Start setup)
        sta SWACNT
        lda #BUS_H_L            ; SDA 1->0 while SCL=1 = START!
        sta SWACNT
        lda #BUS_L_L            ; SCL 1->0
        sta SWACNT
        rts

        SUBROUTINE
I2cStop
        lda #BUS_L_L            ; SCL=0, SDA=0
        sta SWACNT
        lda #BUS_H_L            ; SCL 0->1 while SDA=0
        sta SWACNT
        lda #BUS_H_H            ; SDA 0->1 while SCL=1 = STOP! (all pins released)
        sta SWACNT
        rts

; I2cTxByte: sends byte in A (MSB first). Returns Carry=0 on ACK, Carry=1 on NACK!
; Clobbers A, X, r0; preserves Y.
        SUBROUTINE
I2cTxByte
        sta r0
        ldx #8
.bit    asl r0
        bcc .s0
        lda #BUS_L_H
        sta SWACNT
        lda #BUS_H_H
        sta SWACNT
        lda #BUS_L_H
        sta SWACNT
        jmp .nx
.s0     lda #BUS_L_L
        sta SWACNT
        lda #BUS_H_L
        sta SWACNT
        lda #BUS_L_L
        sta SWACNT
.nx     dex
        bne .bit
        ; 9th clock: read slave ACK (SDA=0 -> C=0 ACK, SDA=1 -> C=1 NACK)
        lda #BUS_L_H
        sta SWACNT
        lda #BUS_H_H
        sta SWACNT
        lda SWCHA
        and #$04
        cmp #$04                ; C=0 if ACK, C=1 if NACK
        lda #BUS_L_H            ; preserves Carry!
        sta SWACNT
        rts

; I2cRxByte: reads 1 byte from slave. A=0 sends ACK, A!=0 sends NACK.
; Returns byte in A. Clobbers X, r0, r1; preserves Y.
        SUBROUTINE
I2cRxByte
        sta r1
        lda #BUS_L_H
        sta SWACNT
        lda #0
        sta r0
        ldx #8
.bit    lda #BUS_H_H
        sta SWACNT
        lda SWCHA
        and #$04
        cmp #$04                ; C=1 if SDA high, C=0 if SDA low
        rol r0
        lda #BUS_L_H
        sta SWACNT
        dex
        bne .bit
        lda r1
        bne .nack
        lda #BUS_L_L            ; ACK (SDA=0)
        sta SWACNT
        lda #BUS_H_L
        sta SWACNT
        lda #BUS_L_L
        sta SWACNT
        lda #BUS_L_H
        sta SWACNT
        lda r0
        rts
.nack   lda #BUS_L_H            ; NACK (SDA=1)
        sta SWACNT
        lda #BUS_H_H
        sta SWACNT
        lda #BUS_L_H
        sta SWACNT
        lda r0
        rts

; ================================================================== 4-Byte Block I/O
; SkWriteBlock: A = block index (0..31). Writes 4 bytes from ST_SK_PAGE[A*4..+3]
; to 24LC256 EEPROM at $3000 + A*4 (<= 1,550 cycles -> guaranteed 262-line lock!).
; Returns A=0 (OK) or A=1 (NACK / no SaveKey).
        SUBROUTINE
SkWriteBlock
        asl
        asl
        sta r2                  ; buffer & low-addr offset (0, 4, 8 .. 124)
        jsr I2cStart
        lda #SK_DEV_WR
        jsr I2cTxByte
        bcs .err
        lda #SK_ADDR_HI
        jsr I2cTxByte
        bcs .err
        lda r2
        clc
        adc #SK_ADDR_LO
        jsr I2cTxByte
        bcs .err
        ldy r2
        lda #4
        sta t0
.wlp    jsr SkReadBuf
        jsr I2cTxByte
        bcs .err
        iny
        dec t0
        bne .wlp
        jsr I2cStop
        lda #0                  ; OK!
        rts
.err    jsr I2cStop
        lda #1                  ; NACK / no SaveKey!
        rts

; SkReadBlock: A = block index (0..31). Reads 4 bytes from 24LC256 EEPROM at
; $3000 + A*4 into ST_SK_PAGE[A*4..+3] (<= 1,750 cycles -> guaranteed 262-line lock!).
; Returns A=0 (OK) or A=1 (NACK / no SaveKey).
        SUBROUTINE
SkReadBlock
        asl
        asl
        sta r2                  ; buffer & low-addr offset (0..124)
        jsr I2cStart
        lda #SK_DEV_WR
        jsr I2cTxByte
        bcs .err
        lda #SK_ADDR_HI
        jsr I2cTxByte
        bcs .err
        lda r2
        clc
        adc #SK_ADDR_LO
        jsr I2cTxByte
        bcs .err
        ; Repeated Start for sequential read!
        jsr I2cStart
        lda #SK_DEV_RD
        jsr I2cTxByte
        bcs .err
        ldy r2
        lda #4
        sta t0
.rlp    lda t0
        cmp #1
        beq .last
        lda #0                  ; send ACK (more bytes follow)
        beq .rx
.last   lda #1                  ; send NACK on 8th byte before STOP
.rx     jsr I2cRxByte
        jsr SkWriteBuf
        iny
        dec t0
        bne .rlp
        jsr I2cStop
        lda #0                  ; OK!
        rts
.err    jsr I2cStop
        lda #1                  ; NACK / no SaveKey!
        rts

; ================================================================== Staging Pack / Verify / Unpack
; SkPackChunk: A = chunk index (0..7), packs 16 bytes into ST_SK_PAGE & updates tl_rem checksum.
        SUBROUTINE
SkPackChunk
        cmp #0
        bne .not0
        lda #$5A
        sta tl_rem
        ; Chunk 0 (bytes 0..15): "LSP1" + 12 persistent ZP bytes
        ldy #0
.hdr    lda SkMagic,y
        jsr .put_chk
        iny
        cpy #4
        bne .hdr
        ; Bytes 4..15 = seed..gflags (tick forced to 0, gflags |= $C0)
        ldx #0
.zp     lda seed,x
        cpx #6                  ; tick?
        bne .not_tk
        lda #0                  ; always wake at dawn!
.not_tk cpx #11                 ; gflags?
        bne .not_gf
        ora #$C0                ; at_camp=1, game_started=1
.not_gf jsr .put_chk
        iny
        inx
        cpx #12
        bne .zp
        rts

.not0   ; Chunks 1..7 (bytes 16..127): RAM_STATE[$00..$63] + zeros + byte 127 checksum!
        asl
        asl
        asl
        asl
        tay                     ; Y = dest offset in ST_SK_PAGE (16, 32 .. 112)
        lda #16
        sta t0
.cp     cpy #127
        beq .wr_chk
        cpy #116
        bcs .zero
        ; Read RAM_STATE[Y - 16]
        tya
        pha
        sec
        sbc #16
        tay
        jsr StReadByte
        sta r0
        pla
        tay
        lda r0
        jmp .do_put
.zero   lda #0
.do_put jsr .put_chk
        iny
        dec t0
        bne .cp
        rts
.wr_chk lda tl_rem
        jmp SkWriteBuf

; Helper: writes A to ST_SK_PAGE[Y] and folds A into rotl-xor checksum tl_rem
.put_chk
        jsr SkWriteBuf
        sta r1
        lda tl_rem
        cmp #$80
        rol
        eor r1
        sta tl_rem
        rts

SkMagic .byte "LSP1"

; SkVerifyChunk: A = chunk index (0..7). Accumulates checksum over bytes 0..126 in tl_rem,
; checks "LSP1" magic & bounds on chunk 0/3/4, checks final checksum on chunk 7!
; Returns A=0 (OK) or A=1 (invalid / blank EEPROM).
        SUBROUTINE
SkVerifyChunk
        sta r2
        cmp #0
        bne .v_run
        lda #$5A
        sta tl_rem
        ; Check magic "LSP1" in bytes 0..3
        ldy #0
.vmag   jsr SkReadBuf
        cmp SkMagic,y
        bne .vbad
        iny
        cpy #4
        bne .vmag
        ; Check seed != 0 (bytes 4..5)
        ldy #4
        jsr SkReadBuf
        sta r0
        iny
        jsr SkReadBuf
        ora r0
        beq .vbad
.v_run  lda r2
        asl
        asl
        asl
        asl
        tay                     ; Y = chunk*16
        lda #16
        sta t0
.vlp    cpy #127
        beq .v_end
        jsr SkReadBuf
        sta r1
        lda tl_rem
        cmp #$80
        rol
        eor r1
        sta tl_rem
        iny
        dec t0
        bne .vlp
        lda #0
        rts
.v_end  ; Check checksum byte 127 + story <= 9 + rank < 5
        jsr SkReadBuf
        cmp tl_rem
        bne .vbad
        ldy #16+ST_STORY
        jsr SkReadBuf
        cmp #10
        bcs .vbad
        ldy #16+ST_RANK
        jsr SkReadBuf
        cmp #5
        bcs .vbad
        lda #0                  ; VALID!
        rts
.vbad   lda #1                  ; INVALID / BLANK!
        rts

; SkUnpackChunk: A = chunk index (0..7). Restores 12 ZP bytes & all 100 RAM_STATE[$00..$63] bytes!
        SUBROUTINE
SkUnpackChunk
        cmp #0
        bne .u_st
        ; Chunk 0: bytes 4..15 -> seed..gflags
        ldy #4
        ldx #0
.uzp    jsr SkReadBuf
        sta seed,x
        iny
        inx
        cpx #12
        bne .uzp
        rts
.u_st   asl
        asl
        asl
        asl
        tay                     ; Y = 16, 32 .. 112
        lda #16
        sta t0
.ulp    cpy #116
        bcs .udone
        jsr SkReadBuf
        sta r0
        tya
        pha
        sec
        sbc #16
        tay
        lda r0
        jsr StWriteByte
        pla
        tay
        iny
        dec t0
        bne .ulp
.udone  rts
