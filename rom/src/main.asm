; Last Spur — M2 Cartridge: Territory & Ride (32K 3E, 16 slices x 2K)
;
; Dual-mode 262-line NTSC architecture:
;   Room 0 = Western Title  (192-line full-colour sunset marquee + solid 48px menus)
;   Room 1 = Options & Seed (96x80 warm ivory-gold, Seed + Scanlines/Flicker toggle)
;   Room 2 = Territory Map  (96x80 warm parchment-gold, 16x16 Cinder Basin, 3 overlays)
;   Room 3 = Horizon Ride   (192-line full-colour ride + compass/gauges + 48px banner)
;
; Pure 6507, NTSC 262 scanlines locked, documented opcodes only.
; Rules match ../model/ bit-for-bit.

        processor 6502

SLICES          = 32            ; 64K 3E (grows up to 128 slices / 256K)
SL_TITLE        = 0             ; Room 0: 192-line Western Title + room table
SL_OPTS         = 1             ; Room 1: 96x80 Warm-Parchment Options & Seed
SL_MAP          = 2             ; Room 2: 96x80 Warm-Parchment Territory Map
SL_RIDE         = 3             ; Room 3: 192-line Horizon Ride colour kernel + sprites
SL_BASIN        = 4             ; M1-exact LFSR, Cinder Basin decode, travel, camp
SL_RIDE_LOGIC   = 5             ; Ride logic, 40-col ridge, compass/gauges, landmarks, 48px HUD
SL_TEXT         = 6             ; 96x80 text builder (Options) + landmark names
SL_MAP_LOGIC    = 7             ; Colour Map logic, Trail Ride, Bresenham wires, 48px banners
SL_STREET       = 8             ; Room 4: 192-line Town Street kernel + facades + sprites
SL_STREET_LOGIC = 9             ; Town Street logic, 48px banner & M3 Economy engine
SL_BLDG         = 10            ; Room 5: 96x80 Building Interiors logic (Saloon/Depot/Sheriff/Livery)
SL_BLDG_TXT     = 11            ; 96x80 Building Interiors text & menu renderer
SL_WIRE         = 12            ; M4: Wire circuit BFS, cut/mend, lineman repairs & WitnessRiders
SL_SHOW         = 13            ; Room 6: 192-line High Noon Showdown kernel + poses/palettes
SL_SHOW_LOGIC   = 14            ; M5: Showdown state machine, TIA audio & RPG outcomes
SL_CARD         = 15            ; Room 7: 96x80 People, Faction, Outlaw Camp & Trail Cards
SL_CARD_TXT     = 16            ; M5: Card deck prose, choices & 96x80 renderer
SL_STORY        = 17            ; Room 8: 96x80 Illustrated Cut Scene Theater & Story Spine
SL_ART0         = 18            ; M6: Cut-scene illustrations 0, 1, 2 (WP1..WP3)
SL_ART1         = 19            ; M6: Cut-scene illustrations 3, 4, 5 (WP4..WP6)
SL_ART2         = 20            ; M6: Cut-scene illustrations 6, 7, 8 (WP7, WP8, Ending A)
SL_ART3         = 21            ; M6: Cut-scene illustration 9 (Ending B) + Story Text Deck
SL_TRAIL        = 22            ; Room 9: 80-bit / 25-digit Trail Log Save & Restore Engine
SL_TRAIL_TXT    = 23            ; M7: Trail Log 96x80 renderer & keypad/joystick UI
SL_AUDIO        = 24            ; M7: TIA Western Title theme, hoofbeats, campfire & SFX
SL_SAVEKEY      = 25            ; M7: SaveKey / AtariVox 24LC256 I2C EEPROM driver (Port 2)
ROOMTAB_SLICE   = SL_TITLE

        include "ls_defs.inc"

ROOM_TITLE      = 0
ROOM_OPTS       = 1
ROOM_MAP        = 2
ROOM_RIDE       = 3
ROOM_STREET     = 4
ROOM_BLDG       = 5
ROOM_SHOW       = 6
ROOM_CARD       = 7
ROOM_STORY      = 8
ROOM_TRAIL      = 9

