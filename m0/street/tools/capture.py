#!/usr/bin/env python3
"""Cycle-accurate NTSC TIA renderer & GIF/PNG capture for M0-2 (Redwater Main Street).

Extends the M0-1 TIA logger with full support for:
  - REFP0 / REFP1 horizontal sprite reflection
  - VDELP0 / VDELP1 vertical delay latches (cross-latched GRP0_old / GRP1_old)
  - NUSIZ0 / NUSIZ1 = 3 (3 copies close, 16 clocks apart — 48-pixel text trick!)
  - Mid-scanline COLUPF splits & asymmetrical PF0/PF1/PF2 updates

Produces:
  - build/shot_noon_ride.png      Noon sky, riding mounted past Saloon & Depot
  - build/shot_dismount_door.png  Noon, hitched horse + walking rider at lit Depot door
  - build/shot_sunset_in_door.png Sunset sky, stepped inside Sheriff's Office ("IN SHERIFF")
  - build/shot_night_street.png   Starry night, glowing amber windows & blinking Depot Morse lamp
  - street.gif                    Animated showcase (riding, hitching, walking, entering door, sunset/night)
"""
import os
import sys
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "..", "..", "kit", "tools"))
import vcs  # noqa: E402

BUILD = os.path.join(HERE, "..", "build")
ROOT = os.path.join(HERE, "..")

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
    """Test if player pixel is lit at screen x (handles 1x/2x/4x, 3 copies close, REFP)."""
    if not grp:
        return False
    mode = nusiz & 7
    if mode == 3:  # 3 copies close (offsets 0, 16, 32)
        offsets = (0, 16, 32)
        scale = 1
    elif mode == 5:
        offsets = (0,)
        scale = 2
    elif mode == 7:
        offsets = (0,)
        scale = 4
    else:
        offsets = (0,)
        scale = 1
    w = 8 * scale
    for off in offsets:
        dx = (sx - (px_pos + off)) % 160
        if dx < w:
            bit = dx // scale
            if ref & 8:
                return bool((grp >> bit) & 1)
            return bool((grp >> (7 - bit)) & 1)
    return False


class TiaRenderer:
    def __init__(self, machine):
        self.m = machine
        self.reg = [0] * 0x30
        self.grp0_old = 0
        self.grp1_old = 0
        self.x = [0, 0, 0, 0, 0]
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
            for i in range(5):
                pos_x[i] = (pos_x[i] - hm[i]) % 160
            return True
        elif r == 0x2B:
            for i in range(5):
                hm[i] = 0
        else:
            if r == 0x1B:  # GRP0 write latches GRP1 -> GRP1_old
                if track_old:
                    self.grp1_old = reg[0x1C]
                elif old is not None:
                    old[1] = reg[0x1C]
            elif r == 0x1C:  # GRP1 write latches GRP0 -> GRP0_old
                if track_old:
                    self.grp0_old = reg[0x1B]
                elif old is not None:
                    old[0] = reg[0x1B]
            reg[r] = v
        return False

    def capture_frame(self, run, **inputs):
        self.line_events.clear()
        start_reg = list(self.reg)
        start_x = list(self.x)
        start_hm = list(self.hm)
        start_old = [self.grp0_old, self.grp1_old]

        self.recording = True
        run.frame(**inputs)
        self.recording = False

        base_line = self.m.vsync_lines[-2]
        reg = list(start_reg)
        pos_x = list(start_x)
        hm = list(start_hm)
        old = list(start_old)

        for rel in range(40):
            for clk, r, v in self.line_events.get(base_line + rel, []):
                self._apply(reg, pos_x, hm, clk, r, v, old=old)

        img = Image.new("RGB", (160, 192))
        px = img.load()

        for y in range(192):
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

                pf_col = sx // 4
                ref = reg[0x0A] & 1
                c = pf_col if pf_col < 20 else ((39 - pf_col) if ref else (pf_col - 20))
                if c < 4:
                    pf_on = (reg[0x0D] >> (4 + c)) & 1
                elif c < 12:
                    pf_on = (reg[0x0E] >> (11 - c)) & 1
                else:
                    pf_on = (reg[0x0F] >> (c - 12)) & 1

                bl_w = 1 << ((reg[0x0A] >> 4) & 3)
                bl_on = bool(reg[0x1F] & 2) and (0 <= (sx - pos_x[4]) % 160 < bl_w)
                m0_w = 1 << ((reg[0x04] >> 4) & 3)
                m1_w = 1 << ((reg[0x05] >> 4) & 3)
                m0_on = bool(reg[0x1D] & 2) and (0 <= (sx - pos_x[2]) % 160 < m0_w)
                m1_on = bool(reg[0x1E] & 2) and (0 <= (sx - pos_x[3]) % 160 < m1_w)

                g0 = old[0] if (reg[0x25] & 1) else reg[0x1B]
                g1 = old[1] if (reg[0x26] & 1) else reg[0x1C]
                p0_on = player_pixel(sx, pos_x[0], g0, reg[0x04], reg[0x0B])
                p1_on = player_pixel(sx, pos_x[1], g1, reg[0x05], reg[0x0C])

                pf_prio = bool(reg[0x0A] & 4)
                if pf_prio and (pf_on or bl_on):
                    col = reg[0x08]
                elif p0_on or m0_on:
                    col = reg[0x06]
                elif p1_on or m1_on:
                    col = reg[0x07]
                elif pf_on or bl_on:
                    col = reg[0x08]
                else:
                    col = reg[0x09]
                px[sx, y] = ntsc_rgb(col)

        return img.resize((320, 192), Image.NEAREST)


