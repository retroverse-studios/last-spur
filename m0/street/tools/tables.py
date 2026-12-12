#!/usr/bin/env python3
"""Generate ROM lookup tables, town facades, sprites, and 48px banners for M0-2
(Redwater Main Street).

Writes build/tables.inc for dasm. All vertical strips are stored bottom-up
(index 0 = bottom row) so the 6507 kernel counts Y down to 0 cleanly.
"""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "..", "..", "kit", "tools"))
import make_font  # noqa: E402


def bits8(s):
    s = s.replace(" ", "")
    assert len(s) == 8, f"expected 8 pixels, got {len(s)}: {s!r}"
    v = 0
    for ch in s:
        v = (v << 1) | (0 if ch == "." else 1)
    return v


def pack_pf40(line):
    """Pack a 40-char ASCII row ('.' = 0, else 1) into 6 non-reflected TIA PF bytes:
    (PF0_L, PF1_L, PF2_L, PF0_R, PF1_R, PF2_R)."""
    assert len(line) == 40, f"expected 40 chars, got {len(line)}: {line!r}"
    b = [0 if ch == "." else 1 for ch in line]

    def pf0(sl):  # 4 cols -> bits 4..7 LSB-first
        return (sl[0] << 4) | (sl[1] << 5) | (sl[2] << 6) | (sl[3] << 7)

    def pf1(sl):  # 8 cols -> bits 7..0 MSB-first
        v = 0
        for bit in sl:
            v = (v << 1) | bit
        return v

    def pf2(sl):  # 8 cols -> bits 0..7 LSB-first
        v = 0
        for i, bit in enumerate(sl):
            v |= (bit << i)
        return v

    return (
        pf0(b[0:4]), pf1(b[4:12]), pf2(b[12:20]),
        pf0(b[20:24]), pf1(b[24:32]), pf2(b[32:40]),
    )


def emit_bytes(out, label, data, per_line=16):
    out.append(f"{label}:")
    for i in range(0, len(data), per_line):
        chunk = ", ".join(f"${b:02X}" for b in data[i:i + per_line])
        out.append(f"        .byte {chunk}")


# ---------------------------------------------------------------------------
# 1. Sky Palettes (3 times of day via SELECT: 0=Noon, 1=Sunset, 2=Night)
#    5 upper sky bands (8 lines each = 40 lines) + 4 lines of horizon sky/wire
# ---------------------------------------------------------------------------
SKY_TOD = [
    # Noon (bright frontier blue -> pale sky cyan seamlessly matching building top sky!)
    [0x84, 0x86, 0x96, 0x98, 0x9A, 0xAC],
    # Sunset (indigo -> plum -> crimson -> burnt orange -> sunset glow)
    [0x72, 0x52, 0x44, 0x46, 0x36, 0x36],
    # Night (black -> deep midnight -> indigo)
    [0x00, 0x00, 0x80, 0x80, 0x80, 0x80],
]

# Street & Boardwalk palette per time-of-day (0=Noon, 1=Sunset, 2=Night)
# Unified Last Spur high-contrast palette:
#   Noon street   = pale alkali dust ($FA/$F8) -> dark bay horse & indigo/ivory rider pop 4:1+!
#   Sunset street = warm sandstone ($2A/$28)   -> dark silhouettes pop 4:1+!
#   Night street  = deep indigo ($80/$70)      -> moonlit chestnut & ivory rider pop 5:1+!
# (boardwalk_hi, boardwalk_lo, rail_pf, street_a, street_b, street_edge, wire_col, pole_col)
STREET_TOD = [
    (0x26, 0x22, 0x02, 0xFA, 0xF8, 0xE6, 0x02, 0x12),  # Noon
    (0x24, 0x12, 0x00, 0x2A, 0x28, 0x24, 0x00, 0x02),  # Sunset
    (0x22, 0x10, 0x00, 0x80, 0x70, 0x00, 0x06, 0x04),  # Night
]