; ------------------------------------------------------------------ Persistent Game ZP ($97..$AB = 21 bytes)
        org GAMEZP
seed     ds 2                   ; 16-bit Cinder Basin seed (default $1879)
px       ds 1                   ; player sector X (0..15)
py       ds 1                   ; player sector Y (0..15)
az       ds 1                   ; compass azimuth (0..255: 0=N, 64=E, 128=S, 192=W)
day      ds 1                   ; current day (1..255)
tick     ds 1                   ; time of day (0..23: 0..11 day, 12..23 dusk/night)
water    ds 1                   ; canteen water (0..16)
stamina  ds 1                   ; horse stamina (0..20)
gear     ds 1                   ; low nibble = horse (0..3), high nibble = canteen (0..3)
intact   ds 1                   ; 8-bit intact telegraph spans ($FF at start)
gflags   ds 1                   ; bit 7 = at_camp, bit 6 = game_started
sw_prev  ds 1                   ; previous SWCHB & $40 (Left Difficulty edge detect)
reg      ds 2                   ; 16-bit Galois LFSR register
regq     ds 1                   ; sector index (0..255) currently in reg
sec_attr ds 1                   ; decoded sector: b0..1 bio, b2..3 wat, b4..5 haz, b6..7 enc
sec_lm   ds 1                   ; decoded landmark id (0..23) or $FF
fvec     ds 2                   ; FarCall target address
fsave    ds 1                   ; FarCall A scratch

ROOM_LOCAL_ZP                   ; per-room overlaid local ZP ($AC..$EE = 67 bytes, stack $EF..$FF!)

; --- Shared 30-byte solid 60fps 48-pixel banner buffer (used by MODE_COLOR rooms!) ---
        org ROOM_LOCAL_ZP
ban_buf  ds 30                  ; 6 columns x 5 rows (bottom-up: +4=top .. +0=bottom)
ban_c0   = ban_buf + 0
ban_c1   = ban_buf + 5
ban_c2   = ban_buf + 10
ban_c3   = ban_buf + 15
ban_c4   = ban_buf + 20
ban_c5   = ban_buf + 25
COLOR_LOCAL_ZP

; --- Room 0: Full-Colour Western Title local ZP ---
        org COLOR_LOCAL_ZP
ti_sel   ds 1                   ; 0 = SET OUT, 1 = OPTIONS
ti_seek  ds 1                   ; non-zero while seeking LFSR to START_POS
ti_col0  ds 1                   ; banner colour for SET OUT
ti_col1  ds 1                   ; banner colour for OPTIONS
TI_END
        IF TI_END > $EF
            ECHO "Title ZP overflow:", TI_END
            ERR
        ENDIF

; --- Room 3: Full-192-Line Horizon Ride local ZP ---
        org COLOR_LOCAL_ZP
rd_sky   ds 1                   ; sky phase 0..15
rd_gnd   ds 1                   ; ground palette index (biome<<2)|light
rd_scr   ds 1                   ; ground scroll 0..255
rd_dist  ds 1                   ; forward distance (0..63; bit 7 = pending move dir in b0..1)
rd_l0_x  ds 1                   ; landmark 0 X (16..140)
rd_l1_x  ds 1                   ; landmark 1 X (16..140)
rd_nu    ds 1                   ; low nibble = NUSIZ0 ($00/$05), high nibble = NUSIZ1 ($00/$50)
rd_sp0   ds 2                   ; landmark 0 gfx ptr
rd_sp1   ds 2                   ; landmark 1 gfx ptr
rd_sc0   ds 2                   ; landmark 0 col ptr
rd_sc1   ds 2                   ; landmark 1 col ptr
rd_pf    ds 18                  ; 3 tiers x 6 bytes asymmetrical 40-col ridge
rd_hud   ds 1                   ; bit 0 = rebuild 48px banner
rd_msg   ds 1                   ; temp banner message id (0..4)
rd_mtmr  ds 1                   ; temp message countdown frames
rd_cmp_l ds 1                   ; left compass/water gauge PF1
rd_cmp_r ds 1                   ; right stamina gauge PF2
RD_END
ZPEND   = RD_END
        ECHO "Ride ZP end:", RD_END, "(limit $F1)"
        IF RD_END > $F1
            ECHO "Ride ZP overflow:", RD_END
            ERR
        ENDIF

