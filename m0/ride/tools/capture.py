#!/usr/bin/env python3
"""Cycle-accurate NTSC TIA visual renderer & GIF/PNG capture for M0-1 (The Horizon Ride).

Hooks kit/tools/vcs.py's on_tia callback and sweeps every colour clock (0..227)
across the 192 visible scanlines (lines 40..231), modelling mid-scanline PF/GRP/
COLU updates, RESP/HMOVE positioning, HMOVE left-edge blanking combs, NUSIZ
player stretching (1x/2x/4x), reflected vs non-reflected PF, ball width, and
standard NTSC 2600 colours.

Produces:
  - build/shot_noon_mesa.png      Noon sky, Red Rock Mesa approached to Close
  - build/shot_sunset_smoke.png   Sunset sky, Camp Smoke Plume + Water Tower
  - build/shot_dusk_tower.png     Deep sunset, Redwater Water Tower
  - build/shot_night_camp.png     Starry night, Moon, Campfire & Seated Rider
  - ride.gif                      Animated showcase (panning, approach, sunset, camp)
"""
import os
import sys
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "..", "..", "kit", "tools"))
import vcs  # noqa: E402

BUILD = os.path.join(HERE, "..", "build")
ROOT = os.path.join(HERE, "..")

# Standard Stella NTSC 128-colour palette (hue 0..15, luma 0..7 -> RGB)
NTSC_PALETTE = [
    # 0x: greys
    (0,0,0),(26,26,26),(57,57,57),(91,91,91),(126,126,126),(162,162,162),(199,199,199),(237,237,237),
    # 1x: gold / yellow
    (25,2,0),(58,31,0),(93,65,0),(130,100,0),(167,138,0),(205,176,34),(242,214,88),(255,248,148),
    # 2x: amber / orange
    (55,0,0),(94,20,0),(133,52,0),(171,86,0),(209,122,22),(245,159,64),(255,196,112),(255,232,166),
    # 3x: terracotta / red-orange
    (71,0,0),(115,10,0),(158,39,10),(198,72,38),(236,108,72),(255,146,110),(255,184,150),(255,222,192),
    # 4x: crimson / red
    (68,0,8),(115,0,34),(161,24,62),(204,56,94),(242,92,130),(255,132,168),(255,172,204),(255,212,236),
    # 5x: magenta / plum
    (45,0,48),(91,0,86),(137,18,124),(181,50,162),(221,88,198),(255,128,232),(255,170,255),(255,212,255),
    # 6x: purple / indigo
    (16,0,82),(53,0,126),(94,22,168),(136,56,208),(178,94,242),(218,136,255),(252,178,255),(255,220,255),
    # 7x: blue-indigo
    (0,0,96),(20,16,144),(52,48,190),(88,84,232),(128,124,255),(168,164,255),(208,204,255),(244,240,255),
    # 8x: royal blue
    (0,0,84),(0,32,134),(20,70,182),(50,110,226),(86,150,255),(126,190,255),(168,226,255),(212,252,255),
    # 9x: sky blue
    (0,14,56),(0,50,104),(0,90,152),(24,132,198),(58,174,238),(98,214,255),(142,246,255),(190,255,255),
    # Ax: cyan / turquoise
    (0,28,24),(0,64,66),(0,104,112),(16,146,158),(48,188,200),(88,228,238),(134,255,255),(184,255,255),
    # Bx: blue-green
    (0,36,0),(0,72,28),(0,112,68),(24,154,112),(60,196,154),(102,234,196),(148,255,232),(196,255,255),
    # Cx: green
    (0,36,0),(0,72,0),(24,112,24),(58,154,58),(96,196,96),(138,234,138),(182,255,180),(224,255,220),
    # Dx: olive / sage
    (0,30,0),(32,66,0),(68,104,0),(106,144,24),(146,184,60),(186,222,102),(224,255,148),(252,255,196),
    # Ex: khaki / desert tan
    (16,22,0),(54,54,0),(94,90,0),(134,128,16),(176,166,52),(216,204,94),(252,240,140),(255,255,190),
    # Fx: sandy ochre
    (36,12,0),(76,40,0),(116,74,0),(158,110,14),(198,148,50),(236,186,92),(255,224,138),(255,252,188),
]


def ntsc_rgb(col):
    return NTSC_PALETTE[(col >> 1) & 0x7F]


