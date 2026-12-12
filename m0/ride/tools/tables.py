#!/usr/bin/env python3
"""Generate ROM lookup tables, palettes, and pixel art for M0-1 (The Horizon Ride).

Writes build/tables.inc for dasm. All multi-row sprite tables are stored bottom-up
(index 0 = bottom row, highest index = top row) so the 6507 kernel counts Y down
to 0 without comparing against a constant.
"""
import sys


def bits(s):
    """Convert an 8-char ASCII art string ('.' = 0, anything else = 1) to a byte."""
    s = s.replace(" ", "")
    assert len(s) == 8, f"expected 8 pixels, got {len(s)}: {s!r}"
    v = 0
    for ch in s:
        v = (v << 1) | (0 if ch == "." else 1)
    return v


def pad_top(rows, height):
    """Pad a top-to-bottom list of 8-char strings with blank rows at the top,
    then reverse so index 0 is the bottom row (horizon / ground line)."""
    assert len(rows) <= height, f"sprite taller ({len(rows)}) than {height}"
    padded = ["........"] * (height - len(rows)) + list(rows)
    return [bits(r) for r in reversed(padded)]


def rev_rows(vals, height):
    """Pad a top-to-bottom list of colour bytes with 0 at top, then reverse bottom-up."""
    assert len(vals) <= height
    padded = [0] * (height - len(vals)) + list(vals)
    return list(reversed(padded))


def emit_bytes(out, label, data, per_line=16):
    out.append(f"{label}:")
    for i in range(0, len(data), per_line):
        chunk = ", ".join(f"${b:02X}" for b in data[i:i + per_line])
        out.append(f"        .byte {chunk}")


# ---------------------------------------------------------------------------
# 1. Sky palette: 16 time-of-day phases, each with 9 Upper Sky bands (top->bottom)
#    plus 2 Lower Sky (Horizon) colours = 11 sky colours per phase.
#    Stored as separate band tables (band 0..8 = top to bottom) or phase*16?
#    Storing 9 separate 16-byte tables (SkyB0..SkyB8) plus SkyHorizHi/Lo lets
#    the kernel read SkyB0,x directly with X = tod (0..15) in 4 cycles!
# ---------------------------------------------------------------------------
# NTSC Atari 2600 palette phases:
#   0-2: Noon / bright afternoon
#   3-4: Golden hour / late afternoon
#   5-6: Fiery Western sunset (Enduro-style crimson -> orange -> gold)
#   7:   Deep twilight afterglow
#   8-11: Starry night
#   12-13: Pre-dawn / rose dawn
#   14-15: Clear desert morning
SKY_PHASES = [
    # top(0)  1     2     3     4     5     6     7     8   horizHi horizLo
    [0x84, 0x86, 0x88, 0x98, 0x9A, 0x9C, 0x9C, 0xAC, 0xAC, 0x9C, 0xAC],  # 0  Noon (cool pale sky so white smoke & red mesa pop!)
    [0x84, 0x86, 0x88, 0x98, 0x9A, 0x9C, 0x9C, 0xAC, 0xAC, 0x9C, 0xAC],  # 1  Early afternoon
    [0x82, 0x84, 0x86, 0x96, 0x98, 0x9A, 0x9C, 0xAC, 0xAE, 0xAC, 0xAE],  # 2  Mid afternoon
    [0x82, 0x84, 0x94, 0x96, 0x9A, 0xAC, 0xAE, 0xFC, 0xFE, 0xFC, 0x2E],  # 3  Late afternoon
    [0x72, 0x82, 0x84, 0x96, 0xAA, 0xFA, 0x2C, 0x2E, 0x1E, 0x2C, 0x2E],  # 4  Golden hour
    [0x72, 0x62, 0x52, 0x44, 0x36, 0x38, 0x2A, 0x2C, 0x1E, 0x2A, 0x2C],  # 5  Sunset peak
    [0x60, 0x62, 0x52, 0x42, 0x44, 0x36, 0x38, 0x2A, 0x2C, 0x36, 0x2A],  # 6  Deep sunset
    [0x00, 0x70, 0x60, 0x52, 0x42, 0x34, 0x36, 0x28, 0x2A, 0x36, 0x28],  # 7  Twilight
    [0x00, 0x00, 0x00, 0x00, 0x80, 0x80, 0x70, 0x70, 0x72, 0x72, 0x82],  # 8  Early night
    [0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x80, 0x70, 0x72, 0x72, 0x82],  # 9  Midnight
    [0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x80, 0x70, 0x72, 0x72, 0x82],  # 10 Late night
    [0x00, 0x00, 0x70, 0x70, 0x80, 0x72, 0x62, 0x52, 0x42, 0x52, 0x34],  # 11 Pre-dawn
    [0x70, 0x62, 0x52, 0x54, 0x46, 0x38, 0x2A, 0x2C, 0x1E, 0x2C, 0x2E],  # 12 Rose dawn
    [0x80, 0x72, 0x64, 0x56, 0x48, 0x3A, 0x2C, 0x1E, 0x1E, 0x2E, 0xAC],  # 13 Sunrise
    [0x82, 0x84, 0x94, 0x96, 0x98, 0x9A, 0xAC, 0xAC, 0xAE, 0x9C, 0xAC],  # 14 Early morning
    [0x84, 0x86, 0x88, 0x98, 0x9A, 0x9C, 0x9C, 0xAC, 0xAC, 0x9C, 0xAC],  # 15 Morning
]