; Aliases into rd_pf for fast indexed kernel reads
rl0     = rd_pf + 0
rl1     = rd_pf + 3
rl2     = rd_pf + 6
rr0     = rd_pf + 9
rr1     = rd_pf + 12
rr2     = rd_pf + 15

; Kernel-only scanline scratch during RideKern (uses shared $90..$96 + $89..$8D, 100% free in MODE_COLOR!)
rd_row   = r0
rd_g0    = r1
rd_g1    = r2
rd_c0    = t0
rd_c1    = mb
rd_bk    = mw
rd_pf1   = rd_c0
rd_pf2   = rd_c1
; ProjectLandmarks half-scan slots (6 bytes in tcol..cur — unused in MODE_COLOR!)
rd_lm_slots = tcol

; --- Shared 96x80 text buffer (for MODE_HIRES rooms: Options & Map) ---
        org ROOM_LOCAL_ZP
g_txtbuf ds 12
g_tlen   ds 1
g_tstart ds 1
HIRES_LOCAL_ZP

; --- Room 1: Options & Seed local ZP ---
        org HIRES_LOCAL_ZP
op_sel   ds 1                   ; 0=SEED, 1=DISPLAY, 2=SET OUT, 3=BACK TO TITLE
op_step  ds 1                   ; incremental draw step
op_dirty ds 1                   ; redraw flags (bit 7 = seeking START_POS)
op_tmp   ds 2
OP_END
        IF OP_END > $EF
            ECHO "Options ZP overflow:", OP_END
            ERR
        ENDIF

; --- Room 2: Full-Colour 192-Line Territory Map local ZP (uses ban_buf for Banner 1!) ---
        org COLOR_LOCAL_ZP
curx     ds 1                   ; cursor X (0..15)
cury     ds 1                   ; cursor Y (0..15)
ovl      ds 1                   ; overlay (0=TERRAIN, 1=WIRE, 2=WATER)
m_col_a  ds 1                   ; Layer A colour (Towns / Landmarks)
m_col_b  ds 1                   ; Layer B colour (Charted Terrain / Wire / Water)
m_b2_col ds 1                   ; Banner 2 colour ($1E valid Trail Ride, $2A otherwise)
m_p0_col ds 1                   ; blinking player marker colour
m_wat_pf ds 1                   ; water gauge PF1
m_stm_pf ds 1                   ; stamina gauge PF1
m_step   ds 1                   ; incremental map grid build step (0=clear, 1=sectors, 2..9=spans, 10=done)
m_sec    ds 1                   ; sector cursor (0..255) during grid build
m_flags  ds 1                   ; b0=rebuild B1/B2, b1=cursor valid target, b2=decode cursor,
                                ; b6=Trail Riding active!, b7=returning to Ride
m_tr_tmr ds 1                   ; Trail Ride step animation delay (frames between steps)
m_tr_dir ds 1                   ; pending Trail Ride step dir (0..3) + bit 7 armed
m_x0     ds 1                   ; Bresenham wire vars
m_y0     ds 1
m_x1     ds 1
m_y1     ds 1
m_dx     ds 1
m_dy     ds 1
m_sx     ds 1
m_sy     ds 1
m_err    ds 1
MP_END
        IF MP_END > $EF
            ECHO "Map ZP overflow:", MP_END
            ERR
        ENDIF

; --- Room 4: Full-Colour 192-Line Town Street local ZP (uses ban_buf for 48px banner!) ---
        org COLOR_LOCAL_ZP
