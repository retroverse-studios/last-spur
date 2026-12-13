#!/usr/bin/env python3
"""Cycle-accurate NTSC TIA screenshot capture for Last Spur M2 (Colour Map + Trail Ride).

Produces PNG screenshots in build/:
  - shot_title.png         Full-Colour 192-line Western Title Screen
  - shot_options.png       96x80 Warm Ivory-Gold Options & Seed Screen
  - shot_ride_dawn.png     Full-192-line Horizon Ride at Redwater (Dawn + Compass/Gauges + 48px Banner)
  - shot_map_terrain.png   Full-192-line Colour Territory Map (TERRAIN overlay + cursor on Pole Ten)
  - shot_map_wire.png      Full-192-line Colour Territory Map (WIRE overlay, 8 copper spans!)
  - shot_map_water.png     Full-192-line Colour Territory Map (WATER overlay, vivid cyan water holes!)
"""
import os
import sys
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
ROM_DIR = os.path.abspath(os.path.join(HERE, ".."))
KIT_TOOLS = os.path.abspath(os.path.join(ROM_DIR, "..", "kit", "tools"))
sys.path.insert(0, KIT_TOOLS)
import labtest  # noqa: E402

BUILD = os.path.join(ROM_DIR, "build")

NTSC_PALETTE = [
    (0,0,0),(26,26,26),(57,57,57),(91,91,91),(126,126,126),(162,162,162),(199,199,199),(237,237,237),
    (25,2,0),(58,31,0),(93,65,0),(130,100,0),(167,138,0),(205,176,34),(242,214,88),(255,248,148),
    (55,0,0),(94,20,0),(133,52,0),(171,86,0),(209,122,22),(245,159,64),(255,196,112),(255,232,166),
    (71,0,0),(115,10,0),(158,39,10),(198,72,38),(236,108,72),(255,146,110),(255,184,150),(255,222,192),
    (68,0,8),(115,0,34),(161,24,62),(204,56,94),(242,92,130),(255,132,168),(255,172,204),(255,212,236),
    (45,0,48),(91,0,86),(137,18,124),(181,50,162),(221,88,198),(255,128,232),(255,170,255),(255,212,255),
    (16,0,82),(53,0,126),(94,22,168),(136,56,208),(178,94,242),(218,136,255),(252,178,255),(255,220,255),
    (0,0,96),(20,16,144),(52,48,190),(88,84,232),(128,124,255),(168,164,255),(208,204,255),(244,240,255),
    (0,0,84),(0,32,134),(20,70,182),(50,110,226),(86,150,255),(126,190,255),(168,226,255),(212,252,255),
    (0,14,56),(0,50,104),(0,90,152),(24,132,198),(58,174,238),(98,214,255),(142,246,255),(190,255,255),
    (0,28,24),(0,64,66),(0,104,112),(16,146,158),(48,188,200),(88,228,238),(134,255,255),(184,255,255),
    (0,36,0),(0,72,28),(0,112,68),(24,154,112),(60,196,154),(102,234,196),(148,255,232),(196,255,255),
    (0,36,0),(0,72,0),(24,112,24),(58,154,58),(96,196,96),(138,234,138),(182,255,180),(224,255,220),
    (0,30,0),(32,66,0),(68,104,0),(106,144,24),(146,184,60),(186,222,102),(224,255,148),(252,255,196),
    (16,22,0),(54,54,0),(94,90,0),(134,128,16),(176,166,52),(216,204,94),(252,240,140),(255,255,190),
    (36,12,0),(76,40,0),(116,74,0),(158,110,14),(198,148,50),(236,186,92),(255,224,138),(255,252,188),
]


def ntsc_rgb(col):
    return NTSC_PALETTE[(col >> 1) & 0x7F]


def player_pixel(sx, px_pos, grp, nusiz, ref):
    if not grp:
        return False
    mode = nusiz & 7
    if mode == 1:
        offsets, scale = (0, 16), 1
    elif mode == 2:
        offsets, scale = (0, 32), 1
    elif mode == 3:
        offsets, scale = (0, 16, 32), 1
    elif mode == 4:
        offsets, scale = (0, 64), 1
    elif mode == 6:
        offsets, scale = (0, 32, 64), 1
    elif mode == 5:
        offsets, scale = (0,), 2
    elif mode == 7:
        offsets, scale = (0,), 4
    else:
        offsets, scale = (0,), 1
    w = 8 * scale
    for off in offsets:
        dx = (sx - (px_pos + off)) % 160
        if dx < w:
            bit = dx // scale
            if ref & 8:
                return bool((grp >> bit) & 1)
            return bool((grp >> (7 - bit)) & 1)
    return False


