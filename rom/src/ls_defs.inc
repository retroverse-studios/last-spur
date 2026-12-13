; ls_defs.inc: Last Spur's 3E cartridge constants, macros, and core zero page.
;
; Dual-mode Atari 2600 3E framework (pure 6507, NTSC 262 scanlines locked):
;   - MODE_COLOR (1): Full 192-line NTSC colour kernels (Title, Horizon Ride,
;     Town Street, Showdown), with shared solid 60fps 48-pixel colour banners!
;   - MODE_HIRES (0): 96x80 warm-parchment high-res monochrome screens (Options,
;     Territory Map, Telegraph, Wanted Posters, Saloon, Trail Log), supporting
;     both Scanlines (flicker=0) and 30Hz Flicker (flicker!=0) selectable via
;     Options OR Left Difficulty switch!
;
; Uses kit/src/kit_macros.inc and build/gen/font.inc without modifying kit/.

        include "vcs.h"
        include "kit_macros.inc"

; 3E RAM banks
RAM_PIC         = 0             ; 96x80 monochrome picture (12 columns x 80 bytes)
RAM_STATE       = 1             ; persistent basin & game state

; Room display modes
MODE_HIRES      = 0             ; 160-line 96x80 monochrome picture (Scanlines / Flicker)
MODE_COLOR      = 1             ; 192-line full-colour custom NTSC kernel

; Timers (TIM64T, 64 cycles/tick)
HI_VB_TIM       = 61            ; 96x80 mode: aligned after WSYNC -> 52 VBLANK lines
HI_OS_TIM       = 52            ; 96x80 mode: 46 Overscan lines
COL_VB_TIM      = 41            ; 192-line colour mode: aligned after WSYNC -> 37 VBLANK lines
COL_OS_TIM      = 34            ; 192-line colour mode: 29-30 Overscan lines

CLEAR_UNITS     = 8             ; clearing RAM_PIC: 8 units of 128 bytes
CURSOR_COL      = $0E           ; hardware ball cursor: bright white
X0              = 32            ; 96x80 picture left edge in colour clocks
BAN_TX          = 56            ; centred 48-pixel solid banner X (56..103)
TEXT_TICKS      = 32            ; ticks for bare DrawStr(12)
HUD_TICKS       = 45            ; ticks for TxtBegin + format + DrawStr(12) in Options
ST_ROW          = 64            ; 96x80 status row
KN_ROW          = 72            ; 96x80 bottom/knob row

; RAM Bank 0 (RAM_PIC) layout when used by Room 2 (Colour Territory Map):
;   16 rows x 5 PF bytes x 2 layers = 160 bytes + 30-byte Banner 2 = 190 bytes!
MAP_LA_L1       = $F000         ; 16 bytes: Layer A Left PF1  (rows 0..15)
MAP_LA_L2       = $F010         ; 16 bytes: Layer A Left PF2
MAP_LA_R0       = $F020         ; 16 bytes: Layer A Right PF0
MAP_LA_R1       = $F030         ; 16 bytes: Layer A Right PF1
MAP_LA_R2       = $F040         ; 16 bytes: Layer A Right PF2
MAP_LB_L1       = $F050         ; 16 bytes: Layer B Left PF1  (rows 0..15)
MAP_LB_L2       = $F060         ; 16 bytes: Layer B Left PF2
MAP_LB_R0       = $F070         ; 16 bytes: Layer B Right PF0
MAP_LB_R1       = $F080         ; 16 bytes: Layer B Right PF1
MAP_LB_R2       = $F090         ; 16 bytes: Layer B Right PF2
MAP_BAN2        = $F0A0         ; 30 bytes: Banner 2 (6 cols x 5 rows, 48px solid!)
MAP_B2_C0       = MAP_BAN2 + 0
MAP_B2_C1       = MAP_BAN2 + 5
MAP_B2_C2       = MAP_BAN2 + 10
MAP_B2_C3       = MAP_BAN2 + 15
MAP_B2_C4       = MAP_BAN2 + 20
MAP_B2_C5       = MAP_BAN2 + 25