# ---------------------------------------------------------------------------
# 2. Redwater Main Street: 38 rows x 40 playfield columns (top -> bottom)
#    Left  half (cols 0..19):  Saloon (0..9) + Telegraph Depot (10..19)
#    Right half (cols 20..39): Sheriff's Office (20..29) + Livery (30..39)
#
#    Row bands (top-to-bottom indices 0..37):
#      0..12  : Rooflines & stepped false-fronts against open sky (COLUBK = sky)
#      13..15 : Upper cornice / signboards
#      16..22 : Second story with windows (COLUBK = window glass / night glow!)
#      23..25 : Timber porch awning spanning storefronts
#      26..37 : Ground floor storefronts with 4 open doorways (cols 4-5, 14-15, 24-25, 34-35)
# ---------------------------------------------------------------------------
BUILDINGS_40 = [
    # 0123456789 0123456789 0123456789 0123456789
    # --- SALOON --- DEPOT ---- SHERIFF --- LIVERY ---
    "..######................................",  # 0  Saloon high false-front crest
    "..######................................",  # 1
    ".########..........#....................",  # 2  Saloon step + Depot telegraph mast
    ".########..........#....................",  # 3
    "##########....##...#....................",  # 4  Depot peaked gable tip
    "##########...####..#..............####..",  # 5  Livery gambrel ridge
    "##########..######.#.............######.",  # 6
    "##########.#########.########...########",  # 7  Sheriff flat false-front top
    "####################.########..#########",  # 8
    "####################.######### #########".replace(" ", "."),  # 9
    "####################.###################",  # 10 Full rooflines join
    "####################.###################",  # 11
    "####################.###################",  # 12
    # --- Upper cornice / fascia (rows 13..15) ---
    "########################################",  # 13 Continuous frontier trim
    "##########.#########.#########.#########",  # 14 Building dividers
    "##########.#########.#########.#########",  # 15
    # --- Second story & windows (rows 16..22: '.' = windows ONLY, adjoining storefronts!) ---
    "##..##..#####.....#####.#.#.#####..#####",  # 16 Saloon 2 win, Depot bay, Sheriff bars, Livery loft
    "##..##..#####.....#####.#.#.#####..#####",  # 17
    "##..##..#####.....#####.#.#.#####..#####",  # 18
    "##..##..#####.....#####.#.#.#####..#####",  # 19
    "##..##..#####.....#####.#.#.#####..#####",  # 20
    "########################################",  # 21 Window sills
    "########################################",  # 22
    # --- Porch Awning / Overhang (rows 23..25) ---
    "########################################",  # 23 Awning top highlight
    "########################################",  # 24 Awning roof
    "########################################",  # 25 Awning shadow rim
    # --- Ground Floor Storefronts & 4 Open Doorways (rows 26..37) ---
    # Doors at cols 4-5 (Saloon), 14-15 (Depot), 24-25 (Sheriff), 34-35 (Livery)
    "##########.#########.#########.#########",  # 26 Transom / lintel
    "####..####.####..###.####..###.####..###",  # 27 Door tops!
    "####..####.####..###.####..###.####..###",  # 28
    "#.##..##.#.#.##..#.#.#.##..#.#.####..###",  # 29 Storefront windows beside doors
    "#.##..##.#.#.##..#.#.#.##..#.#.####..###",  # 30
    "#.##..##.#.#.##..#.#.#.##..#.#.####..###",  # 31
    "#.##..##.#.#.##..#.#.#.##..#.#.####..###",  # 32
    "####..####.####..###.####..###.####..###",  # 33 Lower wainscot + doors
    "####..####.####..###.####..###.####..###",  # 34
    "####..####.####..###.####..###.####..###",  # 35
    "####..####.####..###.####..###.####..###",  # 36
    "####..####.####..###.####..###.####..###",  # 37 Door threshold (meets boardwalk)
]
assert len(BUILDINGS_40) == 38