def pf_pixel(sx, pf0, pf1, pf2, reflect):
    col = sx // 4
    if col >= 20:
        col = 39 - col if reflect else col - 20
    if col < 4:
        return bool((pf0 >> (4 + col)) & 1)
    if col < 12:
        return bool((pf1 >> (11 - col)) & 1)
    return bool((pf2 >> (col - 12)) & 1)


class TiaRenderer:
    def __init__(self, machine):
        self.m = machine
        self.reg = list(machine.tia[:0x30])
        self.grp0_old = 0
        self.grp1_old = 0
        self.x = [32, 48, 0, 0, 0]
        self.hm = [0, 0, 0, 0, 0]
        self.line_events = {}
        self.recording = False
        machine.on_tia = self.on_tia

    def on_tia(self, line, landing, r, v, pc):
        clk = landing * 3
        if self.recording:
            self.line_events.setdefault(line, []).append((clk, r, v))
        self._apply(self.reg, self.x, self.hm, clk, r, v, track_old=True)

    def _apply(self, reg, pos_x, hm, clk, r, v, old=None, track_old=False):
        if 0x10 <= r <= 0x14:
            idx = r - 0x10
            delay = 5 if idx < 2 else 4
            pos_x[idx] = (3 if idx < 2 else 2) if clk < 68 else (clk - 68 + delay) % 160
        elif 0x20 <= r <= 0x24:
            idx = r - 0x20
            s = (v >> 4) & 0x0F
            hm[idx] = s - 16 if s >= 8 else s
        elif r == 0x2A:
            late = (clk >= 216)
            for i in range(5):
                delta = hm[i] + (8 if late else 0)
                pos_x[i] = (pos_x[i] - delta) % 160
            return not late
        elif r == 0x2B:
            for i in range(5):
                hm[i] = 0
        else:
            if r == 0x1B:
                if track_old:
                    self.grp1_old = reg[0x1C]
                elif old is not None:
                    old[1] = reg[0x1C]
            elif r == 0x1C:
                if track_old:
                    self.grp0_old = reg[0x1B]
                elif old is not None:
                    old[0] = reg[0x1B]
            reg[r] = v
        return False

    def capture_frame(self, lab, **inputs):
        self.line_events.clear()
        start_reg = list(self.reg)
        start_x = list(self.x)
        start_hm = list(self.hm)
        start_old = [self.grp0_old, self.grp1_old]

        self.recording = True
        lab.frame(**inputs)
        self.recording = False

        base_line = self.m.vsync_lines[-2]
        reg = list(start_reg)
        pos_x = list(start_x)
        hm = list(start_hm)
        old = list(start_old)

        for rel in range(40):
            for clk, r, v in self.line_events.get(base_line + rel, []):
                self._apply(reg, pos_x, hm, clk, r, v, old=old)

        h = 192
        img = Image.new("RGB", (160, h))
        px = img.load()

        for y in range(h):
            abs_ln = base_line + 40 + y
            evs = self.line_events.get(abs_ln, [])
            ei = 0
            n_evs = len(evs)
            hmove_comb = False

            while ei < n_evs and evs[ei][0] < 68:
                clk, r, v = evs[ei]
                ei += 1
                if self._apply(reg, pos_x, hm, clk, r, v, old=old):
                    hmove_comb = True

            for sx in range(160):
                clk = 68 + sx
                while ei < n_evs and evs[ei][0] <= clk:
                    ec, r, v = evs[ei]
                    ei += 1
                    self._apply(reg, pos_x, hm, ec, r, v, old=old)

                if (reg[0x01] & 2) or (hmove_comb and sx < 8):
                    px[sx, y] = (0, 0, 0)
                    continue

                g0 = old[0] if (reg[0x25] & 1) else reg[0x1B]
                g1 = old[1] if (reg[0x26] & 1) else reg[0x1C]
                p0 = player_pixel(sx, pos_x[0], g0, reg[0x04], reg[0x0B])
                p1 = player_pixel(sx, pos_x[1], g1, reg[0x05], reg[0x0C])
                m0_w = 1 << ((reg[0x04] >> 4) & 3)
                m1_w = 1 << ((reg[0x05] >> 4) & 3)
                m0 = bool(reg[0x1D] & 2) and ((sx - pos_x[2]) % 160) < m0_w
                m1 = bool(reg[0x1E] & 2) and ((sx - pos_x[3]) % 160) < m1_w
                pf = pf_pixel(sx, reg[0x0D], reg[0x0E], reg[0x0F], bool(reg[0x0A] & 1))
                bl_w = 1 << ((reg[0x0A] >> 4) & 3)
                bl = bool(reg[0x1F] & 2) and ((sx - pos_x[4]) % 160) < bl_w

                if p0 or m0:
                    col = reg[0x06]
                elif p1 or m1:
                    col = reg[0x07]
                elif pf or bl:
                    col = reg[0x08]
                else:
                    col = reg[0x09]
                px[sx, y] = ntsc_rgb(col)

            while ei < n_evs:
                ec, r, v = evs[ei]
                ei += 1
                self._apply(reg, pos_x, hm, ec, r, v, old=old)

        return img.resize((640, h * 2), Image.Resampling.NEAREST)