st_tod   ds 1                   ; 0=Noon, 1=Sunset, 2=Night (from tick)
st_mnt   ds 1                   ; 1=mounted, 0=on foot (horse hitched)
st_hx    ds 1                   ; horse X (12..136)
st_hdir  ds 1                   ; horse REFP0 (0=R, 8=L)
st_rx    ds 1                   ; rider X (12..136)
st_rdir  ds 1                   ; rider REFP1 (0=R, 8=L)
st_anim  ds 1                   ; stride anim counter
st_mov   ds 1                   ; moving this frame
st_ndoor ds 1                   ; 0=none, 1..4=Saloon/Depot/Sheriff/Livery
st_nhrs  ds 1                   ; 1=on foot beside hitched horse
st_bmode ds 1                   ; cached banner mode (triggers rebuild when changed)
st_bdirty ds 1                  ; 1=rebuild ban_buf
st_doorx ds 1                   ; active lit doorway X
st_bcl   ds 2                   ; left COLUPF ptr (38B)
st_bcr   ds 2                   ; right COLUPF ptr (38B)
st_bbk   ds 2                   ; building COLUBK ptr (38B)
st_dptr  ds 2                   ; door glow ptr (StDoorOn38 / StBlank38)
st_lptr  ds 2                   ; Depot Morse lamp ptr (StLampOn38 / StBlank38)
st_p0g   ds 2                   ; Horse gfx ptr (20B)
st_p0c   ds 2                   ; Horse col ptr (20B)
st_p1g   ds 2                   ; Rider gfx ptr (20B)
st_p1c   ds 2                   ; Rider col ptr (20B)
ST_END
        IF ST_END > $EF
            ECHO "Street ZP overflow:", ST_END
            ERR
        ENDIF

; --- Room 5: 96x80 Warm-Parchment Town Building Interior local ZP ---
        org HIRES_LOCAL_ZP
bg_bldg  ds 1                   ; 0=Saloon, 1=Depot, 2=Sheriff, 3=Livery
bg_town  ds 1                   ; current town id (0..6)
bg_sub   ds 1                   ; 0=main menu, 1=rail destination picker
bg_sel   ds 1                   ; cursor index (0..bg_max-1)
bg_max   ds 1                   ; number of selectable menu items
bg_step  ds 1                   ; incremental half-line draw step (0..15)
bg_msg   ds 1                   ; status feedback message id (0..8)
bg_seek  ds 1                   ; non-zero while seeking LFSR after TakeRail
bg_tmp   ds 2
BG_END
        IF BG_END > $EF
            ECHO "Bldg ZP overflow:", BG_END
            ERR
        ENDIF

; --- Room 6: Full-Colour 192-Line High Noon Showdown local ZP (uses ban_buf!) ---
        org COLOR_LOCAL_ZP
sh_state     ds 1               ; 0=READY, 1=WAIT, 2=TWITCH, 3=RESULT
sh_diff      ds 1               ; 0=Drifter, 1=Gunhand, 2=Deadeye
sh_type      ds 1               ; 0=Contract, 1=Trail, 2=Bounty
sh_ret       ds 1               ; Room to return to on win
sh_rng       ds 1               ; 8-bit Galois LFSR (never 0)
sh_wait      ds 1               ; standoff wait countdown
sh_bluff_at  ds 1               ; false-twitch trigger threshold
sh_bluff_cnt ds 1               ; false-twitch pose countdown
sh_react     ds 1               ; frames elapsed since real twitch
sh_res_tmr   ds 1               ; result settle timer
sh_out       ds 1               ; 0=clean, 1=lightning, 2=shot_first, 3=too_slow
sh_sfx       ds 1               ; gunshot SFX/flash timer
sh_bulx      ds 1               ; bullet / holster glint M0 X
sh_buldir    ds 1               ; 0=none, 1=L->R, 2=R->L
sh_hb        ds 1               ; heartbeat cadence timer
sh_tumb      ds 1               ; rolling horizon tumbleweed X
sh_p0p       ds 1               ; player pose (0..4)
sh_p1p       ds 1               ; opponent pose (0..4)
sh_flash     ds 1               ; sky glare flash ($00/$0E)
sh_bcol      ds 1               ; 48px banner text colour
sh_bdirty    ds 1               ; 1=rebuild ban_buf
sh_p0g       ds 2               ; player gfx ptr
sh_p1g       ds 2               ; opponent gfx ptr
sh_p0c       ds 2               ; player col ptr
sh_p1c       ds 2               ; opponent col ptr
sh_g0        ds 1               ; kernel row scratch
sh_g1        ds 1
sh_c0        ds 1
sh_c1        ds 1
SH_END
        IF SH_END > $EF
            ECHO "Show ZP overflow:", SH_END
            ERR
        ENDIF