; RAM Bank 1 (RAM_STATE) offsets from $F000 (read) / $F400 (write)
ST_CHARTED      = $00           ; 32 bytes: 1 bit per sector (y*16 + x)
ST_KNOWN_LM     = $20           ;  3 bytes: 1 bit per landmark (0..23)
ST_REPAIR       = $23           ;  8 bytes: repair due day per span (0..7)
ST_CASH_LO      = $2B           ;  1 byte: cash low
ST_CASH_HI      = $2C           ;  1 byte: cash high
ST_TOOLS        = $2D           ;  1 byte: 4-bit tool mask
ST_HEAT         = $2E           ;  1 byte: wire heat (low nib) | range heat (high nib)
ST_CURX         = $2F           ;  1 byte: Map cursor X (0..15)
ST_CURY         = $30           ;  1 byte: Map cursor Y (0..15)
ST_OVL          = $31           ;  1 byte: Map overlay (0..2)
ST_REP          = $32           ;  1 byte: rep_iron (low nib) | rep_range (high nib)
ST_XP           = $33           ;  1 byte: player XP (0..255)
ST_RANK         = $34           ;  1 byte: player rank (0..4)
ST_TOWN_ID      = $35           ;  1 byte: active town id (0..6) in Street/Bldg
ST_BLDG_ID      = $36           ;  1 byte: active building (0=Saloon,1=Depot,2=Sheriff,3=Livery)
ST_STREET_X     = $37           ;  1 byte: saved Street horse/rider X (12..136)
ST_JOB_DST      = $38           ;  1 byte: active delivery target town (0..6) or $FF
ST_JOB_PAY      = $39           ;  1 byte: active delivery payout ($)
ST_STORY        = $3A           ;  1 byte: main story stage (0..9)
ST_TOWN_HEAT    = $40           ;  7 bytes: known wire heat (0..3) per town (0..6)
ST_WIT_CNT      = $47           ;  1 byte: active physical WitnessRiders (0..4)
ST_WIT_X        = $48           ;  4 bytes: witness X (0..15)
ST_WIT_Y        = $4C           ;  4 bytes: witness Y (0..15)
ST_WIT_DST      = $50           ;  4 bytes: witness target town id (0..6)
ST_WIT_TTL      = $54           ;  4 bytes: witness TTL steps remaining
ST_DUEL_DIFF    = $58           ;  1 byte: Showdown difficulty (0=Drifter, 1=Gunhand, 2=Deadeye)
ST_DUEL_TYPE    = $59           ;  1 byte: 0=Contract/Duel, 1=Trail Ambush, 2=Bounty Fight
ST_DUEL_RET     = $5A           ;  1 byte: Room to return to after Showdown win
ST_DUEL_RES     = $5B           ;  1 byte: Last Showdown outcome (0=none,1=clean,2=lightn,3=early,4=slow)
ST_CARD_ID      = $5C           ;  1 byte: Active 96x80 Card id (0..15)
ST_CARD_RET     = $5D           ;  1 byte: Room to return to from Card
ST_CARD_PAR     = $5E           ;  1 byte: Extra card parameter (landmark/town id)
ST_SHOWS_WON    = $5F           ;  1 byte: Total showdowns won
ST_SIDE_BITS    = $60           ;  1 byte: 5-bit side-story / landmark-cleared flags
ST_SCENE_ID     = $61           ;  1 byte: Active Cut Scene id (0..9) for Room 8
ST_SCENE_RET    = $62           ;  1 byte: Room to return to after Cut Scene
ST_STORY_POST   = $63           ;  1 byte: Non-zero when returning from WP6 Showdown!
ST_LOG_MODE     = $64           ;  1 byte: Room 9 mode (0=CodeSave, 1=CodeLoad, 2=SaveKeySave, 3=SaveKeyLoad)
ST_LOG_RET      = $65           ;  1 byte: Room to return to from Room 9 Trail Log
ST_LOG_TMP      = $66           ; 10 bytes: 80-bit scratch for Mul10 decode ($66..$6F)
ST_LOG_DIG      = $70           ; 25 bytes: 25 decimal digits (0..9) for Trail Log ($70..$88)
ST_SK_PAGE      = $F100         ; 128-byte SaveKey staging buffer in RAM_STATE ($0100..$017F)
ST_CLEAR_END    = $64           ; NOTE: Keep ST_CLEAR_END at $64 (Trail Log buffers are transient!)

; Macros for cross-slice FarCall
        MAC FAR ; slice, addr
        lda #<{2}
        sta fvec
        lda #>{2}
        sta fvec+1
        ldy #{1}
        jsr FarCall
        ENDM

        MAC FAR_A ; slice, addr (passes A into routine!)
        ldy #<{2}
        sty fvec
        ldy #>{2}
        sty fvec+1
        ldy #{1}
        jsr FarCall
        ENDM

; ------------------------------------------------------------------ Core Zero Page ($80..$96)
        seg.u vars
        org $80
frame    ds 1
curslice ds 1                   ; active ROM slice at $F000-$F7FF
room     ds 1
nextroom ds 1                   ; $FF = stay; else room to enter next frame
clearing ds 1                   ; >1 clearing RAM_PIC; 1 call RoomInit; 0 running
joy      ds 1                   ; bit 7 R, 6 L, 5 D, 4 U (1 = pushed)
joyNew   ds 1                   ; newly pushed this frame
btn      ds 1                   ; bit 7 Fire, 1 Select, 0 Reset (1 = pressed)
btnNew   ds 1
tcol     ds 1                   ; 96x80 text col (0..23, even)
trow     ds 1                   ; 96x80 text top row (0..74)
tptr     ds 2                   ; 96x80 text pointer
tlen     ds 1                   ; 96x80 text length (even)
cur      ds 1                   ; 96x80 ball cursor row (79 - row; $FF = hidden)
flicker  ds 1                   ; 96x80 display mode: 0 = scanlines, 1 = 30Hz flicker
; Shared scratch (7 bytes — free inside colour kernels too!)
mw       ds 2
mb       ds 1
r0       ds 1
r1       ds 1
r2       ds 1
t0       ds 1
g1       = r0
g2       = r1
gy       = r2
wp       = mw

GAMEZP                          ; persistent game state starts at $97