# Ground, distant ridge, scrub, sun/moon, and lighting tier (0=Day, 1=Sunset/Dawn, 2=Night)
# Unified Last Spur high-contrast palette:
#   Day ground    = sun-bleached alkali sand ($FA/$F8) -> dark bay horse & rider pop 4:1+!
#   Sunset ground = warm sunlit sandstone ($2A/$28) -> dark silhouettes pop 4:1+!
#   Night ground  = deep midnight indigo ($80/$70) -> moonlit rider & firelight pop 5:1+!
ENV_PHASES = [
    (0xFA, 0xF8, 0xD2, 0x42, 0x1E, 1, 0),  # 0  Noon
    (0xFA, 0xF8, 0xD2, 0x42, 0x1E, 2, 0),  # 1  Early afternoon
    (0xFA, 0xF8, 0xD2, 0x42, 0x1E, 3, 0),  # 2  Mid afternoon
    (0xF8, 0xF6, 0xD2, 0x42, 0x2E, 4, 0),  # 3  Late afternoon
    (0x2A, 0x28, 0x22, 0x50, 0x2E, 5, 1),  # 4  Golden hour
    (0x2A, 0x28, 0x22, 0x50, 0x1E, 6, 1),  # 5  Sunset peak
    (0x28, 0x26, 0x12, 0x50, 0x2E, 7, 1),  # 6  Deep sunset
    (0x36, 0x26, 0x02, 0x60, 0x00, 9, 1),  # 7  Twilight
    (0x80, 0x70, 0x00, 0x60, 0x0E, 3, 2),  # 8  Early night (moon)
    (0x80, 0x70, 0x00, 0x60, 0x0E, 1, 2),  # 9  Midnight (moon)
    (0x80, 0x70, 0x00, 0x60, 0x0E, 2, 2),  # 10 Late night
    (0x70, 0x60, 0x00, 0x50, 0x0C, 5, 2),  # 11 Pre-dawn
    (0x28, 0x26, 0x12, 0x50, 0x2E, 7, 1),  # 12 Rose dawn
    (0x2A, 0x28, 0x22, 0x50, 0x2E, 5, 1),  # 13 Sunrise
    (0xF8, 0xF6, 0xD2, 0x42, 0x2E, 3, 0),  # 14 Early morning
    (0xFA, 0xF8, 0xD2, 0x42, 0x1E, 2, 0),  # 15 Morning
]

# ---------------------------------------------------------------------------
# 2. Landmarks: 3 landmarks x 4 scales, each 16 rows tall (32 scanlines)
#    Top 10 rows (y=15..6): Upper Horizon (per-row colour!)
#    Bottom 6 rows (y=5..0): Lower Horizon over panning ridge (base colour)
# ---------------------------------------------------------------------------
# Landmark 0: RED ROCK MESA (azimuth 0 = North)
MESA_FAR = [
    "..XXXX..",
    ".XXXXXX.",
    "XXXXXXXX",
    "XXXXXXXX",
]
MESA_MID = [
    "..XXXX..",
    ".XXXXXX.",
    ".XXXXXX.",
    "XXXXXXXX",
    "XXXXXXXX",
    "XXXXXXXX",
    "XXXXXXXX",
    "XXXXXXXX",
]
MESA_NEAR = [
    "..XXXX..",
    ".XXXXXX.",
    ".XXXXXX.",
    ".XXXXXX.",
    ".XXXXXX.",
    "XXXXXXXX",
    "XXXXXXXX",
    "XXXXXXXX",
    "XXXXXXXX",
    "XXXXXXXX",
    "XXXXXXXX",
    "XXXXXXXX",
]
MESA_CLOSE = [
    ".XXXXXX.",
    ".XXXXXX.",
    ".XXXXXX.",
    ".XXXXXX.",
    ".XXXXXX.",
    "XXXXXXXX",
    "XXXXXXXX",
    "XXXXXXXX",
    "XXXXXXXX",
    "XXXXXXXX",
    "XXXXXXXX",
    "XXXXXXXX",
    "XXXXXXXX",
    "XXXXXXXX",
    "XXXXXXXX",
    "XXXXXXXX",
]