; --- Room 7: 96x80 Warm-Parchment People/Faction/Trail Card local ZP ---
        org HIRES_LOCAL_ZP
cd_id        ds 1               ; active card id (0..6)
cd_sel       ds 1               ; selected choice (0..cd_max-1)
cd_max       ds 1               ; number of choices (2..3)
cd_step      ds 1               ; incremental draw half-line (0..17)
cd_msg       ds 1               ; outcome message id (0..11)
cd_par       ds 1               ; extra card parameter (landmark/town id)
cd_ret       ds 1               ; room to return to
cd_done      ds 1               ; 1=resolved, press Fire to continue
CD_END
        IF CD_END > $EF
            ECHO "Card ZP overflow:", CD_END
            ERR
        ENDIF

; --- Room 8: 96x80 Illustrated Cut Scene Theater local ZP ---
        org HIRES_LOCAL_ZP
sc_id        ds 1               ; active cut scene id (0..9)
sc_ret       ds 1               ; room to return to
sc_row       ds 1               ; current art blit row (0..48)
sc_tstep     ds 1               ; text half-line step (0..8)
sc_sel       ds 1               ; WP8 choice (0=SPLICE WIRE, 1=PULL POLES)
sc_anim      ds 1               ; living detail / TIA Morse click decay
sc_cnt       ds 1               ; per-frame row blit counter
SC_END
        IF SC_END > $EF
            ECHO "Story ZP overflow:", SC_END
            ERR
        ENDIF

; --- Room 9: 96x80 80-Bit / 25-Digit Trail Log Password local ZP ---
        org HIRES_LOCAL_ZP
tl_mode      ds 1               ; 0=Save (display 25 digits), 1=Load (enter 25 digits)
tl_ret       ds 1               ; return room
tl_phase     ds 1               ; 0=encoding, 1=ready/interactive, 2=decoding, 3=seeking LFSR
tl_step      ds 1               ; 96x80 draw half-line (0..17)
tl_pos       ds 1               ; cursor digit index (0..24) in Load mode
tl_msg       ds 1               ; status message id (0=none, 1=SAVED, 2=INVALID, 3=RESTORED)
tl_di        ds 1               ; digit index for incremental encode/decode (0..24)
tl_half      ds 1               ; 0 or 1 for 2x40-bit Div10 split
tl_rem       ds 1               ; running remainder across 40-bit halves
tl_ovf       ds 1               ; overflow flag during Mul10 decode
tl_b         ds 10              ; 80-bit big-endian integer (tl_b+0=MSB .. tl_b+9=LSB)
TL_END
        IF TL_END > $EF
            ECHO "Trail ZP overflow:", TL_END
            ERR
        ENDIF

; ================================================================== ROM SLICES
        seg code

; --- Slice 0: Full-Colour 192-Line Western Title + Room Table ---
        org SL_TITLE * $800
        rorg $F000
        include "cart_rooms.inc"
        include "title_color.inc"
        ECHO "SL_TITLE free:", [$F800 - *]d, "bytes"

; --- Slice 1: 96x80 Warm-Parchment Options & Seed ---
        org SL_OPTS * $800
        rorg $F000
        include "options.inc"
        ECHO "SL_OPTS free:", [$F800 - *]d, "bytes"

; --- Slice 2: Full-Colour 192-Line Territory Map Kernel ---
        org SL_MAP * $800
        rorg $F000
        include "map_kern.inc"
        ECHO "SL_MAP free:", [$F800 - *]d, "bytes"

; --- Slice 3: Full-192-Line Horizon Ride Kernel + Aligned Sprites/Palettes ---
        org SL_RIDE * $800
        rorg $F000
        include "ride_kern.inc"
        include "ride_tables.inc"
        ECHO "SL_RIDE free:", [$F800 - *]d, "bytes"

