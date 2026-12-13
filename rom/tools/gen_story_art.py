#!/usr/bin/env python3
"""Generate 10 bespoke 96x48 high-res woodcut Western cut-scene illustrations for
Last Spur M6 ('The Ghost Dispatch'), packed into 4 ROM slices (art0..art3_tables.inc).

Each illustration is 96x48 pixels = 12 bytes/row x 48 rows = 576 bytes.
Slices art0..art2 hold 3 scenes each (1,728 bytes <= 2,048 bytes);
Slice art3 holds Scene 9 (576 bytes) plus room for all cut-scene text tables!
"""
import math
import os
import sys


class Canvas:
    """96x48 1-bit Western woodcut canvas."""

    def __init__(self, w=96, h=48):
        self.w = w
        self.h = h
        self.px = [[0] * w for _ in range(h)]

    def set(self, x, y, v=1):
        ix, iy = int(round(x)), int(round(y))
        if 0 <= ix < self.w and 0 <= iy < self.h:
            self.px[iy][ix] = 1 if v else 0

    def rect(self, x0, y0, x1, y1, v=1, dither=0):
        for y in range(max(0, y0), min(self.h, y1 + 1)):
            for x in range(max(0, x0), min(self.w, x1 + 1)):
                if dither == 0:
                    self.px[y][x] = v
                elif dither == 1 and ((x + y) & 1) == 0:
                    self.px[y][x] = v
                elif dither == 2 and ((x & 1) == 0 and (y & 1) == 0):
                    self.px[y][x] = v

    def box(self, x0, y0, x1, y1, v=1):
        self.line(x0, y0, x1, y0, v)
        self.line(x0, y1, x1, y1, v)
        self.line(x0, y0, x0, y1, v)
        self.line(x1, y0, x1, y1, v)

    def line(self, x0, y0, x1, y1, v=1):
        dx = abs(x1 - x0)
        dy = abs(y1 - y0)
        steps = max(dx, dy, 1)
        for i in range(steps + 1):
            t = i / steps
            self.set(x0 + (x1 - x0) * t, y0 + (y1 - y0) * t, v)

    def circle(self, cx, cy, r, v=1, fill=False):
        for y in range(int(cy - r - 1), int(cy + r + 2)):
            for x in range(int(cx - r - 1), int(cx + r + 2)):
                d = (x - cx) ** 2 + (y - cy) ** 2
                if fill:
                    if d <= r * r:
                        self.set(x, y, v)
                else:
                    if (r - 0.7) ** 2 <= d <= (r + 0.7) ** 2:
                        self.set(x, y, v)

    def frame(self):
        """Crisp Western double-corner picture border (96x48)."""
        self.box(0, 0, 95, 47, 1)
        self.box(2, 2, 93, 45, 0)
        self.set(2, 2, 1)
        self.set(93, 2, 1)
        self.set(2, 45, 1)
        self.set(93, 45, 1)

    def stars(self, pts):
        for x, y in pts:
            self.set(x, y, 1)

    def pole(self, cx, top_y, bot_y, crossbar=True):
        self.rect(cx - 1, top_y, cx + 1, bot_y, 1)
        if crossbar:
            self.rect(cx - 8, top_y + 3, cx + 8, top_y + 4, 1)
            self.set(cx - 7, top_y + 2, 1)
            self.set(cx + 7, top_y + 2, 1)

    def rider_sil(self, cx, by):
        """Compact horse & rider silhouette standing at baseline by."""
        # Horse body & legs
        self.rect(cx - 5, by - 5, cx + 4, by - 3, 1)
        self.line(cx - 4, by - 2, cx - 5, by, 1)
        self.line(cx - 2, by - 2, cx - 2, by, 1)
        self.line(cx + 2, by - 2, cx + 2, by, 1)
        self.line(cx + 4, by - 2, cx + 5, by, 1)
        # Neck & head
        self.rect(cx + 4, by - 8, cx + 6, by - 5, 1)
        self.rect(cx + 6, by - 8, cx + 8, by - 7, 1)
        # Rider torso & hat
        self.rect(cx - 1, by - 10, cx + 1, by - 6, 1)
        self.line(cx - 3, by - 11, cx + 3, by - 11, 1)
        self.rect(cx - 1, by - 12, cx + 1, by - 11, 1)

    def to_bytes(self):
        out = []
        for y in range(self.h):
            for c in range(12):
                b = 0
                for bit in range(8):
                    b = (b << 1) | self.px[y][c * 8 + bit]
                out.append(b)
        return out