# Mesa colours (top->bottom, 16 rows): sunlit cap -> red-rock cliff -> warm terracotta base (pops over dark ridge!)
MESA_COL_DAY = [
    0x3A, 0x3A, 0x38, 0x38, 0x36, 0x36, 0x36, 0x34,
    0x34, 0x34, 0x36, 0x36, 0x36, 0x36, 0x36, 0x36,
]
MESA_COL_SUNSET = [
    0x2E, 0x2C, 0x38, 0x38, 0x36, 0x36, 0x34, 0x34,
    0x34, 0x34, 0x34, 0x34, 0x34, 0x34, 0x34, 0x34,
]
MESA_COL_NIGHT = [
    0x88, 0x86, 0x86, 0x84, 0x84, 0x74, 0x74, 0x04,
    0x04, 0x04, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02,
]

# Landmark 1: CAMP SMOKE PLUME (azimuth 85 = East-Southeast), 2 animation frames!
SMOKE_FAR_A = [
    "...X....",
    "....X...",
    "...X....",
    "...X....",
    "....X...",
    "...XX...",
    "...XX...",
    "..XXXX..",
]
SMOKE_FAR_B = [
    "....X...",
    "...X....",
    "....X...",
    "...X....",
    "...X....",
    "...XX...",
    "...XX...",
    "..XXXX..",
]
SMOKE_MID_A = [
    "...XX...",
    "....XX..",
    "...XX...",
    "..XX....",
    "...XX...",
    "....XX..",
    "...XX...",
    "...XX...",
    "...XX...",
    "..XXXX..",
    "..XXXX..",
]
SMOKE_MID_B = [
    "....XX..",
    "...XX...",
    "....XX..",
    "...XX...",
    "..XX....",
    "...XX...",
    "....XX..",
    "...XX...",
    "...XX...",
    "..XXXX..",
    "..XXXX..",
]
SMOKE_NEAR_A = [
    "..XXX...",
    "...XXX..",
    "....XXX.",
    "...XXX..",
    "..XXX...",
    "...XXX..",
    "...XX...",
    "....XX..",
    "...XX...",
    "...XX...",
    "...XX...",
    "..XXXX..",
    "..XXXX..",
    ".XXXXXX.",
]
SMOKE_NEAR_B = [
    "...XXX..",
    "....XXX.",
    "...XXX..",
    "..XXX...",
    "...XXX..",
    "..XXX...",
    "....XX..",
    "...XX...",
    "...XX...",
    "...XX...",
    "...XX...",
    "..XXXX..",
    "..XXXX..",
    ".XXXXXX.",
]
SMOKE_CLOSE_A = [
    "..XXXX..",
    "...XXXX.",
    "....XXXX",
    "...XXXX.",
    "..XXXX..",
    "...XXX..",
    "....XXX.",
    "...XXX..",
    "..XXX...",
    "...XX...",
    "...XX...",
    "...XX...",
    "..XXXX..",
    "..XXXX..",
    ".XXXXXX.",
    ".XXXXXX.",
]
SMOKE_CLOSE_B = [
    "...XXXX.",
    "....XXXX",
    "...XXXX.",
    "..XXXX..",
    "...XXXX.",
    "..XXX...",
    "...XXX..",
    "....XXX.",
    "...XXX..",
    "..XXX...",
    "...XX...",
    "...XX...",
    "..XXXX..",
    "..XXXX..",
    ".XXXXXX.",
    ".XXXXXX.",
]

# Smoke colours: crisp dark-to-light rising smoke plume above glowing campfire ember!
SMOKE_COL_DAY = [
    0x04, 0x06, 0x06, 0x04, 0x04, 0x02, 0x02, 0x02,
    0x02, 0x02, 0x36, 0x28, 0x2A, 0x38, 0x36, 0x34,
]
SMOKE_COL_SUNSET = [
    0x04, 0x04, 0x02, 0x02, 0x02, 0x02, 0x02, 0x36,
    0x38, 0x2C, 0x2E, 0x2E, 0x2C, 0x3A, 0x38, 0x36,
]
SMOKE_COL_NIGHT = [
    0x0A, 0x0A, 0x08, 0x08, 0x06, 0x06, 0x06, 0x08,
    0x08, 0x0A, 0x2C, 0x2E, 0x3A, 0x3A, 0x2C, 0x38,
]

