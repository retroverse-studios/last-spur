#!/usr/bin/env python3
"""Generate ROM tables, 30-row gunslinger poses, canyon horizon, and 48px banners
for M0-3 (High Noon Showdown).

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


def emit_bytes(out, label, data, per_line=16):
    out.append(f"{label}:")
    for i in range(0, len(data), per_line):
        chunk = ", ".join(f"${b:02X}" for b in data[i:i + per_line])
        out.append(f"        .byte {chunk}")


# ---------------------------------------------------------------------------
# 1. Three Opponent / Setting Presets cycled by SELECT:
#    0: DRIFTER  (High Noon glare, 32-frame / ~530ms window)
#    1: GUNHAND  (Fiery Sunset canyon, 22-frame / ~365ms window)
#    2: DEADEYE  (Deep Dusk shadow, 16-frame / ~265ms window)
# ---------------------------------------------------------------------------
# 8 sky bands (8 lines each = 64 lines) + horizon haze + canyon ridge + floor A/B/C + sun
SKY_PRESETS = [
    # 0: High Noon dust-glare (cobalt -> pale azure -> blazing sand haze)
    [0x86, 0x96, 0x98, 0x9A, 0xAC, 0xFE, 0x1E, 0x2E],
    # 1: Sunset Canyon (indigo -> plum -> crimson -> fiery orange -> gold)
    [0x72, 0x62, 0x52, 0x44, 0x36, 0x38, 0x2A, 0x1E],
    # 2: Deep Dusk (black -> deep indigo -> violet -> burnt sienna glow)
    [0x00, 0x70, 0x60, 0x52, 0x42, 0x34, 0x26, 0x28],
]

# (horiz_bk, ridge_pf, gnd_far, gnd_mid, gnd_near, sun_col, opp_window_frames)
# Unified Last Spur high-contrast palette: bright alkali / sandstone / warm dusk floor
# so pitch-black Outlaw & unified Player silhouettes pop 4:1..10:1 in every preset!
# Calibrated human reaction windows: Drifter 44f (~730ms), Gunhand 30f (~500ms), Deadeye 22f (~365ms).
ENV_PRESETS = [
    (0xAC, 0x42, 0xFC, 0xFA, 0xF8, 0x1E, 44),  # 0: Drifter (High Noon — pale alkali)
    (0x2C, 0x50, 0x2C, 0x2A, 0x28, 0x1E, 30),  # 1: Gunhand (Sunset — warm sandstone)
    (0x38, 0x60, 0x38, 0x36, 0x26, 0x2E, 22),  # 2: Deadeye (Dusk — warm ochre-rose)
]

# ---------------------------------------------------------------------------
# 2. Reflected Canyon / Frontier Horizon Silhouette (16 rows x 2 lines = 32 lines)
#    Symmetric canyon walls framing the open high-noon street!
#    20 left columns -> reflected across right 20 columns.
# ---------------------------------------------------------------------------
CANYON_20 = [
    "....................",  # 0  open dust sky
    "....................",  # 1
    "####................",  # 2  tall canyon mesa wall on left/right edges
    "#####...............",  # 3
    "######..............",  # 4
    "#######.............",  # 5
    "#######....###......",  # 6  distant stepped butte
    "########..#####.....",  # 7
    "########..######....",  # 8
    "#########.#######...",  # 9
    "################....",  # 10 canyon pass opens in the centre!
    "#################...",  # 11
    "##################..",  # 12
    "###################.",  # 13
    "####################",  # 14 solid horizon floor rim
    "####################",  # 15
]
assert len(CANYON_20) == 16


def pack_pf20(row):
    assert len(row) == 20
    b = [0 if ch == "." else 1 for ch in row]
    pf0 = (b[0] << 4) | (b[1] << 5) | (b[2] << 6) | (b[3] << 7)
    pf1 = 0
    for bit in b[4:12]:
        pf1 = (pf1 << 1) | bit
    pf2 = 0
    for i, bit in enumerate(b[12:20]):
        pf2 |= (bit << i)
    return pf0, pf1, pf2


# ---------------------------------------------------------------------------
# 3. Towering 30-Row Gunslinger Poses (60 scanlines tall, 2x width = 16px!)
#    Drawn facing RIGHT (Player P0); Opponent P1 flips left via REFP1 = 8!
# ---------------------------------------------------------------------------
# Pose 0: Tense Standoff Stance (hand hovering over hip holster)
POSE_STANCE = [
    "........",  # 0
    "..XXXX..",  # 1  hat crown
    "XXXXXXXX",  # 2  wide Western hat brim
    "..XXXX..",  # 3  brow / eyes
    "..XXXX..",  # 4  jaw
    "..XXXX..",  # 5  bandana
    ".XXXXXX.",  # 6  broad shoulders
    ".XXXXXX.",  # 7  duster upper chest
    ".XXXXXX.",  # 8  chest
    ".XXXXXX.",  # 9  upper arms
    ".XXXXXX.",  # 10 elbows
    ".XXXXXX.",  # 11 coat & forearm
    ".XXXXX.X",  # 12 hand hovering poised near holster!
    ".XXXXXX.",  # 13 gunbelt / buckle
    ".XXXXXX.",  # 14 holster at hip
    ".XXXXXX.",  # 15 duster tails
    ".XXXXXX.",  # 16
    ".XXXXXX.",  # 17
    ".XX..XX.",  # 18 wide-legged stance
    ".XX..XX.",  # 19
    ".XX..XX.",  # 20
    ".XX..XX.",  # 21
    ".XX..XX.",  # 22
    ".XX..XX.",  # 23
    ".XX..XX.",  # 24 boots
    ".XX..XX.",  # 25
    ".XX..XX.",  # 26
    ".XXX.XXX",  # 27 spurs & toes
    "........",  # 28
    "........",  # 29
]

# Pose 1: False Twitch / Bluff (hat tilts forward, shoulders hunch, hand stays UP!)
POSE_BLUFF = [
    "........",  # 0
    "........",  # 1  head dips 1 row!
    "...XXXX.",  # 2  hat crown tilts forward
    ".XXXXXXX",  # 3  hat brim dips
    "..XXXX..",  # 4  eyes
    "..XXXX..",  # 5  bandana
    ".XXXXXXX",  # 6  shoulders tense/hunch forward!
    ".XXXXXX.",  # 7
    ".XXXXXX.",  # 8
    ".XXXXXX.",  # 9
    ".XXXXX.X",  # 10 hand twitches HIGH (not on holster — bluff!)
    ".XXXXXX.",  # 11
    ".XXXXXX.",  # 12
    ".XXXXXX.",  # 13 gunbelt
    ".XXXXXX.",  # 14
    ".XXXXXX.",  # 15
    ".XXXXXX.",  # 16
    ".XXXXXX.",  # 17
    ".XX..XX.",  # 18
    ".XX..XX.",  # 19
    ".XX..XX.",  # 20
    ".XX..XX.",  # 21
    ".XX..XX.",  # 22
    ".XX..XX.",  # 23
    ".XX..XX.",  # 24
    ".XX..XX.",  # 25
    ".XX..XX.",  # 26
    ".XXX.XXX",  # 27
    "........",  # 28
    "........",  # 29
]

# Pose 2: REAL TWITCH TELL (crouch + coat sweeps back + hand snaps onto iron!)
POSE_TWITCH = [
    "........",  # 0
    "........",  # 1
    "........",  # 2  drops into deep crouch!
    "..XXXX..",  # 3  hat crown
    "XXXXXXXX",  # 4  hat brim
    "..XXXX..",  # 5  glinting eyes!
    "..XXXX..",  # 6  bandana
    ".XXXXXX.",  # 7  shoulders leaned forward
    "XXXXXXX.",  # 8  duster coat flaring back!
    "XXXXXX..",  # 9
    "XXXXXX..",  # 10
    "XXXXX.XX",  # 11 hand snapping onto holster grip!
    "XXXXX.XX",  # 12 iron clearing leather!
    "XXXXXXX.",  # 13 gunbelt
    "XXXXXXX.",  # 14
    "XXXXXXX.",  # 15 coat flare
    "XX..XXX.",  # 16
    "XX...XX.",  # 17 wide crouched legs!
    ".XX..XX.",  # 18
    ".XX..XX.",  # 19
    ".XX..XX.",  # 20
    ".XX..XX.",  # 21
    "XX....XX",  # 22
    "XX....XX",  # 23
    "XX....XX",  # 24
    "XX....XX",  # 25
    "XX....XX",  # 26
    "XXX..XXX",  # 27
    "........",  # 28
    "........",  # 29
]

# Pose 3: QUICK-DRAW FIRE! (arm thrust straight out with six-shooter!)
POSE_FIRE = [
    "........",  # 0
    "........",  # 1
    "..XXXX..",  # 2  hat crown
    "XXXXXXXX",  # 3  hat brim
    "..XXXX..",  # 4  head
    "..XXXX..",  # 5  bandana
    ".XXXXXX.",  # 6  shoulders
    "XXXXXXX.",  # 7  coat flying back
    "XXXXX...",  # 8
    "XXXXXXXX",  # 9  OUTSTRETCHED ARM & SIX-SHOOTER BARREL!!
    "XXXXXXXX",  # 10 six-shooter grip & trigger
    "XXXXX...",  # 11
    "XXXXX...",  # 12
    ".XXXXX..",  # 13 gunbelt
    ".XXXXXX.",  # 14
    "XXXXXXX.",  # 15 coat flare
    "XX..XXX.",  # 16
    ".XX..XX.",  # 17
    ".XX..XX.",  # 18
    ".XX..XX.",  # 19
    ".XX..XX.",  # 20
    ".XX..XX.",  # 21
    ".XX..XX.",  # 22
    ".XX..XX.",  # 23
    ".XX..XX.",  # 24
    ".XX..XX.",  # 25
    ".XX..XX.",  # 26
    ".XXX.XXX",  # 27
    "........",  # 28
    "........",  # 29
]

# Pose 4: DOWN IN THE DUST (knocked flat, hat rolled off beside!)
POSE_DOWN = [
    "........",  # 0
    "........",  # 1
    "........",  # 2
    "........",  # 3
    "........",  # 4
    "........",  # 5
    "........",  # 6
    "........",  # 7
    "........",  # 8
    "........",  # 9
    "........",  # 10
    "........",  # 11
    "........",  # 12
    "........",  # 13
    "........",  # 14
    "........",  # 15
    "........",  # 16
    "........",  # 17
    "........",  # 18
    "........",  # 19
    "........",  # 20
    "........",  # 21
    ".....XX.",  # 22 fallen hat crown
    "....XXXX",  # 23 hat brim in dust
    "..XXXX..",  # 24 slumped shoulder
    ".XXXXXXX",  # 25 body lying in dust
    "XXXXXXXX",  # 26
    "XXXXXXXX",  # 27
    ".XXXXXX.",  # 28
    "........",  # 29
]

for nm, p in [("STANCE", POSE_STANCE), ("BLUFF", POSE_BLUFF), ("TWITCH", POSE_TWITCH),
              ("FIRE", POSE_FIRE), ("DOWN", POSE_DOWN)]:
    assert len(p) == 30, f"{nm} len {len(p)}"

# Multi-colour per-row palettes (30 rows top -> bottom):
# Unified Last Spur Player (P0): black hat, crimson bandana, crisp ivory shirt,
# deep slate-indigo coat/jeans & pitch-black boots -> 4:1..9:1 on Noon/Sunset/Dusk!
PLAYER_COL = [
    0x00, 0x00, 0x00, 0x26, 0x26, 0x44, 0x0E, 0x0E,
    0x0E, 0x0C, 0x82, 0x82, 0x26, 0x00, 0x02, 0x82,
    0x82, 0x80, 0x82, 0x82, 0x82, 0x80, 0x80, 0x80,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
]
# Opponent (P1): pitch-black outlaw hat & duster ($00/$02) with pale silver trim ($0C)
# -> razor-sharp silhouette against alkali/sandstone/dusk floor!
OPP_COL = [
    0x00, 0x00, 0x00, 0x26, 0x26, 0x44, 0x02, 0x02,
    0x02, 0x00, 0x00, 0x02, 0x0C, 0x00, 0x00, 0x02,
    0x02, 0x00, 0x02, 0x02, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
]
# Opponent REAL TWITCH palette: unmistakable gleaming white eyes & bright gold steel glint at hip!
OPP_TWITCH_COL = [
    0x00, 0x00, 0x00, 0x00, 0x00, 0x0E, 0x46, 0x02,
    0x02, 0x00, 0x00, 0x1E, 0x0E, 0x1E, 0x00, 0x02,
    0x02, 0x00, 0x02, 0x02, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
]

# ---------------------------------------------------------------------------
# 4. 48-pixel 12-Column Status Banners (atari-lab-kit 3x5 font)
# ---------------------------------------------------------------------------
BANNERS = [
    ("BanReady0",   "DRIFTER FIRE"),  # 0: ready vs Drifter (slow)
    ("BanReady1",   "GUNHAND FIRE"),  # 1: ready vs Gunhand (medium)
    ("BanReady2",   "DEADEYE FIRE"),  # 2: ready vs Deadeye (fast)
    ("BanWait",     "HOLD STEADY "),  # 3: waiting — watch for the real twitch!
    ("BanClean",    "CLEAN DRAW! "),  # 4: won cleanly after real twitch
    ("BanFast",     "LIGHTNING!  "),  # 5: won in <= 12 frames (~200ms)!
    ("BanEarly",    "SHOT FIRST! "),  # 6: drew before real twitch (dishonourable!)
    ("BanSlow",     "TOO SLOW... "),  # 7: opponent drew first!
]


def render_banner_cols(text):
    assert len(text) == 12, f"banner must be 12 chars: {text!r}"
    cols = [[] for _ in range(6)]
    for row in range(4, -1, -1):
        for pair in range(6):
            gl = make_font.G[text[pair * 2]][row]
            gr = make_font.G[text[pair * 2 + 1]][row]
            b = 0
            for ch in gl:
                b = (b << 1) | (1 if ch == "#" else 0)
            b <<= 1
            for ch in gr:
                b = (b << 1) | (1 if ch == "#" else 0)
            b <<= 1
            cols[pair].append(b)
    return cols


def main():
    out_path = sys.argv[1]
    out = [
        "; Generated by tools/tables.py — do not edit by hand.",
        "",
    ]

    for b in range(8):
        emit_bytes(out, f"SkyB{b}", [SKY_PRESETS[p][b] for p in range(3)])
    env_names = ["HorizBk", "RidgePF", "GndFar", "GndMid", "GndNear", "SunCol", "OppWindow"]
    for i, nm in enumerate(env_names):
        emit_bytes(out, nm, [ENV_PRESETS[p][i] for p in range(3)])

    canyon = [pack_pf20(r) for r in reversed(CANYON_20)]
    emit_bytes(out, "CanyonPF0", [c[0] for c in canyon])
    emit_bytes(out, "CanyonPF1", [c[1] for c in canyon])
    emit_bytes(out, "CanyonPF2", [c[2] for c in canyon])

    # Page-aligned 30-row gunslinger poses (5*30 = 150B) + palettes (3*30 = 90B) = 240B <= 256!
    out.append("")
    out.append("; ---- Gunslinger Poses & Palettes (30 rows bottom-up, single page!) ----")
    out.append("        ALIGN 256")
    poses = [
        ("PoseStance", POSE_STANCE),
        ("PoseBluff",  POSE_BLUFF),
        ("PoseTwitch", POSE_TWITCH),
        ("PoseFire",   POSE_FIRE),
        ("PoseDown",   POSE_DOWN),
    ]
    for nm, art in poses:
        emit_bytes(out, nm, [bits8(r) for r in reversed(art)], per_line=15)
    emit_bytes(out, "PlayerCol",    list(reversed(PLAYER_COL)), per_line=15)
    emit_bytes(out, "OppCol",       list(reversed(OPP_COL)), per_line=15)
    emit_bytes(out, "OppTwitchCol", list(reversed(OPP_TWITCH_COL)), per_line=15)

    out.append("PoseLo: .byte <PoseStance, <PoseBluff, <PoseTwitch, <PoseFire, <PoseDown")
    out.append("PoseHi: .byte >PoseStance, >PoseBluff, >PoseTwitch, >PoseFire, >PoseDown")

    # 48-pixel 12-column banners (8 banners x 5 rows = 40B per col x 6 = 240B <= 256!)
    out.append("")
    out.append("; ---- 48-pixel 12-column Status Banners (single page!) ----")
    out.append("        ALIGN 256")
    all_cols = [[] for _ in range(6)]
    for _, text in BANNERS:
        cols = render_banner_cols(text)
        for c in range(6):
            all_cols[c].extend(cols[c])
    for c in range(6):
        emit_bytes(out, f"BanC{c}", all_cols[c], per_line=10)

    with open(out_path, "w") as fp:
        fp.write("\n".join(out) + "\n")
    print(f"wrote {out_path}")


if __name__ == "__main__":
    main()