class TiaRenderer:
    """Renders 160x192 NTSC frames from exact vcs.py TIA register writes."""

    def __init__(self, machine):
        self.m = machine
        self.reg = [0] * 0x30
        self.x = [0, 0, 0, 0, 0]  # P0, P1, M0, M1, BL (0..159)
        self.hm = [0, 0, 0, 0, 0]
        self.line_events = {}     # abs_line -> list of (clk, r, v)
        self.hmove_lines = set()
        self.recording = False
        machine.on_tia = self.on_tia

    def on_tia(self, line, landing, r, v, pc):
        # Always track positions & registers even when not recording a frame!
        clk = landing * 3
        if self.recording:
            self.line_events.setdefault(line, []).append((clk, r, v))
        self._apply_pos(line, clk, r, v)

    def _apply_pos(self, line, clk, r, v):
        if 0x10 <= r <= 0x14:  # RESP0..RESBL
            idx = r - 0x10
            delay = 5 if idx < 2 else 4
            if clk < 68:
                pos = 3 if idx < 2 else 2
            else:
                pos = (clk - 68 + delay) % 160
            self.x[idx] = pos
        elif 0x20 <= r <= 0x24:  # HMP0..HMBL
            idx = r - 0x20
            s = (v >> 4) & 0x0F
            if s >= 8:
                s -= 16
            self.hm[idx] = s
        elif r == 0x2A:  # HMOVE
            for i in range(5):
                self.x[i] = (self.x[i] - self.hm[i]) % 160
            if self.recording:
                self.hmove_lines.add(line)
        elif r == 0x2B:  # HMCLR
            self.hm = [0, 0, 0, 0, 0]
        else:
            self.reg[r] = v

    def capture_frame(self, run, **inputs):
        """Step one frame and return a 320x192 RGB PIL Image (2x horizontal)."""
        self.line_events.clear()
        self.hmove_lines.clear()
        # Snapshot register state at start of frame
        start_reg = list(self.reg)
        start_x = list(self.x)
        start_hm = list(self.hm)

        self.recording = True
        run.frame(**inputs)
        self.recording = False

        # Re-simulate line by line across visible lines (40..231 relative to VSYNC)
        base_line = self.m.vsync_lines[-2]
        reg = list(start_reg)
        pos_x = list(start_x)
        hm = list(start_hm)

        # Replay pre-visible lines (0..39) to get exact state at line 40
        for rel in range(40):
            for clk, r, v in self.line_events.get(base_line + rel, []):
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
                elif r == 0x2B:
                    hm = [0, 0, 0, 0, 0]
                else:
                    reg[r] = v

        img = Image.new("RGB", (160, 192))
        px = img.load()

        for y in range(192):
            abs_ln = base_line + 40 + y
            evs = self.line_events.get(abs_ln, [])
            ei = 0
            n_evs = len(evs)
            hmove_comb = False

            # Apply HBLANK events (clk < 68)
            while ei < n_evs and evs[ei][0] < 68:
                clk, r, v = evs[ei]
                ei += 1
                if 0x10 <= r <= 0x14:
                    idx = r - 0x10
                    pos_x[idx] = 3 if idx < 2 else 2
                elif 0x20 <= r <= 0x24:
                    idx = r - 0x20
                    s = (v >> 4) & 0x0F
                    hm[idx] = s - 16 if s >= 8 else s
                elif r == 0x2A:
                    for i in range(5):
                        pos_x[i] = (pos_x[i] - hm[i]) % 160
                    hmove_comb = True
                elif r == 0x2B:
                    hm = [0, 0, 0, 0, 0]
                else:
                    reg[r] = v

            # Sweep visible clocks 68..227 (x = 0..159)
            for sx in range(160):
                clk = 68 + sx
                while ei < n_evs and evs[ei][0] <= clk:
                    ec, r, v = evs[ei]
                    ei += 1
                    if 0x10 <= r <= 0x14:
                        idx = r - 0x10
                        delay = 5 if idx < 2 else 4
                        pos_x[idx] = (ec - 68 + delay) % 160
                    elif 0x20 <= r <= 0x24:
                        idx = r - 0x20
                        s = (v >> 4) & 0x0F
                        hm[idx] = s - 16 if s >= 8 else s
                    elif r == 0x2A:
                        for i in range(5):
                            pos_x[i] = (pos_x[i] - hm[i]) % 160
                    elif r == 0x2B:
                        hm = [0, 0, 0, 0, 0]
                    else:
                        reg[r] = v

                if (reg[0x01] & 2) or (hmove_comb and sx < 8):
                    px[sx, y] = (0, 0, 0)
                    continue

                # Determine Playfield pixel
                pf_col = sx // 4  # 0..39
                ref = reg[0x0A] & 1
                if pf_col < 20:
                    c = pf_col
                else:
                    c = (39 - pf_col) if ref else (pf_col - 20)
                if c < 4:
                    pf_on = (reg[0x0D] >> (4 + c)) & 1
                elif c < 12:
                    pf_on = (reg[0x0E] >> (11 - c)) & 1
                else:
                    pf_on = (reg[0x0F] >> (c - 12)) & 1

                # Ball
                bl_w = 1 << ((reg[0x0A] >> 4) & 3)
                bl_on = bool(reg[0x1F] & 2) and (0 <= (sx - pos_x[4]) % 160 < bl_w)

                # Missiles
                m0_w = 1 << ((reg[0x04] >> 4) & 3)
                m1_w = 1 << ((reg[0x05] >> 4) & 3)
                m0_on = bool(reg[0x1D] & 2) and (0 <= (sx - pos_x[2]) % 160 < m0_w)
                m1_on = bool(reg[0x1E] & 2) and (0 <= (sx - pos_x[3]) % 160 < m1_w)

                # Players (supports 1x, 2x, 4x via NUSIZ low 3 bits)
                p0_on = False
                g0 = reg[0x1B]
                if g0:
                    ns0 = reg[0x04] & 7
                    scale0 = 4 if ns0 == 7 else (2 if ns0 == 5 else 1)
                    dx = (sx - pos_x[0]) % 160
                    if dx < 8 * scale0:
                        bit = dx // scale0
                        p0_on = bool((g0 >> (7 - bit)) & 1)

                p1_on = False
                g1 = reg[0x1C]
                if g1:
                    ns1 = reg[0x05] & 7
                    scale1 = 4 if ns1 == 7 else (2 if ns1 == 5 else 1)
                    dx = (sx - pos_x[1]) % 160
                    if dx < 8 * scale1:
                        bit = dx // scale1
                        p1_on = bool((g1 >> (7 - bit)) & 1)

                # TIA priority (normal: P0/M0 > P1/M1 > PF/BL > BK; PF prio if CTRLPF bit 2)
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

        # Scale to authentic 320x192 aspect (2x horizontal)
        return img.resize((320, 192), Image.NEAREST)