# Landmark 2: REDWATER WATER TOWER (azimuth 171 = West-Southwest)
TOWER_FAR = [
    "...XX...",
    "..XXXX..",
    "..XXXX..",
    "..XXXX..",
    "..X..X..",
    "..X..X..",
]
TOWER_MID = [
    "...XX...",
    "..XXXX..",
    ".XXXXXX.",
    ".XXXXXX.",
    ".XXXXXXX",
    ".XXXXXX.",
    "..X..X..",
    "..XXXX..",
    "..X..X..",
    ".X....X.",
]
TOWER_NEAR = [
    "...XX...",
    "..XXXX..",
    ".XXXXXX.",
    ".XXXXXX.",
    ".XXXXXX.",
    ".XXXXXXX",
    ".XXXXXX.",
    "..X..X..",
    "..XXXX..",
    "..X..X..",
    "..XXXX..",
    "..X..X..",
    ".X....X.",
    ".X....X.",
]
TOWER_CLOSE = [
    "...XX...",
    "..XXXX..",
    ".XXXXXX.",
    ".XXXXXX.",
    ".XXXXXX.",
    ".XXXXXXX",
    ".XXXXXX.",
    "..X..X..",
    "..XXXX..",
    "..X..X..",
    "..XXXX..",
    "..X..X..",
    ".X.XX.X.",
    ".X....X.",
    ".X....X.",
    ".X....X.",
]

TOWER_COL_DAY = [
    0x0C, 0x0A, 0x26, 0xF6, 0x26, 0xF6, 0x26, 0x24,
    0x24, 0x12, 0x22, 0x22, 0x22, 0x22, 0x22, 0x22,
]
TOWER_COL_SUNSET = [
    0x2C, 0x2A, 0x34, 0x24, 0x34, 0x24, 0x32, 0x32,
    0x22, 0x12, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02,
]
TOWER_COL_NIGHT = [
    0x0A, 0x08, 0x04, 0x04, 0x04, 0x02, 0x02, 0x02,
    0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02,
]

# ---------------------------------------------------------------------------
# 3. 360-degree Seamless Distant Horizon Ridge (64 columns, heights 0..3)
#    Tier 0 = bottom 4 lines (always mostly solid rim)
#    Tier 1 = middle 4 lines (rolling hills & plateaus)
#    Tier 2 = top 4 lines (tall distant peaks / mesas)
# ---------------------------------------------------------------------------
RIDGE_HEIGHTS = [
    # 0..15 (North: broad distant mesa plateau)
    2, 2, 3, 3, 3, 3, 2, 2, 1, 1, 1, 2, 2, 1, 1, 1,
    # 16..31 (East: open prairie & gentle foothills)
    1, 1, 1, 2, 2, 2, 1, 1, 1, 1, 2, 2, 2, 1, 1, 1,
    # 32..47 (South: twin canyon buttes & notch)
    1, 2, 3, 3, 2, 1, 1, 1, 2, 3, 3, 2, 1, 1, 1, 1,
    # 48..63 (West: stepped red-rock ridge toward Redwater)
    1, 1, 2, 2, 2, 3, 3, 2, 2, 1, 1, 1, 1, 1, 2, 2,
]
assert len(RIDGE_HEIGHTS) == 64


def ridge_tier_bytes(tier):
    """Pack 64 booleans (height >= tier) into 8 bytes, MSB first."""
    out = []
    for byte_idx in range(8):
        b = 0
        for bit_idx in range(8):
            h = RIDGE_HEIGHTS[byte_idx * 8 + bit_idx]
            b = (b << 1) | (1 if h >= tier else 0)
        out.append(b)
    return out


# Bit-reverse table for 8-bit values (needed to pack PF0/PF2 LSB-first fast!)
BIT_REV = [int(f"{i:08b}"[::-1], 2) for i in range(256)]