def scene_0_redwater_depot():
    """WP1: Redwater Depot — brass telegraph key, ticking sounder & paper strip."""
    c = Canvas()
    # Night depot window in upper right with stars
    c.box(60, 4, 90, 24, 1)
    c.line(75, 4, 75, 24, 1)
    c.line(60, 14, 90, 14, 1)
    c.stars([(64, 7), (70, 9), (82, 7), (86, 11), (66, 19), (83, 20)])
    # Wooden desk horizon
    c.line(2, 31, 93, 31, 1)
    c.rect(2, 32, 93, 45, 1, dither=2)
    # Brass telegraph sounder coils & lever (left-center)
    c.rect(12, 27, 46, 30, 1)          # mahogany base
    c.rect(18, 17, 24, 27, 1)          # electromagnet coil 1
    c.rect(27, 17, 33, 27, 1)          # electromagnet coil 2
    c.rect(20, 19, 22, 25, 0)
    c.rect(29, 19, 31, 25, 0)
    c.rect(38, 13, 41, 27, 1)          # brass bridge post
    c.line(15, 13, 46, 13, 1)          # brass sounder arm (animated!)
    c.line(15, 14, 46, 14, 1)
    c.circle(46, 13, 2, 1, fill=True)  # key knob
    # Paper Morse tape curling across desk
    c.rect(48, 35, 88, 41, 1)
    c.rect(49, 36, 87, 40, 0)
    # Morse dots & dashes on strip: . - .  - - .  . . -
    for x0, x1 in [(52, 53), (56, 60), (63, 64), (68, 72), (75, 79), (82, 83)]:
        c.line(x0, 38, x1, 38, 1)
    c.frame()
    return c


def scene_1_pole_ten():
    """WP2: Pole Ten (The Break) — severed copper wire, warm wax, hoofprints."""
    c = Canvas()
    # Distant flat horizon & low mesas
    c.line(2, 33, 93, 33, 1)
    c.rect(4, 28, 22, 32, 1)
    c.rect(8, 25, 18, 28, 1)
    c.rect(74, 29, 91, 32, 1)
    # Crescent moon in dusk sky
    c.circle(78, 10, 4, 1, fill=True)
    c.circle(80, 9, 4, 0, fill=True)
    # Tall solitary Pole Ten right of center
    c.pole(48, 7, 38, crossbar=True)
    # Southern wire drooping cleanly from left to crossbar
    c.line(2, 14, 41, 10, 1)
    # SEVERED northern wire dangling right of crossbar!
    c.line(55, 10, 62, 17, 1)
    c.line(62, 17, 65, 22, 1)
    # Northern cut wire end further right
    c.line(73, 18, 93, 13, 1)
    # Warm wax bead at cut tip (animated dripping below!)
    c.rect(64, 22, 66, 24, 1)
    # Fresh hoofprints leading north-west across foreground dust
    for hx, hy in [(18, 42), (28, 39), (38, 43), (58, 41), (70, 38), (80, 42)]:
        c.box(hx, hy, hx + 2, hy + 2, 1)
    c.frame()
    return c