def main():
    rom = os.path.join(BUILD, "lastspur.bin")
    sym = os.path.join(BUILD, "lastspur.sym")
    lab = labtest.Lab(rom, sym)
    tia = TiaRenderer(lab.m)

    # 1. Western Title
    lab.frames(10)
    tia.capture_frame(lab).save(os.path.join(BUILD, "shot_title.png"))

    # 2. Warm-Parchment Options
    lab.press("D")
    lab.press(fire=True)
    lab.frames(34)
    tia.capture_frame(lab).save(os.path.join(BUILD, "shot_options.png"))

    # 3. Start New Game -> Horizon Ride at Redwater
    lab.press("D")
    lab.press("D")
    lab.press(fire=True)
    lab.frames(30)
    tia.capture_frame(lab).save(os.path.join(BUILD, "shot_ride_dawn.png"))

    # Ride North 2 sectors so we have charted trail + open Colour Map!
    for _ in range(2):
        sp = (lab.z("px"), lab.z("py"))
        for _ in range(80):
            lab.frame(stick="U")
            if (lab.z("px"), lab.z("py")) != sp:
                break
        lab.frames(6)

    # 4. Colour Territory Map — TERRAIN overlay (move cursor to Pole Ten H-9 so F:RIDE shows!)
    lab.press(select=True)
    lab.frames(40)
    lab.press("U")
    lab.press("U")
    lab.frames(16)
    tia.capture_frame(lab).save(os.path.join(BUILD, "shot_map_terrain.png"))

    # 5. Colour Territory Map — WIRE overlay (8 copper telegraph spans + ivory towns!)
    lab.press(select=True)
    lab.frames(45)
    tia.capture_frame(lab).save(os.path.join(BUILD, "shot_map_wire.png"))

    # 6. Colour Territory Map — WATER overlay (vivid cyan water holes vs bone-white Salt Reach!)
    lab.press(select=True)
    lab.frames(45)
    tia.capture_frame(lab).save(os.path.join(BUILD, "shot_map_water.png"))

    # 7. Fresh game -> Enter Redwater Town Street (Day) + Buildings!
    lab.press(reset=True)
    lab.frames(10)
    lab.press("D")
    lab.press(fire=True)
    lab.frames(34)
    lab.press("D")
    lab.press("D")
    lab.press(fire=True)
    lab.frames(30)
    lab.press(fire=True)           # Enter Redwater Street!
    lab.frames(12)
    tia.capture_frame(lab).save(os.path.join(BUILD, "shot_street_day.png"))

    # 8. Ride to Depot (X=56), dismount, enter Depot!
    for _ in range(25):
        if lab.z("st_rx") >= 54:
            break
        lab.frame(stick="R")
    lab.press(fire=True)           # hitch at Depot
    lab.frames(6)
    lab.press("U")                 # enter Depot
    lab.frames(44)
    tia.capture_frame(lab).save(os.path.join(BUILD, "shot_bldg_depot.png"))

    # 9. Back out -> ride to Livery (X=132) -> enter Livery!
    lab.press(select=True)
    lab.frames(10)
    lab.press(fire=True)           # mount
    lab.frames(4)
    for _ in range(90):
        if lab.z("st_rx") >= 130:
            break
        lab.frame(stick="R")
    lab.press(fire=True)           # hitch at Livery
    lab.frames(6)
    lab.press("U")                 # enter Livery
    lab.frames(44)
    tia.capture_frame(lab).save(os.path.join(BUILD, "shot_bldg_livery.png"))

    # Helper: ride/walk reliably to exact doorway X
    def walk_to(target_x):
        for _ in range(220):
            rx = lab.z("st_rx")
            if abs(rx - target_x) <= 2:
                break
            lab.frame(stick="R" if rx < target_x else "L")
        lab.frames(6)

    # 10. M4: Saloon Outlaw Heist -> Sheriff local heat + witnesses readout!
    lab.press(select=True)         # Livery -> Street
    lab.frames(14)
    lab.press(fire=True)           # remount
    lab.frames(6)
    walk_to(18)                    # Saloon doorway
    lab.press(fire=True)           # hitch at Saloon
    lab.frames(8)
    lab.press("U")                 # enter Saloon
    lab.frames(44)
    lab.press("D")
    lab.frames(10)
    lab.press("D")                 # OUTLAW HEIST +$45 HOT
    lab.frames(10)
    lab.press(fire=True)           # commit heist -> $80, heat_wire=1!
    lab.frames(40)
    tia.capture_frame(lab).save(os.path.join(BUILD, "shot_bldg_heist.png"))
    lab.press(select=True)         # Saloon -> Street
    lab.frames(14)
    lab.press(fire=True)           # remount
    lab.frames(6)
    walk_to(92)                    # Sheriff doorway
    lab.press(fire=True)           # hitch at Sheriff
    lab.frames(8)
    lab.press("U")                 # enter Sheriff
    lab.frames(44)
    tia.capture_frame(lab).save(os.path.join(BUILD, "shot_bldg_sheriff.png"))

    # 11. M4: Buy Wire Cutters ($40) at Livery -> Depot WIRE SPURS -> Cut Span 0!
    lab.press(select=True)         # Sheriff -> Street
    lab.frames(14)
    lab.press(fire=True)           # remount
    lab.frames(6)
    walk_to(130)                   # Livery doorway
    lab.press(fire=True)
    lab.frames(8)
    lab.press("U")                 # enter Livery
    lab.frames(44)
    lab.press("D")
    lab.frames(10)
    lab.press("D")                 # item 2 = WIRE CUTTERS $40
    lab.frames(10)
    lab.press(fire=True)
    lab.frames(40)
    lab.press(select=True)         # Livery -> Street
    lab.frames(14)
    lab.press(fire=True)           # remount
    lab.frames(6)
    walk_to(52)                    # Depot doorway
    lab.press(fire=True)
    lab.frames(8)
    lab.press("U")                 # enter Depot
    lab.frames(44)
    lab.press("D")
    lab.frames(10)
    lab.press("D")                 # item 2 = WIRE SPURS (CUT/MEND)
    lab.frames(10)
    lab.press(fire=True)
    lab.frames(44)
    lab.press(fire=True)           # cut Span 0 (Redwater - East Spur)!
    lab.frames(44)
    tia.capture_frame(lab).save(os.path.join(BUILD, "shot_bldg_wire.png"))

    # 12. M4: Cut remaining 2 Redwater spans (Ironbridge, Brimstone) -> Town Street dead wire!
    lab.press("D")
    lab.frames(10)
    lab.press(fire=True)           # cut Span 1 (Ironbridge)
    lab.frames(40)
    lab.press("D")
    lab.frames(10)
    lab.press(fire=True)           # cut Span 4 (Brimstone)
    lab.frames(40)
    lab.press(select=True)         # Wire Spurs -> Depot
    lab.frames(16)
    lab.press(select=True)         # Depot -> Street (overhead copper wire GONE!)
    lab.frames(18)
    tia.capture_frame(lab).save(os.path.join(BUILD, "shot_street_deadwire.png"))

    # 14. M5: Saloon Talk -> Marshal Contract Card (Room 7) -> High Noon Showdown (Room 6)!
    lab.press(fire=True)           # remount
    lab.frames(6)
    walk_to(18)                    # Saloon doorway
    lab.press(fire=True)
    lab.frames(8)
    lab.press("U")                 # enter Saloon
    lab.frames(46)
    for _ in range(3):
        lab.press("D")
        lab.frames(8)              # item 3 = TALK: MARSHAL <L/R>
    lab.press(fire=True)           # open Room 7 Marshal Contract card!
    lab.frames(48)
    tia.capture_frame(lab).save(os.path.join(BUILD, "shot_card_marshal.png"))

    # 15. M5: Launch Room 6 Showdown -> capture real twitch tell (gleaming eyes + steel glint)!
    lab.press(fire=True)           # DRAW IRON! (GUNHAND) -> Room 6!
    lab.frames(12)
    lab.press(fire=True)           # start standoff
    for _ in range(280):
        lab.frame()
        if lab.z("sh_state") == 2:
            break
    lab.frames(3)                  # mid-glint on opponent's real twitch!
    tia.capture_frame(lab).save(os.path.join(BUILD, "shot_show_twitch.png"))

    # 16. M5: Lightning Draw -> capture victorious gunslinger + LIGHTNING! mint-gold banner!
    lab.press(fire=True)           # LIGHTNING draw!
    lab.frames(10)
    tia.capture_frame(lab).save(os.path.join(BUILD, "shot_show_win.png"))

    # 17-21. M6: Illustrated Cut Scenes (WP1 Depot, WP2 Pole Ten, WP8 Valley Choice, Ending A & Ending B)!
    def cap_scene(scene_id, fname, sel_pull=False):
        lab.m.e3ram[1][0x61] = scene_id     # ST_SCENE_ID
        lab.m.e3ram[1][0x62] = 3            # ST_SCENE_RET = ROOM_RIDE
        lab.m.ram[lab.sym["nextroom"] - 0x80] = 8
        lab.frames(14)                      # wait past RAM_PIC clear + StoryInit!
        for _ in range(90):
            lab.frame()
            if lab.z("room") == 8 and lab.z("sc_row") == 48 and lab.z("sc_tstep") == 8:
                break
        if sel_pull:
            lab.press("R")
            lab.frames(14)
        lab.frames(4)
        tia.capture_frame(lab).save(os.path.join(BUILD, fname))

    cap_scene(0, "shot_story_wp1.png")
    cap_scene(1, "shot_story_wp2.png")
    cap_scene(7, "shot_story_wp8.png")
    cap_scene(8, "shot_story_end_splice.png")
    cap_scene(9, "shot_story_end_pull.png")

    # 22-23. M7: 80-bit / 25-digit Trail Log Save & Load screens (Room 9)!
    lab.m.e3ram[1][0x64] = 0                # ST_LOG_MODE = 0 (Save)
    lab.m.e3ram[1][0x65] = 3                # ST_LOG_RET = ROOM_RIDE
    lab.m.ram[lab.sym["nextroom"] - 0x80] = 9
    lab.frames(100)                         # wait for Div10 + full 96x80 render
    tia.capture_frame(lab).save(os.path.join(BUILD, "shot_trail_save.png"))

    lab.m.e3ram[1][0x64] = 1                # ST_LOG_MODE = 1 (Load)
    lab.m.e3ram[1][0x65] = 1                # ST_LOG_RET = ROOM_OPTS
    lab.m.ram[lab.sym["nextroom"] - 0x80] = 9
    lab.frames(56)
    for d in (0, 3, 1, 4, 9, 1, 3):
        for _ in range(d):
            lab.press("U")
            lab.frames(4)
        lab.press("R")
        lab.frames(6)
    lab.frames(28)
    tia.capture_frame(lab).save(os.path.join(BUILD, "shot_trail_load.png"))

    # 24. M7: SaveKey / AtariVox Port 2 status screen!
    lab.m.e3ram[1][0x64] = 2                # ST_LOG_MODE = 2 (SaveKey Save)
    lab.m.e3ram[1][0x65] = 3                # ST_LOG_RET = ROOM_RIDE
    lab.m.ram[lab.sym["nextroom"] - 0x80] = 9
    lab.frames(65)                          # probes Port 2 -> renders SaveKey screen
    tia.capture_frame(lab).save(os.path.join(BUILD, "shot_savekey.png"))

    print("Captured 24 M2..M7 screenshots in build/ (bad_frames:", len(lab.bad_frames), ")")


if __name__ == "__main__":
    main()