# Verify exact door positions!
# Cols 4-5 -> X=16..23; Cols 14-15 -> X=56..63; Cols 24-25 -> X=96..103; Cols 34-35 -> X=136..143
DOOR_X = [16, 56, 96, 136]

# Per-row Building Colours for Left Half (Saloon + Depot), Right Half (Sheriff + Livery),
# and Background (Sky behind roofs, Window glow on upper story, Dark interior behind doors)
# Three palettes: Day (0), Sunset (1), Night (2)
def make_bld_palettes():
    pal = {}
    # Day:
    # Left half = rich dark redwood Saloon & Depot ($34/$24)
    # Right half = bright sun-bleached adobe/sandstone Sheriff & Livery ($EA/$E8)
    col_l_day = (
        [0x26]*3 + [0x34]*5 + [0x34]*5 + [0x12]*1 + [0x24]*2 +
        [0x34]*5 + [0x24]*2 + [0x12, 0x02, 0x00] +
        [0x26]*2 + [0x34]*4 + [0x24]*6
    )
    col_r_day = (
        [0xEA]*3 + [0xE8]*5 + [0xEA]*5 + [0x12]*1 + [0xE8]*2 +
        [0xEA]*5 + [0xE8]*2 + [0x12, 0x02, 0x00] +
        [0xEA]*2 + [0xE8]*4 + [0x26]*6
    )
    bk_day = (
        [0xAC]*4 + [0xAE]*4 + [0xFE]*5 + [0x12]*3 +
        [0x82]*5 + [0x12]*2 + [0x10]*3 +
        [0x00]*12
    )

    # Sunset:
    col_l_sun = (
        [0x36]*3 + [0x34]*5 + [0x44]*5 + [0x20]*1 + [0x34]*2 +
        [0x44]*5 + [0x34]*2 + [0x12, 0x10, 0x00] +
        [0x34]*2 + [0x32]*4 + [0x22]*6
    )
    col_r_sun = (
        [0x28]*3 + [0x26]*5 + [0x36]*5 + [0x20]*1 + [0x26]*2 +
        [0x36]*5 + [0x26]*2 + [0x12, 0x10, 0x00] +
        [0x26]*2 + [0x24]*4 + [0x12]*6
    )
    bk_sun = (
        [0x36]*4 + [0x2A]*4 + [0x1E]*5 + [0x10]*3 +
        [0x2C]*5 + [0x10]*2 + [0x00]*3 +
        [0x00]*12
    )

    # Night: dark silhouettes with warm amber lantern-lit upper windows!
    col_l_ngt = (
        [0x72]*3 + [0x70]*5 + [0x02]*5 + [0x02]*1 + [0x04]*2 +
        [0x04]*5 + [0x04]*2 + [0x02, 0x02, 0x00] +
        [0x04]*2 + [0x04]*4 + [0x02]*6
    )
    col_r_ngt = (
        [0x82]*3 + [0x80]*5 + [0x04]*5 + [0x02]*1 + [0x04]*2 +
        [0x04]*5 + [0x04]*2 + [0x02, 0x02, 0x00] +
        [0x04]*2 + [0x04]*4 + [0x02]*6
    )
    bk_ngt = (
        [0x80]*4 + [0x70]*4 + [0x72]*5 + [0x00]*3 +
        [0x2C]*5 + [0x00]*2 + [0x00]*3 +
        [0x00]*12
    )

    for name, arr in [
        ("BldColLDay", col_l_day), ("BldColRDay", col_r_day), ("BldBkDay", bk_day),
        ("BldColLSun", col_l_sun), ("BldColRSun", col_r_sun), ("BldBkSun", bk_sun),
        ("BldColLNgt", col_l_ngt), ("BldColRNgt", col_r_ngt), ("BldBkNgt", bk_ngt),
    ]:
        assert len(arr) == 38, f"{name} len {len(arr)}"
        pal[name] = list(reversed(arr))
    return pal