# ---------------------------------------------------------------------------
# 4. Foreground Sprites (20 rows x 2 lines = 40 scanlines, 2x width = 16px)
#    Layer 0 (P0) + Layer 1 (P1) overlaid for multi-colour horse & rider!
#    In Camp mode: P0 = Seated Rider (left), P1 = Crackling Campfire (right).
# ---------------------------------------------------------------------------
# Horse & Rider (rear 3/4 view): 4 gallop frames
RIDER_TOP_P0 = [
    "...XX...",  # hat crown
    ".XXXXXX.",  # wide cowboy hat brim
    "...XX...",  # head/neck
    "..XXXX..",  # rider shoulders
    ".XXXXXX.",  # poncho/duster
    "..XXXX..",  # waist/saddle
    "..XXXX..",  # saddle seat
    ".XXXXXX.",  # horse back
    "XXXXXXXX",  # horse rump
    "XXXXXXXX",  # horse flanks
    ".XXXXXX.",  # upper hind legs
    ".XXXXXX.",  # thighs
]
RIDER_LEGS_P0 = [
    # Frame 0: left extended, right tucked
    [
        ".XX..XX.",
        ".XX..XX.",
        ".X....X.",
        ".X....X.",
        "X......X",
        "X.......",
        "........",
        "........",
    ],
    # Frame 1: mid-stride gathered
    [
        ".XX..XX.",
        ".XX..XX.",
        "..X..X..",
        "..X..X..",
        "..X..X..",
        "..X..X..",
        "........",
        "........",
    ],
    # Frame 2: right extended, left tucked
    [
        ".XX..XX.",
        ".XX..XX.",
        ".X....X.",
        ".X....X.",
        "X......X",
        ".......X",
        "........",
        "........",
    ],
    # Frame 3: full push-off (both legs wide)
    [
        ".XX..XX.",
        "XX....XX",
        "X......X",
        "X......X",
        "X......X",
        "........",
        "........",
        "........",
    ],
]

# Layer 1 (P1) overlay on horse & rider: sunlit hatband, bandana, saddlebag, tail & hoof dust!
RIDER_TOP_P1 = [
    "........",  # hat crown
    "..XXXX..",  # hatband accent
    "..XXXX..",  # red bandana!
    "..X..X..",  # shoulder highlight
    "........",
    "........",
    ".X....X.",  # saddlebag edges
    "........",
    "...XX...",  # tail root
    "...XX...",  # flowing tail
    "...XX...",  # flowing tail
    "....X...",  # tail tip
]
RIDER_LEGS_P1 = [
    [
        "....X...",
        "........",
        "........",
        "........",
        "........",
        ".....X..",
        "....X.X.",
        "........",
    ],
    [
        "...X....",
        "........",
        "........",
        "........",
        "........",
        "........",
        "..X..X..",
        "........",
    ],
    [
        "..X.....",
        "........",
        "........",
        "........",
        "........",
        "..X.....",
        ".X.X....",
        "........",
    ],
    [
        "...X....",
        "........",
        "........",
        "........",
        "........",
        ".X....X.",
        "X......X",
        "........",
    ],
]

# Unified high-contrast Rider & Horse costume:
#   Day/Sunset: pitch-black hat, crisp ivory poncho + slate coat, deep dark-bay horse ($22/$12/$02)
#               -> pops 4:1..6:1 against sun-bleached alkali ($FA/$F8) and sandstone ($2A/$28)!
#   Night:      silver-lit hat & ivory poncho, warm moonlit chestnut horse ($38/$28) on $80/$70 indigo!
RIDER_COL_P0_DAY = [
    0x00, 0x00, 0x26, 0x0E, 0x0E, 0x82, 0x02, 0x22,
    0x22, 0x22, 0x12, 0x12, 0x12, 0x02, 0x02, 0x02,
    0x00, 0x00, 0x00, 0x00,
]
RIDER_COL_P1_DAY = [
    0x00, 0x2A, 0x44, 0x0C, 0x00, 0x00, 0x28, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xFE,
    0xFE, 0xFC, 0xFC, 0x00,
]
RIDER_COL_P0_NIGHT = [
    0x0A, 0x0A, 0x2A, 0x0E, 0x0E, 0x8A, 0x0C, 0x38,
    0x38, 0x28, 0x28, 0x26, 0x26, 0x26, 0x0A, 0x0A,
    0x08, 0x08, 0x00, 0x00,
]
RIDER_COL_P1_NIGHT = [
    0x00, 0x1E, 0x46, 0x0E, 0x00, 0x00, 0x1E, 0x00,
    0x04, 0x04, 0x04, 0x04, 0x04, 0x00, 0x00, 0x0A,
    0x0A, 0x08, 0x08, 0x00,
]

# Camp Mode: Seated Rider (dark silhouette backlit by warm firelight -> 5:1+ contrast on $28/$2A glow!)
CAMP_RIDER_P0 = [
    "........",
    "........",
    "........",
    "........",
    "..XXX...",  # hat crown
    "XXXXXXX.",  # wide cowboy hat brim
    "..XXX...",  # face/head
    ".XXXXX..",  # shoulders/blanket
    ".XXXXX..",  # back/blanket
    ".XXXXXXX",  # outstretched arm warming by fire
    ".XXXXXX.",  # torso + knees
    ".XXXXXXX",  # knees drawn up
    ".XXXXXXX",  # seated legs
    ".XXXXXX.",  # boots/blanket hem
    "XXXXXXX.",  # boots on ground
    "........",
    "........",
    "........",
    "........",
    "........",
]
CAMP_RIDER_COL = [
    0x00, 0x00, 0x00, 0x00, 0x00, 0x02, 0x1E, 0x00,
    0x02, 0x1E, 0x02, 0x00, 0x02, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00,
]