def main():
    sym = vcs.symbols(os.path.join(BUILD, "ride.sym"))
    rom = open(os.path.join(BUILD, "ride.bin"), "rb").read()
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

    # 1. Start at Noon, pan right onto Red Rock Mesa (az=0), ride forward until Close!
    step(10, record_every=5, stick="R")
    step(100, record_every=6, stick="U")
    shot_noon = tia.capture_frame(run)
    shot_noon.save(os.path.join(BUILD, "shot_noon_mesa.png"))
    print(f"saved shot_noon_mesa.png (az={z('az')} tod={z('sky_idx')} app0={run.m.ram[sym['approach']&0x7F]})")

    # 2. Step time of day to Sunset (tod=5), pan right to Camp Smoke Plume (az=85) & approach!
    for _ in range(5):
        step(2, select=True)
        step(2)
    step(85, record_every=5, stick="R")
    step(70, record_every=6, stick="U")
    shot_sunset = tia.capture_frame(run)
    shot_sunset.save(os.path.join(BUILD, "shot_sunset_smoke.png"))
    print(f"saved shot_sunset_smoke.png (az={z('az')} tod={z('sky_idx')})")

    # 3. Step to Deep Sunset (tod=6), pan right to Water Tower (az=171) & approach!
    step(2, select=True)
    step(2)
    step(86, record_every=5, stick="R")
    step(80, record_every=6, stick="U")
    shot_tower = tia.capture_frame(run)
    shot_tower.save(os.path.join(BUILD, "shot_dusk_tower.png"))
    print(f"saved shot_dusk_tower.png (az={z('az')} tod={z('sky_idx')})")

    # 4. Step to Starry Night (tod=9), pan back to Mesa + Moon, toggle Camp (Fire)!
    for _ in range(10):
        if z("sky_idx") == 9:
            break
        step(2, select=True)
        step(2)
    step(85, record_every=8, stick="R")
    step(2, fire=True)
    step(2)
    step(36, record_every=4)  # Watch crackling campfire under stars & moon!
    shot_camp = tia.capture_frame(run)
    shot_camp.save(os.path.join(BUILD, "shot_night_camp.png"))
    print(f"saved shot_night_camp.png (az={z('az')} tod={z('sky_idx')} camp={z('camp')})")

    # Save animated GIF at ~12fps (80ms per frame)
    gif_path = os.path.join(ROOT, "ride.gif")
    gif_frames[0].save(
        gif_path,
        save_all=True,
        append_images=gif_frames[1:],
        duration=80,
        loop=0,
        optimize=True,
    )
    print(f"saved {gif_path} ({len(gif_frames)} frames)")


if __name__ == "__main__":
    main()