# ---------------------------------------------------------------------------
# 3. Street Sprites: Side-view Horse (P0) & Rider (P1), 20 rows (40 lines)
#    All sprites drawn facing RIGHT; REFP0/REFP1 flips cleanly to face LEFT!
# ---------------------------------------------------------------------------
# Side-view Horse (20 rows, 2x width = 16px wide on screen!)
# Top 6 rows blank so Mounted Rider's head/hat sits cleanly in the saddle!
HORSE_BODY = [
    "........",  # 0
    "........",  # 1
    "........",  # 2
    "........",  # 3
    "........",  # 4
    "......X.",  # 5  ears
    ".....XXX",  # 6  head & muzzle
    ".....XX.",  # 7  neck
    "....XXX.",  # 8  neck & mane
    ".XXXXXX.",  # 9  back / saddle line
    "XXXXXXX.",  # 10 barrel & chest
    "XXXXXXX.",  # 11 barrel & tail
    "X.XXXXX.",  # 12 belly & tail tip
    "X.XX.XX.",  # 13 upper legs
]
HORSE_LEGS_IDLE = [
    "..X...X.",  # 14
    "..X...X.",  # 15
    "..X...X.",  # 16
    "..X...X.",  # 17
    "..X...X.",  # 18
    "........",  # 19
]
HORSE_LEGS_GRAZE = [
    # Hitched horse gentle tail-swish / hoof-shift frame 2
    "..X...X.",
    "..X...X.",
    "..X...X.",
    "..X..X..",
    "..X..X..",
    "........",
]
HORSE_LEGS_TROT = [
    [  # Trot 0: legs extended apart
        ".XX...XX",
        ".X.....X",
        "X......X",
        "X......X",
        "X.......",
        "........",
    ],
    [  # Trot 1: mid-stride gathered
        "..XX.XX.",
        "..X...X.",
        "...X.X..",
        "...X.X..",
        "...X.X..",
        "........",
    ],
    [  # Trot 2: opposite extension
        ".XX..XX.",
        "..X...X.",
        ".X.....X",
        ".X.....X",
        ".......X",
        "........",
    ],
    [  # Trot 3: push-off
        "..XX.XX.",
        ".X....X.",
        ".X....X.",
        "..X..X..",
        "..X..X..",
        "........",
    ],
]

# Unified high-contrast Horse & Rider:
#   Day/Sunset: deep dark-bay horse ($22/$12/$02) on pale sand ($FA) / sandstone ($2A)
#   Night:      moonlit warm chestnut horse ($38/$28) on deep indigo ($80)
HORSE_COL_DAY = [
    0x00, 0x00, 0x00, 0x00, 0x00, 0x02, 0x22, 0x22,
    0x12, 0x00, 0x22, 0x22, 0x12, 0x12, 0x12, 0x02,
    0x02, 0x02, 0x00, 0x00,
]
HORSE_COL_NGT = [
    0x00, 0x00, 0x00, 0x00, 0x00, 0x0A, 0x38, 0x38,
    0x28, 0x0C, 0x38, 0x36, 0x28, 0x28, 0x26, 0x26,
    0x0A, 0x08, 0x06, 0x00,
]

# Mounted Rider (P1, overlaid right on top of Horse at same X!)
RIDER_MOUNTED = [
    "...XX...",  # 0  cowboy hat crown
    "..XXXXX.",  # 1  wide hat brim
    "...XX...",  # 2  face
    "...XXX..",  # 3  bandana / neck
    "..XXXX..",  # 4  poncho shoulders
    "..XXXX..",  # 5  torso / coat
    "..XXXX..",  # 6  torso
    "...XXX..",  # 7  waist & reins hand
    "...XXX..",  # 8  seated hips in saddle
    "...XX...",  # 9  upper leg over saddle
    "...XX...",  # 10 leg
    "...XX...",  # 11 boot in stirrup
    "....XX..",  # 12 spur/boot
    "........",  # 13
    "........",  # 14
    "........",  # 15
    "........",  # 16
    "........",  # 17
    "........",  # 18
    "........",  # 19
]
RIDER_MOUNTED_COL_DAY = [
    0x00, 0x00, 0x26, 0x44, 0x0E, 0x0E, 0x82, 0x82,
    0x82, 0x82, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00,
]
RIDER_MOUNTED_COL_NGT = [
    0x0A, 0x0A, 0x2C, 0x46, 0x0E, 0x0E, 0x8A, 0x8A,
    0x8A, 0x88, 0x88, 0x0C, 0x0C, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00,
]