# Camp Mode: Crackling Campfire (P1, 4 animation frames!)
CAMP_FIRE_FRAMES = [
    [
        "........",
        "........",
        "........",
        "....X...",  # spark/tip
        "...XX...",  # flame tongue
        "...XXX..",
        "..XXXX..",
        "..XXXXX.",
        ".XXXXXX.",
        ".XXXXXX.",
        ".XXXXXX.",
        "..XXXX..",  # glowing coals
        ".XXXXXX.",  # crossed firewood
        "XXXXXXXX",  # log base
        ".XX..XX.",  # log ends
        "........",
        "........",
        "........",
        "........",
        "........",
    ],
    [
        "........",
        "........",
        "...X....",
        "...XX...",
        "..XX.X..",
        "..XXXX..",
        ".XXXXX..",
        "..XXXXX.",
        ".XXXXXX.",
        ".XXXXXX.",
        ".XXXXXX.",
        "..XXXX..",
        ".XXXXXX.",
        "XXXXXXXX",
        ".XX..XX.",
        "........",
        "........",
        "........",
        "........",
        "........",
    ],
    [
        "........",
        "........",
        ".....X..",
        "....XX..",
        "...XX...",
        "..XXXX..",
        "..XXXXX.",
        ".XXXXXX.",
        ".XXXXXX.",
        ".XXXXXX.",
        ".XXXXXX.",
        "..XXXX..",
        ".XXXXXX.",
        "XXXXXXXX",
        ".XX..XX.",
        "........",
        "........",
        "........",
        "........",
        "........",
    ],
    [
        "........",
        "........",
        "........",
        "..X.X...",
        "...XX...",
        "..XXXX..",
        "..XXXX..",
        ".XXXXXX.",
        ".XXXXXX.",
        ".XXXXXX.",
        ".XXXXXX.",
        "..XXXX..",
        ".XXXXXX.",
        "XXXXXXXX",
        ".XX..XX.",
        "........",
        "........",
        "........",
        "........",
        "........",
    ],
]
CAMP_FIRE_COL = [
    0x00, 0x00, 0x1E, 0x1E, 0x1E, 0x2E, 0x2E, 0x2C,
    0x3A, 0x3A, 0x46, 0x44, 0x00, 0x02, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00,
]

# ---------------------------------------------------------------------------
# 5. Perspective Ground Scroll Table (depth -> logical z distance)
#    30 lines of Upper Ground + 20 rows (40 lines) of Foreground Ground.
#    Non-linear z[y] gives authentic 3D perspective foreshortening!
# ---------------------------------------------------------------------------
UPPER_GND_Z = [
    # y = 29 (closest to horizon) down to y = 0 (meets foreground)
    # Wait: kernel counts y down from 29 (top of ground) to 0 (bottom of upper ground)
    # Let's define top-to-bottom first, then reverse!
]
_ug_top_to_bot = [
    int(880 / (i + 3.2)) & 0xFF for i in range(30)
]
UPPER_GND_Z = list(reversed(_ug_top_to_bot))

_fg_top_to_bot = [
    int(880 / (30 + i * 2 + 3.2)) & 0xFF for i in range(20)
]
FG_GND_Z = list(reversed(_fg_top_to_bot))

# Open-range passing scrub/sagebrush PF1/PF2 patterns (indexed by depth & scroll)
# Reflected playfield in ground zone: subtle scattered tufts near the edges,
# leaving the middle clear for open riding (not a paved road!).
SCRUB_PF1 = [0x00, 0x40, 0x00, 0x00, 0x18, 0x00, 0x60, 0x00,
             0x00, 0x0C, 0x00, 0x20, 0x00, 0x06, 0x00, 0x80]
SCRUB_PF2 = [0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x01, 0x00,
             0x00, 0x00, 0x04, 0x00, 0x00, 0x00, 0x00, 0x02]