def main():
    sym = vcs.symbols(os.path.join(BUILD, "street.sym"))
    rom = open(os.path.join(BUILD, "street.bin"), "rb").read()
    run = vcs.Run(rom, sym)
    tia = TiaRenderer(run.m)
    z = lambda n: run.m.ram[sym[n] & 0x7F]

    gif_frames = []

    def step(n=1, record_every=0, **inputs):
        last = None
        for i in range(n):
            if record_every and (i % record_every == 0):
                last = tia.capture_frame(run, **inputs)
                gif_frames.append(last)
            else:
                run.frame(**inputs)
        return last

    # 1. Noon: ride mounted right from Saloon toward Depot
    step(20, record_every=4, stick="R")
    shot_ride = tia.capture_frame(run)
    shot_ride.save(os.path.join(BUILD, "shot_noon_ride.png"))
    print(f"saved shot_noon_ride.png (hx={z('horse_x')} banner={z('banner_id')})")

    # 2. Dismount & hitch horse in front of Depot, walk right slightly then align with Depot door!
    step(2, fire=True)
    step(2)
    step(20, record_every=5, stick="L")  # walk back to Depot door (X=56) while horse stays hitched!
    shot_dism = tia.capture_frame(run)
    shot_dism.save(os.path.join(BUILD, "shot_dismount_door.png"))
    print(f"saved shot_dismount_door.png (hx={z('horse_x')} rx={z('rider_x')} door={z('near_door')} banner={z('banner_id')})")

    # 3. Switch to Sunset (SELECT), walk right to Sheriff's Office (X=96) and step inside with Up!
    step(2, select=True)
    step(2)
    step(90, record_every=6, stick="R")
    step(2, stick="U")
    step(16, record_every=4)
    shot_in = tia.capture_frame(run)
    shot_in.save(os.path.join(BUILD, "shot_sunset_in_door.png"))
    print(f"saved shot_sunset_in_door.png (tod={z('tod')} in_door={z('in_door')} banner={z('banner_id')})")

    # 4. Step back out (Down), switch to Night (SELECT), walk toward Saloon under glowing windows & winking Depot lamp!
    step(2, stick="D")
    step(2)
    step(2, select=True)
    step(2)
    step(56, record_every=6, stick="L")
    # Capture a frame where Depot Morse lamp is ON
    for _ in range(20):
        step(1)
        if run.m.ram[sym["lamp_ptr"] & 0x7F] == (sym["LampOn38"] & 0xFF):
            break
    shot_night = tia.capture_frame(run)
    shot_night.save(os.path.join(BUILD, "shot_night_street.png"))
    gif_frames.extend([shot_night] * 4)
    print(f"saved shot_night_street.png (tod={z('tod')} rx={z('rider_x')} door={z('near_door')})")

    gif_path = os.path.join(ROOT, "street.gif")
    gif_frames[0].save(
        gif_path,
        save_all=True,
        append_images=gif_frames[1:],
        duration=85,
        loop=0,
        optimize=True,
    )
    print(f"saved {gif_path} ({len(gif_frames)} frames)")


if __name__ == "__main__":
    main()