# On-foot Walking Rider (P1, standing on the street / boardwalk, 4 frames!)
WALK_TOP = [
    "........",  # 0
    "........",  # 1
    "........",  # 2
    "........",  # 3
    "...XX...",  # 4  hat crown
    ".XXXXXX.",  # 5  cowboy hat brim
    "...XX...",  # 6  head
    "..XXXX..",  # 7  red bandana
    "..XXXX..",  # 8  poncho/coat
    "..XXXX..",  # 9  coat + gunbelt
    "..XXXX..",  # 10 duster hem
    "..XXXX..",  # 11 hips
]
WALK_LEGS = [
    [  # Frame 0: standing still
        "...XX...",
        "...XX...",
        "...XX...",
        "...XX...",
        "...XX...",
        "...XXX..",
        "........",
        "........",
    ],
    [  # Frame 1: step left/right stride A
        "..XXXX..",
        "..X..X..",
        ".X....X.",
        ".X....X.",
        ".X....XX",
        "........",
        "........",
        "........",
    ],
    [  # Frame 2: passing stride
        "...XX...",
        "...XX...",
        "..XXX...",
        "..X.X...",
        "..X..X..",
        "........",
        "........",
        "........",
    ],
    [  # Frame 3: stride B
        "..XXXX..",
        "..X..X..",
        ".X...X..",
        "X.....X.",
        "XX....X.",
        "........",
        "........",
        "........",
    ],
]
WALK_COL_DAY = [
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x26, 0x44,
    0x0E, 0x0E, 0x82, 0x02, 0x82, 0x82, 0x80, 0x80,
    0x00, 0x00, 0x00, 0x00,
]
WALK_COL_NGT = [
    0x00, 0x00, 0x00, 0x00, 0x0A, 0x0A, 0x2C, 0x46,
    0x0E, 0x0E, 0x8A, 0x0C, 0x8A, 0x8A, 0x88, 0x88,
    0x0C, 0x0C, 0x00, 0x00,
]

# ---------------------------------------------------------------------------
# 4. 48-pixel 12-column Status Banners (using atari-lab-kit's 3x5 font!)
#    Each banner is 12 chars = 6 bytes per row x 5 rows = 30 bytes.
#    Stored column-major (Col0[0..4], Col1[0..4], ..., Col5[0..4]) bottom-up
#    so the 48-dot kernel reads (txt_c0),y .. (txt_c5),y for y = 4..0!
# ---------------------------------------------------------------------------
BANNERS = [
    ("TxtStreet",   "REDWATER ST "),  # 0: riding/walking open street
    ("TxtSaloon",   "SALOON  UP  "),  # 1: standing at Saloon door
    ("TxtDepot",    "DEPOT   UP  "),  # 2: standing at Telegraph Depot door
    ("TxtSheriff",  "SHERIFF UP  "),  # 3: standing at Sheriff door
    ("TxtLivery",   "LIVERY  UP  "),  # 4: standing at Livery door
    ("TxtInSaloon", "IN SALOON   "),  # 5: stepped inside Saloon
    ("TxtInDepot",  "IN DEPOT    "),  # 6: stepped inside Telegraph Depot
    ("TxtInSher",   "IN SHERIFF  "),  # 7: stepped inside Sheriff
    ("TxtInLivery", "IN LIVERY   "),  # 8: stepped inside Livery
    ("TxtMount",    "FIRE: MOUNT "),  # 9: standing beside hitched horse
    ("TxtHitch",    "FIRE: HITCH "),  # 10: mounted in front of a door
]