# ---------------------------------------------------------------------------
# Emit assembly include file
# ---------------------------------------------------------------------------
def main():
    out_path = sys.argv[1]
    out = [
        "; Generated by tools/tables.py — do not edit by hand.",
        "",
    ]

    # Sky band tables (9 bands x 16 phases)
    for b in range(9):
        emit_bytes(out, f"SkyB{b}", [SKY_PHASES[p][b] for p in range(16)])
    emit_bytes(out, "SkyHorizHi", [SKY_PHASES[p][9] for p in range(16)])
    emit_bytes(out, "SkyHorizLo", [SKY_PHASES[p][10] for p in range(16)])

    # Environment tables (16 phases)
    emit_bytes(out, "GndColA", [e[0] for e in ENV_PHASES])
    emit_bytes(out, "GndColB", [e[1] for e in ENV_PHASES])
    emit_bytes(out, "ScrubCol", [e[2] for e in ENV_PHASES])
    emit_bytes(out, "RidgeCol", [e[3] for e in ENV_PHASES])
    emit_bytes(out, "SunCol", [e[4] for e in ENV_PHASES])
    emit_bytes(out, "SunBand", [e[5] for e in ENV_PHASES])
    emit_bytes(out, "LightTier", [e[6] for e in ENV_PHASES])

    # Ridge 64-bit circular bitmaps (3 tiers x 8 bytes)
    emit_bytes(out, "RidgeT0", ridge_tier_bytes(1))
    emit_bytes(out, "RidgeT1", ridge_tier_bytes(2))
    emit_bytes(out, "RidgeT2", ridge_tier_bytes(3))

    # Ground perspective depth & scrub
    emit_bytes(out, "UpperGndZ", UPPER_GND_Z, per_line=15)
    emit_bytes(out, "FgGndZ", FG_GND_Z, per_line=10)
    emit_bytes(out, "ScrubPF1", SCRUB_PF1)
    emit_bytes(out, "ScrubPF2", SCRUB_PF2)

    # Landmark graphics (16 bytes each, bottom-up, padded with 0 at top)
    # Page-aligned 256-byte block so (l0_gfx),y / (l1_gfx),y never cross a page!
    out.append("")
    out.append("; ---- Landmarks (16 rows each, bottom-up, page-aligned) ----")
    out.append("        ALIGN 256")
    lm_gfx = [
        ("MesaFar", MESA_FAR), ("MesaMid", MESA_MID),
        ("MesaNear", MESA_NEAR), ("MesaClose", MESA_CLOSE),
        ("SmokeFarA", SMOKE_FAR_A), ("SmokeMidA", SMOKE_MID_A),
        ("SmokeNearA", SMOKE_NEAR_A), ("SmokeCloseA", SMOKE_CLOSE_A),
        ("SmokeFarB", SMOKE_FAR_B), ("SmokeMidB", SMOKE_MID_B),
        ("SmokeNearB", SMOKE_NEAR_B), ("SmokeCloseB", SMOKE_CLOSE_B),
        ("TowerFar", TOWER_FAR), ("TowerMid", TOWER_MID),
        ("TowerNear", TOWER_NEAR), ("TowerClose", TOWER_CLOSE),
    ]
    emit_bytes(out, "Blank16", [0] * 16)
    for name, art in lm_gfx:
        emit_bytes(out, name, pad_top(art, 16))

    # Landmark colour tables (16 bytes each, bottom-up)
    lm_cols = [
        ("MesaColDay", MESA_COL_DAY), ("MesaColSun", MESA_COL_SUNSET), ("MesaColNgt", MESA_COL_NIGHT),
        ("SmokeColDay", SMOKE_COL_DAY), ("SmokeColSun", SMOKE_COL_SUNSET), ("SmokeColNgt", SMOKE_COL_NIGHT),
        ("TowerColDay", TOWER_COL_DAY), ("TowerColSun", TOWER_COL_SUNSET), ("TowerColNgt", TOWER_COL_NIGHT),
    ]
    for name, cols in lm_cols:
        emit_bytes(out, name, rev_rows(cols, 16))

    # Pointer tables for Landmarks:
    # Indexed by (lm_id * 4 + scale), with smoke frame B at offset +12 (slots 12..15)
    gfx_names = [
        "MesaFar", "MesaMid", "MesaNear", "MesaClose",
        "SmokeFarA", "SmokeMidA", "SmokeNearA", "SmokeCloseA",
        "TowerFar", "TowerMid", "TowerNear", "TowerClose",
        "SmokeFarB", "SmokeMidB", "SmokeNearB", "SmokeCloseB",
    ]
    out.append("LmGfxLo:")
    out.append("        .byte " + ", ".join(f"<{n}" for n in gfx_names))
    out.append("LmGfxHi:")
    out.append("        .byte " + ", ".join(f">{n}" for n in gfx_names))

    # Colour pointer table indexed by (lm_id * 3 + light_tier)
    col_names = [
        "MesaColDay", "MesaColSun", "MesaColNgt",
        "SmokeColDay", "SmokeColSun", "SmokeColNgt",
        "TowerColDay", "TowerColSun", "TowerColNgt",
    ]
    out.append("LmColLo:")
    out.append("        .byte " + ", ".join(f"<{n}" for n in col_names))
    out.append("LmColHi:")
    out.append("        .byte " + ", ".join(f">{n}" for n in col_names))

    # Landmark base colours (for bottom 6 rows over panning ridge, indexed by lm_id*3 + light_tier)
    base_cols = [
        MESA_COL_DAY[-1], MESA_COL_SUNSET[-1], MESA_COL_NIGHT[-1],
        SMOKE_COL_DAY[-2], SMOKE_COL_SUNSET[-2], SMOKE_COL_NIGHT[-2],
        TOWER_COL_DAY[-1], TOWER_COL_SUNSET[-1], TOWER_COL_NIGHT[-1],
    ]
    emit_bytes(out, "LmBaseCol", base_cols)

    # NUSIZ per scale (0=Far 1x, 1=Mid 2x, 2=Near, 3=Close)
    # Mesa grows to 4x; Smoke & Water Tower stay tall & crisp (max 2x/4x)
    emit_bytes(out, "LmNusizMesa",  [0x00, 0x05, 0x07, 0x07])
    emit_bytes(out, "LmNusizSmoke", [0x00, 0x00, 0x05, 0x05])
    emit_bytes(out, "LmNusizTower", [0x00, 0x00, 0x05, 0x05])
    emit_bytes(out, "LmHalfW",      [4, 8, 16, 16])

    # Landmark azimuths (around 256-unit circle, spaced ~85 apart -> max 2 in FOV!)
    emit_bytes(out, "LmAz", [0, 85, 171])

    # Foreground sprites (20 rows each, bottom-up)
    out.append("")
    out.append("; ---- Foreground: Horse & Rider (4 frames x 2 layers) + Camp ----")
    for f in range(4):
        emit_bytes(out, f"RiderP0F{f}", pad_top(RIDER_TOP_P0 + RIDER_LEGS_P0[f], 20), per_line=10)
        emit_bytes(out, f"RiderP1F{f}", pad_top(RIDER_TOP_P1 + RIDER_LEGS_P1[f], 20), per_line=10)
    emit_bytes(out, "RiderCol0Day", rev_rows(RIDER_COL_P0_DAY, 20), per_line=10)
    emit_bytes(out, "RiderCol1Day", rev_rows(RIDER_COL_P1_DAY, 20), per_line=10)
    emit_bytes(out, "RiderCol0Ngt", rev_rows(RIDER_COL_P0_NIGHT, 20), per_line=10)
    emit_bytes(out, "RiderCol1Ngt", rev_rows(RIDER_COL_P1_NIGHT, 20), per_line=10)

    emit_bytes(out, "CampRiderP0", pad_top(CAMP_RIDER_P0, 20), per_line=10)
    emit_bytes(out, "CampRiderCol", rev_rows(CAMP_RIDER_COL, 20), per_line=10)
    for f in range(4):
        emit_bytes(out, f"CampFireF{f}", pad_top(CAMP_FIRE_FRAMES[f], 20), per_line=10)
    emit_bytes(out, "CampFireCol", rev_rows(CAMP_FIRE_COL, 20), per_line=10)

    out.append("Rider0Lo: .byte <RiderP0F0, <RiderP0F1, <RiderP0F2, <RiderP0F3")
    out.append("Rider0Hi: .byte >RiderP0F0, >RiderP0F1, >RiderP0F2, >RiderP0F3")
    out.append("Rider1Lo: .byte <RiderP1F0, <RiderP1F1, <RiderP1F2, <RiderP1F3")
    out.append("Rider1Hi: .byte >RiderP1F0, >RiderP1F1, >RiderP1F2, >RiderP1F3")
    out.append("FireLo:   .byte <CampFireF0, <CampFireF1, <CampFireF2, <CampFireF3")
    out.append("FireHi:   .byte >CampFireF0, >CampFireF1, >CampFireF2, >CampFireF3")

    # Night sky constellation bits (PF1, PF2 on 9 sky bands, reflected -> subtle crisp stars)
    # Wait: kept small & sparse so stars twinkle naturally alongside M0/M1!
    emit_bytes(out, "NightStarPF1", [0x00, 0x20, 0x00, 0x04, 0x00, 0x40, 0x00, 0x00, 0x00])
    emit_bytes(out, "NightStarPF2", [0x00, 0x00, 0x10, 0x00, 0x02, 0x00, 0x08, 0x00, 0x00])

    # 16-byte nibble-reverse table (replaces 256-byte BitRev to save ROM!)
    emit_bytes(out, "NibRev", [int(f"{i:04b}"[::-1], 2) for i in range(16)])

    with open(out_path, "w") as fp:
        fp.write("\n".join(out) + "\n")
    print(f"wrote {out_path}")


if __name__ == "__main__":
    main()