; --- Slice 4: M1-exact Cinder Basin Engine + Generated Tables ---
        org SL_BASIN * $800
        rorg $F000
        include "basin_tables.inc"
        include "basin.inc"
        ECHO "SL_BASIN free:", [$F800 - *]d, "bytes"

; --- Slice 5: Horizon Ride Logic, Landmarks, Gauges & 48px Banner Builder ---
        org SL_RIDE_LOGIC * $800
        rorg $F000
        include "ride_logic.inc"
        ECHO "SL_RIDE_LOGIC free:", [$F800 - *]d, "bytes"
        IF * > $F800
            ECHO "SL_RIDE_LOGIC overflow!"
            ERR
        ENDIF

; --- Slice 6: 96x80 Text Builder & Shared Strings ---
        org SL_TEXT * $800
        rorg $F000
        include "text.inc"
        ECHO "SL_TEXT free:", [$F800 - *]d, "bytes"

; --- Slice 7: Colour Territory Map Logic, Trail Ride & 48px Banners ---
        org SL_MAP_LOGIC * $800
        rorg $F000
        include "map_logic.inc"
        ECHO "SL_MAP_LOGIC free:", [$F800 - *]d, "bytes"
        IF * > $F800
            ECHO "SL_MAP_LOGIC overflow!"
            ERR
        ENDIF

; --- Slice 8: Room 4 — 192-Line Colour Town Street Kernel + Facades & Sprites ---
        org SL_STREET * $800
        rorg $F000
        include "street_tables.inc"
        include "street_kern.inc"
        ECHO "SL_STREET free:", [$F800 - *]d, "bytes"
        IF * > $F800
            ECHO "SL_STREET overflow!"
            ERR
        ENDIF

; --- Slice 9: Town Street Logic, 48px Banner & M3 Town Economy ---
        org SL_STREET_LOGIC * $800
        rorg $F000
        include "street_logic.inc"
        ECHO "SL_STREET_LOGIC free:", [$F800 - *]d, "bytes"
        IF * > $F800
            ECHO "SL_STREET_LOGIC overflow!"
            ERR
        ENDIF

; --- Slice 10: Room 5 — 96x80 Warm-Parchment Building Interiors ---
        org SL_BLDG * $800
        rorg $F000
        include "bldg.inc"
        ECHO "SL_BLDG free:", [$F800 - *]d, "bytes"
        IF * > $F800
            ECHO "SL_BLDG overflow!"
            ERR
        ENDIF

; --- Slice 11: 96x80 Building Interiors Text & Menu Renderer ---
        org SL_BLDG_TXT * $800
        rorg $F000
        include "bldg_txt.inc"
        ECHO "SL_BLDG_TXT free:", [$F800 - *]d, "bytes"
        IF * > $F800
            ECHO "SL_BLDG_TXT overflow!"
            ERR
        ENDIF

; --- Slice 12: M4 Wire Circuits, Cut/Mend, Lineman Repairs & Witness Riders ---
        org SL_WIRE * $800
        rorg $F000
        include "wire.inc"
        ECHO "SL_WIRE free:", [$F800 - *]d, "bytes"
        IF * > $F800
            ECHO "SL_WIRE overflow!"
            ERR
        ENDIF

; --- Slice 13: Room 6 — 192-Line High Noon Showdown Kernel + Poses/Palettes ---
        org SL_SHOW * $800
        rorg $F000
        include "show_tables.inc"
        include "show_kern.inc"
        ECHO "SL_SHOW free:", [$F800 - *]d, "bytes"
        IF * > $F800
            ECHO "SL_SHOW overflow!"
            ERR
        ENDIF

; --- Slice 14: M5 Showdown State Machine, TIA Audio & RPG Outcomes ---
        org SL_SHOW_LOGIC * $800
        rorg $F000
        include "show_logic.inc"
        ECHO "SL_SHOW_LOGIC free:", [$F800 - *]d, "bytes"
        IF * > $F800
            ECHO "SL_SHOW_LOGIC overflow!"
            ERR
        ENDIF