def render_banner_cols(text):
    """Render 12-char string into 6 lists of 5 bytes (bottom-up: row 0 = bottom)."""
    assert len(text) == 12, f"banner must be 12 chars: {text!r}"
    cols = [[] for _ in range(6)]
    for row in range(4, -1, -1):  # bottom-up: row 4 (bottom) -> 0 (top)
        for pair in range(6):
            c_left = text[pair * 2]
            c_right = text[pair * 2 + 1]
            gl = make_font.G[c_left][row]
            gr = make_font.G[c_right][row]
            b = 0
            for ch in gl:
                b = (b << 1) | (1 if ch == "#" else 0)
            b <<= 1  # 1-dot gap
            for ch in gr:
                b = (b << 1) | (1 if ch == "#" else 0)
            b <<= 1  # 1-dot gap
            cols[pair].append(b)
    return cols


# Morse pulse pattern for the Redwater Telegraph Depot window lamp (64 frames):
# Subtle "ghost dispatch" tap-tap rhythm!
MORSE_BITS = [
    1,1,0,1,1,0,1,1,0,0,0,0,1,1,1,1,0,0,1,1,0,0,0,0,
    0,0,0,0,1,1,0,1,1,1,1,0,1,1,0,0,0,0,0,0,0,0,0,0,
    1,1,1,1,0,1,1,0,1,1,0,0,0,0,0,0,
]