def scene_2_retired_lineman():
    """WP3: Retired Lineman's canyon cabin, glowing lantern & coiled wire."""
    c = Canvas()
    # Steep canyon walls left & right
    for y in range(6, 36):
        w = max(4, (y - 4) // 2 + 8)
        c.line(2, y, min(26, w), y, 1)
        c.line(max(70, 93 - w), y, 93, y, 1)
    c.stars([(35, 7), (46, 5), (58, 8), (64, 12)])
    # Ground
    c.line(2, 36, 93, 36, 1)
    # Weathered canyon cabin
    c.rect(28, 20, 66, 36, 1)
    c.rect(30, 22, 64, 34, 0)
    # Pitched roof
    for i in range(9):
        c.line(25 + i * 2, 20 - i, 69 - i * 2, 20 - i, 1)
    # Door & glowing lantern window (animated!)
    c.rect(36, 26, 43, 35, 1)
    c.rect(50, 24, 59, 31, 1)
    c.rect(52, 26, 57, 29, 0)
    c.rect(54, 27, 55, 28, 1)          # lantern flame
    # Coiled copper wire leaning by porch
    c.circle(24, 35, 4, 1, fill=False)
    c.circle(24, 35, 2, 1, fill=False)
    # Trail stones
    c.rect(2, 38, 93, 45, 1, dither=2)
    c.frame()
    return c


def scene_3_downed_relay():
    """WP4: Sand-buried Downed Relay shack & buried wire emerging north."""
    c = Canvas()
    # Rolling drift sand dunes
    for x in range(2, 94):
        y = int(31 + 3 * math.sin(x / 11.0))
        c.line(x, y, x, 45, 1, )
    # Dither lower sand for texture
    for y in range(34, 46):
        for x in range(2, 94):
            if (x + y) & 1:
                c.px[y][x] = 0
    # Half-buried tilted relay shack
    c.rect(18, 17, 46, 33, 1)
    c.rect(20, 19, 44, 31, 0)
    c.line(15, 17, 32, 9, 1)
    c.line(32, 9, 49, 17, 1)
    # Broken leaning telegraph pole
    c.line(58, 10, 66, 32, 1)
    c.line(59, 10, 67, 32, 1)
    c.line(52, 14, 66, 11, 1)
    # Buried copper line surfacing from shack & pointing north across dunes!
    c.line(46, 29, 70, 35, 1)
    c.line(70, 35, 88, 25, 1)
    # Distant northern Salt Reach peaks
    c.line(62, 24, 72, 16, 1)
    c.line(72, 16, 82, 24, 1)
    c.line(78, 24, 88, 18, 1)
    c.line(88, 18, 93, 23, 1)
    c.frame()
    return c


def scene_4_archive_ledger():
    """WP5: Marshal's Sealed Survey Map / Outlaw Ledger & lantern."""
    c = Canvas()
    # Large unrolled survey parchment
    c.rect(10, 5, 72, 42, 1)
    c.rect(12, 7, 70, 40, 0)
    # Survey grid lines
    for gx in range(20, 70, 10):
        c.line(gx, 9, gx, 38, 1)
    for gy in range(13, 38, 8):
        c.line(14, gy, 68, gy, 1)
    # Clear center box for Mercer's dashed northern spur line
    c.rect(28, 10, 52, 36, 0)
    for y in range(12, 35, 4):
        c.line(40, y, 40, y + 2, 1)
    # 'X' marking Hidden Valley at top of spur!
    c.line(37, 11, 43, 17, 1)
    c.line(43, 11, 37, 17, 1)
    # Wax seal in corner
    c.circle(62, 33, 4, 1, fill=True)
    # Brass lantern sitting right of map (flame animated!)
    c.rect(78, 20, 88, 39, 1)
    c.rect(80, 23, 86, 34, 0)
    c.rect(82, 26, 84, 31, 1)
    c.line(80, 20, 83, 15, 1)
    c.line(86, 20, 83, 15, 1)
    c.frame()
    return c


def scene_5_second_dispatch():
    """WP6: Moonlit Pole Ten — Splicer bridging the break as riders close in!"""
    c = Canvas()
    # Bright full moon in night sky
    c.circle(20, 12, 6, 1, fill=True)
    c.stars([(40, 6), (55, 9), (74, 6), (86, 11), (34, 15)])
    # Ridge horizon
    c.line(2, 34, 93, 34, 1)
    c.rect(2, 35, 93, 45, 1, dither=1)
    # Pole Ten with glowing bridged spark!
    c.pole(36, 10, 35, crossbar=True)
    c.line(2, 15, 29, 13, 1)
    c.line(43, 13, 93, 16, 1)
    # Crouched Splicer silhouette beside pole
    c.rect(24, 26, 28, 34, 1)
    c.circle(26, 24, 2, 1, fill=True)
    # Two riders closing in from the right!
    c.rider_sil(64, 34)
    c.rider_sil(81, 34)
    c.frame()
    return c


def scene_6_alkali_crossing():
    """WP7: The Salt Reach — blinding white alkali flats & lone northern rider."""
    c = Canvas()
    # Blazing sun high above jagged northern mountains
    c.circle(48, 9, 4, 1, fill=True)
    for ang in range(0, 360, 45):
        rx = 48 + int(8 * math.cos(math.radians(ang)))
        ry = 9 + int(6 * math.sin(math.radians(ang)))
        c.line(48, 9, rx, ry, 1)
    # Distant northern mountain wall
    peaks = [(2, 25), (14, 18), (24, 23), (36, 15), (48, 22), (62, 14), (76, 21), (93, 17)]
    for i in range(len(peaks) - 1):
        c.line(peaks[i][0], peaks[i][1], peaks[i + 1][0], peaks[i + 1][1], 1)
    # Blinding white Salt Reach alkali plain (solid bright with sparse cracked earth lines!)
    c.rect(2, 26, 93, 45, 1)
    for y in range(28, 45, 4):
        for x in range(4, 92, 12):
            c.line(x, y, x + 5, y, 0)
    # Lone dark rider silhouette pressing north across the blinding white salt!
    for y in range(29, 42):
        for x in range(42, 56):
            c.set(x, y, 0)
    # Draw crisp dark rider inside white cutout -> invert for dramatic silhouette
    c.rect(44, 36, 52, 38, 0)
    c.rect(44, 30, 53, 41, 1)
    # Dark horse & rider on bright salt!
    c.rect(43, 35, 52, 38, 0)
    c.line(44, 38, 43, 41, 0)
    c.line(51, 38, 52, 41, 0)
    c.rect(46, 30, 49, 35, 0)
    c.line(44, 30, 51, 30, 0)
    c.frame()
    return c


def scene_7_hidden_valley():
    """WP8: Hidden Valley — spring-fed basin, Mercer's homestead & rising smoke."""
    c = Canvas()
    # Protective canyon rim framing the secret green valley
    c.line(2, 18, 24, 10, 1)
    c.line(24, 10, 42, 22, 1)
    c.line(42, 22, 58, 22, 1)
    c.line(58, 22, 74, 11, 1)
    c.line(74, 11, 93, 19, 1)
    # Valley floor
    c.line(2, 34, 93, 34, 1)
    # Shining spring pond in center-left!
    c.circle(32, 39, 10, 1, fill=False)
    c.line(25, 38, 38, 38, 1)
    c.line(28, 41, 36, 41, 1)
    # Silas Mercer's homestead cabin + chimney (smoke rises above!)
    c.rect(52, 25, 72, 34, 1)
    c.rect(54, 27, 70, 32, 0)
    c.line(50, 25, 62, 18, 1)
    c.line(62, 18, 74, 25, 1)
    c.rect(67, 17, 70, 23, 1)          # chimney
    c.rect(57, 29, 61, 33, 1)          # door
    c.rect(64, 28, 68, 31, 1)          # window
    # Rising smoke wisps (animated!)
    c.line(68, 15, 71, 12, 1)
    c.line(71, 12, 69, 9, 1)
    # Mercer's final telegraph pole beside cabin
    c.pole(82, 16, 34, crossbar=True)
    c.line(72, 22, 82, 19, 1)
    c.frame()
    return c


def scene_8_ending_splice():
    """Ending A (SPLICE THE WIRE): Iron steam locomotive rolling north under new poles!"""
    c = Canvas()
    # Row of brand-new telegraph poles marching north!
    c.pole(16, 8, 36, crossbar=True)
    c.pole(82, 12, 36, crossbar=True)
    c.line(2, 11, 16, 11, 1)
    c.line(16, 11, 82, 15, 1)
    c.line(82, 15, 93, 16, 1)
    # Railbed & ties
    c.line(2, 38, 93, 38, 1)
    c.line(2, 41, 93, 41, 1)
    for tx in range(4, 92, 6):
        c.line(tx, 39, tx + 1, 41, 1)
    # Classic 1870s Steam Locomotive rolling right!
    c.rect(28, 24, 58, 35, 1)          # boiler
    c.rect(24, 18, 38, 35, 1)          # cab
    c.rect(27, 21, 34, 26, 0)          # cab window
    c.rect(50, 14, 55, 24, 1)          # tall diamond smokestack!
    c.line(48, 14, 57, 14, 1)
    c.line(58, 30, 67, 37, 1)          # cowcatcher!
    c.line(58, 35, 67, 37, 1)
    # Drive wheels
    for wx in (30, 40, 50, 57):
        c.circle(wx, 35, 3, 1, fill=False)
    # Trailing steam clouds (animated!)
    c.circle(44, 10, 3, 1, fill=False)
    c.circle(36, 8, 4, 1, fill=False)
    c.circle(26, 7, 3, 1, fill=False)
    c.frame()
    return c


def scene_9_ending_pull():
    """Ending B (PULL THE POLES): Toppled poles, campfire & free valley under stars."""
    c = Canvas()
    # Wide starry frontier night sky!
    c.stars([
        (10, 7), (18, 12), (26, 6), (36, 10), (48, 5), (58, 11),
        (68, 7), (78, 13), (86, 6), (14, 18), (44, 16), (74, 18),
    ])
    # Crescent moon
    c.circle(82, 11, 4, 1, fill=True)
    c.circle(84, 10, 4, 0, fill=True)
    # Distant peaceful valley hills
    c.line(2, 29, 26, 23, 1)
    c.line(26, 23, 52, 29, 1)
    c.line(52, 29, 76, 22, 1)
    c.line(76, 22, 93, 28, 1)
    c.line(2, 34, 93, 34, 1)
    # Toppled telegraph pole lying flat in foreground!
    c.line(8, 41, 42, 36, 1)
    c.line(8, 42, 42, 37, 1)
    c.line(36, 32, 38, 42, 1)          # fallen crossbar
    # Bright campfire burning the survey plates (flames animated!)
    c.line(54, 41, 64, 37, 1)
    c.line(54, 37, 64, 41, 1)
    c.line(59, 37, 57, 30, 1)
    c.line(59, 37, 61, 29, 1)
    c.line(59, 37, 59, 27, 1)
    # Lone rider standing free watching the stars
    c.rider_sil(78, 41)
    c.frame()
    return c


SCENES = [
    ("ArtSc0", scene_0_redwater_depot),
    ("ArtSc1", scene_1_pole_ten),
    ("ArtSc2", scene_2_retired_lineman),
    ("ArtSc3", scene_3_downed_relay),
    ("ArtSc4", scene_4_archive_ledger),
    ("ArtSc5", scene_5_second_dispatch),
    ("ArtSc6", scene_6_alkali_crossing),
    ("ArtSc7", scene_7_hidden_valley),
    ("ArtSc8", scene_8_ending_splice),
    ("ArtSc9", scene_9_ending_pull),
]


def emit_slice(out_path, slice_idx, scene_list):
    lines = [
        f"; Auto-generated Story Cut-Scene Art Slice {slice_idx} — DO NOT EDIT BY HAND.",
        "",
        f"; ArtBlitRow{slice_idx}: A = row (0..47), X = local scene idx (0..{len(scene_list)-1}).",
        "; Copies 12 bytes of row A into g_txtbuf[0..11] and writes to RAM_PIC via PicWriteRow!",
        "        SUBROUTINE",
        f"ArtBlitRow{slice_idx}",
        "        pha                     ; save row (0..47)",
        f"        lda ArtBaseLo{slice_idx},x",
        "        sta mw",
        f"        lda ArtBaseHi{slice_idx},x",
        "        sta mw+1",
        "        pla",
        "        pha                     ; compute row * 12 = (row*4 + row*8) -> 16-bit offset!",
        "        sta r0",
        "        lda #0",
        "        sta r1",
        "        asl r0                  ; *2",
        "        rol r1",
        "        asl r0                  ; *4",
        "        rol r1",
        "        lda r0                  ; save *4",
        "        sta r2",
        "        lda r1",
        "        sta t0",
        "        asl r0                  ; *8",
        "        rol r1",
        "        lda r0",
        "        clc",
        "        adc r2                  ; *12 lo",
        "        sta r0",
        "        lda r1",
        "        adc t0                  ; *12 hi",
        "        sta r1",
        "        lda mw",
        "        clc",
        "        adc r0",
        "        sta mw",
        "        lda mw+1",
        "        adc r1",
        "        sta mw+1",
        "        ldy #11",
        ".cp     lda (mw),y",
        "        sta g_txtbuf,y",
        "        dey",
        "        bpl .cp",
        "        pla                     ; A = screen row (0..47)",
        "        jmp PicWriteRow",
        "",
        f"ArtBaseLo{slice_idx} .byte " + ",".join(f"<{nm}" for nm, _ in scene_list),
        f"ArtBaseHi{slice_idx} .byte " + ",".join(f">{nm}" for nm, _ in scene_list),
        "",
    ]
    for nm, fn in scene_list:
        data = fn().to_bytes()
        assert len(data) == 576
        lines.append(f"{nm}")
        for i in range(0, len(data), 12):
            lines.append("        .byte " + ",".join(f"${b:02X}" for b in data[i:i + 12]))
        lines.append("")
    with open(out_path, "w") as f:
        f.write("\n".join(lines) + "\n")


def main():
    out_dir = sys.argv[1] if len(sys.argv) > 1 else "build/gen"
    os.makedirs(out_dir, exist_ok=True)
    emit_slice(os.path.join(out_dir, "art0_tables.inc"), 0, SCENES[0:3])
    emit_slice(os.path.join(out_dir, "art1_tables.inc"), 1, SCENES[3:6])
    emit_slice(os.path.join(out_dir, "art2_tables.inc"), 2, SCENES[6:9])
    emit_slice(os.path.join(out_dir, "art3_tables.inc"), 3, SCENES[9:10])
    print(f"Generated 10 bespoke 96x48 Western cut-scene artworks in {out_dir}")


if __name__ == "__main__":
    main()