; --- Slice 15: Room 7 — 96x80 People, Faction, Outlaw Camp & Trail Cards ---
        org SL_CARD * $800
        rorg $F000
        include "card.inc"
        ECHO "SL_CARD free:", [$F800 - *]d, "bytes"
        IF * > $F800
            ECHO "SL_CARD overflow!"
            ERR
        ENDIF

; --- Slice 16: M5 Card Deck Prose, Choices & 96x80 Renderer ---
        org SL_CARD_TXT * $800
        rorg $F000
        include "card_txt.inc"
        ECHO "SL_CARD_TXT free:", [$F800 - *]d, "bytes"
        IF * > $F800
            ECHO "SL_CARD_TXT overflow!"
            ERR
        ENDIF

; --- Slice 17: Room 8 — 96x80 Illustrated Cut Scene Theater & Story Spine ---
        org SL_STORY * $800
        rorg $F000
        include "story.inc"
        ECHO "SL_STORY free:", [$F800 - *]d, "bytes"
        IF * > $F800
            ECHO "SL_STORY overflow!"
            ERR
        ENDIF

; --- Slices 18..20: Bespoke 96x48 Western Cut-Scene Artworks (Scenes 0..8) ---
        org SL_ART0 * $800
        rorg $F000
        include "art0_tables.inc"
        ECHO "SL_ART0 free:", [$F800 - *]d, "bytes"
        IF * > $F800
            ECHO "SL_ART0 overflow!"
            ERR
        ENDIF

        org SL_ART1 * $800
        rorg $F000
        include "art1_tables.inc"
        ECHO "SL_ART1 free:", [$F800 - *]d, "bytes"
        IF * > $F800
            ECHO "SL_ART1 overflow!"
            ERR
        ENDIF

        org SL_ART2 * $800
        rorg $F000
        include "art2_tables.inc"
        ECHO "SL_ART2 free:", [$F800 - *]d, "bytes"
        IF * > $F800
            ECHO "SL_ART2 overflow!"
            ERR
        ENDIF

; --- Slice 21: Cut-Scene Artwork 9 (Ending B) + Story Text Deck & Ending Tally ---
        org SL_ART3 * $800
        rorg $F000
        include "art3_tables.inc"
        include "story_txt.inc"
        ECHO "SL_ART3 free:", [$F800 - *]d, "bytes"
        IF * > $F800
            ECHO "SL_ART3 overflow!"
            ERR
        ENDIF

; --- Slice 22: Room 9 — 80-Bit / 25-Digit Trail Log Save & Restore Engine ---
        org SL_TRAIL * $800
        rorg $F000
        include "trail.inc"
        ECHO "SL_TRAIL free:", [$F800 - *]d, "bytes"
        IF * > $F800
            ECHO "SL_TRAIL overflow!"
            ERR
        ENDIF

; --- Slice 23: M7 Trail Log 96x80 Renderer ---
        org SL_TRAIL_TXT * $800
        rorg $F000
        include "trail_txt.inc"
        ECHO "SL_TRAIL_TXT free:", [$F800 - *]d, "bytes"
        IF * > $F800
            ECHO "SL_TRAIL_TXT overflow!"
            ERR
        ENDIF

; --- Slice 24: M7 TIA Western Title Theme & Frontier Audio SFX ---
        org SL_AUDIO * $800
        rorg $F000
        include "audio.inc"
        ECHO "SL_AUDIO free:", [$F800 - *]d, "bytes"
        IF * > $F800
            ECHO "SL_AUDIO overflow!"
            ERR
        ENDIF

; --- Slice 25: M7 SaveKey / AtariVox 24LC256 I2C EEPROM Driver (Port 2) ---
        org SL_SAVEKEY * $800
        rorg $F000
        include "savekey.inc"
        ECHO "SL_SAVEKEY free:", [$F800 - *]d, "bytes"
        IF * > $F800
            ECHO "SL_SAVEKEY overflow!"
            ERR
        ENDIF

; --- Fixed Slice (Slice 31, $F800-$FFFF) ---
        include "ls_fixed.inc"