def main():
    out_path = sys.argv[1]
    out = [
        "; Generated by tools/tables.py — do not edit by hand.",
        "",
    ]

    # Sky & street palettes
    for b in range(6):
        emit_bytes(out, f"SkyBand{b}", [SKY_TOD[t][b] for t in range(3)])
    names_st = ["BwColHi", "BwColLo", "RailCol", "StColA", "StColB", "StEdgeCol", "WireCol", "PoleCol"]
    for idx, nm in enumerate(names_st):
        emit_bytes(out, nm, [STREET_TOD[t][idx] for t in range(3)])
    emit_bytes(out, "DoorX", DOOR_X)

    # 38-row asymmetrical 40-col building playfield (bottom-up: y=37 top -> y=0 bottom)
    packed = [pack_pf40(r) for r in reversed(BUILDINGS_40)]
    for i, nm in enumerate(["BldL0", "BldL1", "BldL2", "BldR0", "BldR1", "BldR2"]):
        emit_bytes(out, nm, [p[i] for p in packed], per_line=19)

    # 128-byte aligned building colour palettes (each 3*38 = 114 bytes <= 128,
    # so NO (bld_cl/cr/bk),y table EVER crosses a 256-byte page boundary!)
    pal = make_bld_palettes()
    for group in [
        ("BldColLDay", "BldColRDay", "BldBkDay"),
        ("BldColLSun", "BldColRSun", "BldBkSun"),
        ("BldColLNgt", "BldColRNgt", "BldBkNgt"),
    ]:
        out.append("        ALIGN 128")
        for nm in group:
            emit_bytes(out, nm, pal[nm], per_line=19)

    # Door glow mask (rows 10..0 bottom-up = $FF) & subtle Depot Morse lamp (2 rows x 2px = $18)
    # 3*38 = 114 bytes <= 128 -> aligned so (door_ptr),y and (lamp_ptr),y never cross a page!
    out.append("        ALIGN 128")
    emit_bytes(out, "Blank38",  [0x00] * 38, per_line=19)
    emit_bytes(out, "DoorOn38", [0xFF] * 11 + [0x00] * 27, per_line=19)
    emit_bytes(out, "LampOn38", [0x00] * 18 + [0x18] * 2 + [0x00] * 18, per_line=19)

    out.append("BldColLLo: .byte <BldColLDay, <BldColLSun, <BldColLNgt")
    out.append("BldColLHi: .byte >BldColLDay, >BldColLSun, >BldColLNgt")
    out.append("BldColRLo: .byte <BldColRDay, <BldColRSun, <BldColRNgt")
    out.append("BldColRHi: .byte >BldColRDay, >BldColRSun, >BldColRNgt")
    out.append("BldBkLo:   .byte <BldBkDay,   <BldBkSun,   <BldBkNgt")
    out.append("BldBkHi:   .byte >BldBkDay,   >BldBkSun,   >BldBkNgt")

    # Morse depot lamp table (64 entries: $1E lit, $00 off)
    emit_bytes(out, "MorseLamp", [0x1E if m else 0x00 for m in MORSE_BITS])

    # Sprites (20 rows bottom-up)
    out.append("")
    out.append("; ---- Sprites (20 rows each, bottom-up) ----")
    emit_bytes(out, "Blank20", [0] * 20, per_line=10)
    emit_bytes(out, "HorseIdle0", [bits8(r) for r in reversed(HORSE_BODY + HORSE_LEGS_IDLE)], per_line=10)
    emit_bytes(out, "HorseIdle1", [bits8(r) for r in reversed(HORSE_BODY + HORSE_LEGS_GRAZE)], per_line=10)
    for i in range(4):
        emit_bytes(out, f"HorseTrot{i}", [bits8(r) for r in reversed(HORSE_BODY + HORSE_LEGS_TROT[i])], per_line=10)
    emit_bytes(out, "HorseColDay", list(reversed(HORSE_COL_DAY)), per_line=10)
    emit_bytes(out, "HorseColNgt", list(reversed(HORSE_COL_NGT)), per_line=10)

    emit_bytes(out, "RiderMnt", [bits8(r) for r in reversed(RIDER_MOUNTED)], per_line=10)
    emit_bytes(out, "RiderMntColDay", list(reversed(RIDER_MOUNTED_COL_DAY)), per_line=10)
    emit_bytes(out, "RiderMntColNgt", list(reversed(RIDER_MOUNTED_COL_NGT)), per_line=10)

    for i in range(4):
        emit_bytes(out, f"WalkF{i}", [bits8(r) for r in reversed(WALK_TOP + WALK_LEGS[i])], per_line=10)
    emit_bytes(out, "WalkColDay", list(reversed(WALK_COL_DAY)), per_line=10)
    emit_bytes(out, "WalkColNgt", list(reversed(WALK_COL_NGT)), per_line=10)

    out.append("TrotLo: .byte <HorseTrot0, <HorseTrot1, <HorseTrot2, <HorseTrot3")
    out.append("TrotHi: .byte >HorseTrot0, >HorseTrot1, >HorseTrot2, >HorseTrot3")
    out.append("WalkLo: .byte <WalkF0, <WalkF1, <WalkF2, <WalkF3")
    out.append("WalkHi: .byte >WalkF0, >WalkF1, >WalkF2, >WalkF3")

    # 48-pixel Banners (11 labels x 6 cols x 5 bytes = 330 bytes!)
    # Store 6 contiguous column blocks (BanC0..BanC5), each 11*5 = 55 bytes,
    # so indexing by (banner_id * 5 + row) uses ONE index register with ZERO pointers!!
    out.append("")
    out.append("; ---- 48-pixel 12-column Status Banners (atari-lab-kit 3x5 font, page-safe) ----")
    all_cols = [[] for _ in range(6)]
    for _, text in BANNERS:
        cols = render_banner_cols(text)
        for c in range(6):
            all_cols[c].extend(cols[c])
    out.append("        ALIGN 256")
    for c in range(4):
        emit_bytes(out, f"BanC{c}", all_cols[c], per_line=15)
    out.append("        ALIGN 128")
    for c in range(4, 6):
        emit_bytes(out, f"BanC{c}", all_cols[c], per_line=15)

    with open(out_path, "w") as fp:
        fp.write("\n".join(out) + "\n")
    print(f"wrote {out_path}")


if __name__ == "__main__":
    main()
