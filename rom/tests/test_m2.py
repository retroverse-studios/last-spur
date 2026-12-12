#!/usr/bin/env python3
"""M2 verification suite for Last Spur (32K 3E dual-mode ROM vs ../model/).

Drives build/lastspur.bin through the cycle-exact 6507/3E emulator (kit/tools/vcs.py)
and verifies:
  1. Room 0 (192-line Full-Colour Western Title): boots cleanly, toggles SET OUT / OPTIONS.
  2. Room 1 (96x80 Warm Ivory-Gold Options): seed editing + Scanlines/Flicker toggle
     via BOTH joystick/Fire AND Left Difficulty console switch.
  3. Room 3 (192-line Full-Colour Horizon Ride + 48px Solid Banner + Gauges):
     real sector-by-sector travel, panning, and camping matching model/game.py bit-for-bit.
  4. Room 2 (192-line Full-Colour Playfield Territory Map + Trail Ride):
     - Salt Reach + Basin + H-1 DecodeSector parity with model/basin.py
     - All 3 colour overlays (TERRAIN, WIRE 8/8 OK, WATER) + both 48px solid banners
     - Animated Trail Ride (quick travel) on Fire matching model/game.py:trail_ride bit-for-bit!
  5. Hardware timing: EVERY frame = exact 262 scanlines, 0 bad reads/writes, stack clear.
"""
import os
import sys

ROM_DIR = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
ROOT = os.path.abspath(os.path.join(ROM_DIR, ".."))
sys.path.insert(0, ROOT)
sys.path.insert(0, os.path.join(ROOT, "kit", "tools"))

import labtest  # noqa: E402
import make_font  # noqa: E402
from model import basin as B  # noqa: E402
from model import game as G  # noqa: E402

FONT = make_font.G
BIOME_IDX = {b: i for i, b in enumerate(B.BIOMES)}
WATER_IDX = {w: i for i, w in enumerate(B.WATERS)}

FONT_KEY = {
    tuple(sum(1 << (2 - i) for i, ch in enumerate(r) if ch == "#") for r in rows): c
    for c, rows in FONT.items()
}


def pack_model_attr(sec):
    bio = BIOME_IDX[sec.biome]
    wat = WATER_IDX[sec.water]
    return (sec.encounter << 6) | (sec.hazard << 4) | (wat << 2) | bio


def decode_ban48_bytes(buf30):
    out = ""
    for pair in range(6):
        c0_rows, c1_rows = [], []
        for r in range(4, -1, -1):
            b = buf30[pair * 5 + r]
            c0_rows.append((b >> 4) >> 1)
            c1_rows.append((b & 0x0F) >> 1)
        out += FONT_KEY.get(tuple(c0_rows), "?") + FONT_KEY.get(tuple(c1_rows), "?")
    return out


def decode_ban1(lab):
    base = lab.sym["ban_buf"] & 0x7F
    return decode_ban48_bytes(lab.m.ram[base:base + 30])


def decode_ban2_ram(lab):
    off = lab.sym["MAP_BAN2"] & 0x3FF
    return decode_ban48_bytes(lab.m.e3ram[0][off:off + 30])


def count_map_grid_bits(lab):
    grid = lab.m.e3ram[0][0:160]
    return sum(bin(b).count("1") for b in grid)


def main():
    rom = os.path.join(ROM_DIR, "build", "lastspur.bin")
    sym = os.path.join(ROM_DIR, "build", "lastspur.sym")
    lab = labtest.Lab(rom, sym)
    results = []

    # ------------------------------------------------------------------ 1. Western Title (Room 0)
    lab.frames(10)
    results.append((lab.z("room") == 0, f"boots in Room 0 (192-line Western Title), got {lab.z('room')}"))
    results.append((lab.z("flicker") == 0, f"power-on display is scanlines (flicker={lab.z('flicker')})"))

    lab.press("D")
    results.append((lab.z("ti_sel") == 1, f"Title cursor moved to OPTIONS (ti_sel={lab.z('ti_sel')})"))
    lab.press(fire=True)
    lab.frames(32)

    # ------------------------------------------------------------------ 2. Warm-Parchment Options (Room 1)
    results.append((lab.z("room") == 1, f"enters Room 1 (Warm-Parchment Options), got {lab.z('room')}"))
    h0 = lab.text(6, FONT).strip()
    o0 = lab.text(20, FONT).strip()
    o1 = lab.text(30, FONT).strip()
    results.append(("LAST SPUR OPTIONS" in h0 and "1879" in o0 and "SCANLINES" in o1,
                    f"Options screen OK ({h0!r} | {o0!r} | {o1!r})"))

    # Increment seed: $1879 -> $187A
    lab.press("R")
    lab.frames(16)
    seed_val = lab.z("seed") | (lab.z("seed", 1) << 8)
    results.append((seed_val == 0x187A, f"seed incremented via joystick to ${seed_val:04X}"))

    # Toggle Scanlines/Flicker via joystick, Fire, AND Left Difficulty switch!
    lab.press("D")
    lab.press("R")
    lab.frames(16)
    o1_flk = lab.text(30, FONT).strip()
    results.append((lab.z("flicker") == 1 and "FLICKER" in o1_flk,
                    f"Options toggles to 30Hz Flicker (flicker={lab.z('flicker')}, {o1_flk!r})"))
    lab.press(fire=True)
    lab.frames(16)
    o1_scn = lab.text(30, FONT).strip()
    results.append((lab.z("flicker") == 0 and "SCANLINES" in o1_scn,
                    f"Options toggles back to Scanlines (flicker={lab.z('flicker')}, {o1_scn!r})"))

    for _ in range(12):
        lines = lab.run.frame(left_a=True)
        if lines != 262:
            lab.bad_frames.append((lab.n, lines))
        lab.n += 1
    results.append((lab.z("flicker") == 1, f"Left Difficulty switch flips flicker to {lab.z('flicker')}"))
    lab.frames(12)
    results.append((lab.z("flicker") == 0, f"Left Difficulty switch flips flicker back to {lab.z('flicker')}"))

    # NEW GAME -> Room 3 (Horizon Ride)
    lab.press("D")
    lab.press(fire=True)
    lab.frames(30)

    # ------------------------------------------------------------------ 3. 192-Line Horizon Ride (Room 3)
    mg = G.Game(seed_val)
    results.append((lab.z("room") == 3, f"NEW GAME enters Room 3 (192-line Horizon Ride), got {lab.z('room')}"))
    results.append(((lab.z("px"), lab.z("py")) == mg.pos
                    and lab.z("day") == mg.day
                    and lab.z("tick") == mg.tick
                    and lab.z("water") == mg.water
                    and lab.z("stamina") == mg.stamina,
                    f"initial state matches model: pos=({lab.z('px')},{lab.z('py')}) "
                    f"D{lab.z('day')} T{lab.z('tick')} W{lab.z('water')} S{lab.z('stamina')}"))

    ban0 = decode_ban1(lab)
    results.append((ban0 == "H-13 REDWATR", f"Ride 48px solid banner OK: {ban0!r}"))

    # Ride North 4 sectors: H-13 -> H-9 (Pole Ten)
    step_ok = True
    step_err = ""
    for step_i in range(4):
        sp = (lab.z("px"), lab.z("py"))
        for _ in range(80):
            lab.frame(stick="U")
            if (lab.z("px"), lab.z("py")) != sp:
                break
        lab.frames(6)
        mg.move_step(0, -1, gallop=False)
        m_sec = mg.sector()
        exp_attr = pack_model_attr(m_sec)
        exp_lm = 0xFF if m_sec.landmark is None else m_sec.landmark.id
        if not (
            (lab.z("px"), lab.z("py")) == mg.pos
            and lab.z("day") == mg.day
            and lab.z("tick") == mg.tick
            and lab.z("water") == mg.water
            and lab.z("stamina") == mg.stamina
            and lab.z("sec_attr") == exp_attr
            and lab.z("sec_lm") == exp_lm
        ):
            step_ok = False
            step_err = f"step {step_i+1}: ROM=({lab.z('px')},{lab.z('py')}) vs MODEL={mg.pos}"
            break
    results.append((step_ok, "4-sector ride North (H-13 -> H-9 Pole Ten) matches model bit-for-bit"
                    + (f" ({step_err})" if step_err else "")))

    ban_pt = decode_ban1(lab)
    results.append((ban_pt == "H-9  POLE 10", f"Ride 48px banner shows Pole Ten: {ban_pt!r}"))

    # Make Camp (DOWN) at Pole Ten so we have full stamina & fresh day for Trail Ride test!
    lab.press("D")
    lab.frames(12)
    mg.make_camp(cold=False)
    ban_cmp = decode_ban1(lab)
    results.append((lab.z("day") == mg.day
                    and lab.z("tick") == mg.tick
                    and lab.z("water") == mg.water
                    and lab.z("stamina") == mg.stamina
                    and ban_cmp == "CAMPED  DAWN",
                    f"MakeCamp matches model (D{lab.z('day')} T{lab.z('tick')} W{lab.z('water')} S{lab.z('stamina')}, {ban_cmp!r})"))

    # ------------------------------------------------------------------ 4. Colour Playfield Map (Room 2)
    lab.press(select=True)
    lab.frames(40)
    results.append((lab.z("room") == 2, f"SELECT opens Room 2 (192-line Colour Map), got {lab.z('room')}"))
    bits_terr = count_map_grid_bits(lab)
    mb1 = decode_ban1(lab)
    mb2 = decode_ban2_ram(lab)
    results.append((bits_terr >= 16 and mb1 == "H-9  POLE 10" and "TERR" in mb2 and "F:BACK" in mb2,
                    f"Colour Map TERRAIN OK (bits={bits_terr}, B1={mb1!r}, B2={mb2!r})"))

    # Walk cursor north into Salt Reach + H-1 and verify DecodeSector bit-for-bit parity!
    parity_ok = True
    parity_err = ""
    for _ in range(8):
        lab.press("U")
        lab.frames(12)
        cx, cy = lab.z("curx"), lab.z("cury")
        m_sec = B.sector(seed_val, (cx, cy))
        exp_attr = pack_model_attr(m_sec)
        exp_lm = 0xFF if m_sec.landmark is None else m_sec.landmark.id
        if lab.z("sec_attr") != exp_attr or lab.z("sec_lm") != exp_lm:
            parity_ok = False
            parity_err = f"at ({cx},{cy}): ROM=${lab.z('sec_attr'):02X} vs ${exp_attr:02X}"
    results.append((parity_ok, "DecodeSector matches model/basin.py across Basin + Salt Reach + H-1"
                    + (f" ({parity_err})" if parity_err else "")))

    mb1_sr = decode_ban1(lab)
    results.append((mb1_sr == "H-1  SALTRCH", f"Uncharted Salt Reach 48px banner OK: {mb1_sr!r}"))

    # Cycle overlays: TERRAIN (0) -> WIRE (1) -> WATER (2) -> TERRAIN (0)
    lab.press(select=True)
    lab.frames(45)
    mb2_wire = decode_ban2_ram(lab)
    bits_wire = count_map_grid_bits(lab)
    results.append((lab.z("ovl") == 1 and "WIRE" in mb2_wire and "8/8 OK" in mb2_wire and bits_wire > bits_terr,
                    f"Colour Map WIRE overlay OK (bits={bits_wire}, B2={mb2_wire!r})"))

    lab.press(select=True)
    lab.frames(45)
    mb2_wat = decode_ban2_ram(lab)
    results.append((lab.z("ovl") == 2 and "WATR" in mb2_wat,
                    f"Colour Map WATER overlay OK (B2={mb2_wat!r})"))

    lab.press(select=True)
    lab.frames(40)

    # ------------------------------------------------------------------ 5. Trail Ride (Quick Travel!)
    # First test Trail Ride from Redwater (full water W04, S08!) -> East Spur L-13 (11, 12)!
    # Reset back to Ride at Pole Ten, or test both:
    #   (a) At Pole Ten with W00 -> Trail Ride stops immediately (low water check matches model!)
    #   (b) Start fresh game at Redwater (W04, S08) -> open Map -> cursor to East Spur (11, 12)
    #       -> Fire -> watches horse ride East across multiple sectors matching model/game.py!
    for _ in range(12):
        lab.press("D")
        lab.frames(6)
    lab.frames(12)
    mb1_rw = decode_ban1(lab)
    mb2_rw = decode_ban2_ram(lab)
    results.append((mb1_rw == "H-13 REDWATR" and "F:CAMP" in mb2_rw,
                    f"Low-water cursor on known town shows F:CAMP prompt (B1={mb1_rw!r}, B2={mb2_rw!r})"))

    # (a) Pressing Fire on F:CAMP makes camp right where player is and opens campfire screen!
    mg.make_camp(cold=False)
    lab.press(fire=True)
    for _ in range(60):
        lab.frame()
        if lab.z("room") == 3:
            break
    lab.frames(10)
    b_fc = decode_ban1(lab)
    results.append((lab.z("room") == 3
                    and (lab.z("px"), lab.z("py")) == mg.pos
                    and (lab.z("gflags") & 0x80) != 0
                    and lab.z("day") == mg.day and lab.z("tick") == mg.tick
                    and b_fc == "CAMPED  DAWN",
                    f"F:CAMP from Map camps in place matching model (D{lab.z('day')}/{mg.day}, {b_fc!r})"))
    # Pressing Fire again in Ride breaks camp straight to Dawn!
    lab.press(fire=True)
    lab.frames(8)
    b_bc = decode_ban1(lab)
    results.append(((lab.z("gflags") & 0x80) == 0 and b_bc == "H-9  POLE 10",
                    f"Fire breaks camp cleanly to Dawn ({b_bc!r})"))

    # (b) Full multi-sector Trail Ride! Reset -> Options -> NEW GAME (Redwater W04, S08) -> Map -> East Spur!
    lab.press(reset=True)
    lab.frames(10)
    lab.press("D")
    lab.press(fire=True)
    lab.frames(32)
    lab.press("D")
    lab.press("D")
    lab.press(fire=True)
    lab.frames(30)
    mg2 = G.Game(seed_val)
    # Open Colour Map at Redwater (7, 12) -> move cursor 4 cells East to East Spur (11, 12)!
    lab.press(select=True)
    lab.frames(40)
    for _ in range(4):
        lab.press("R")
        lab.frames(8)
    lab.frames(12)
    mb1_es = decode_ban1(lab)
    mb2_es = decode_ban2_ram(lab)
    results.append((mb1_es == "L-13 E. SPUR" and "F:RIDE" in mb2_es,
                    f"Cursor on East Spur shows Trail Ride (B1={mb1_es!r}, B2={mb2_es!r})"))
    # Press Fire -> animated multi-sector Trail Ride (visibly trots across the map!)
    mg2.trail_ride((11, 12))
    lab.press(fire=True)
    saw_riding = False
    visited = set()
    for _ in range(150):
        lab.frame()
        if lab.z("room") == 2:
            if decode_ban2_ram(lab) == "TRAIL RIDING":
                saw_riding = True
            visited.add((lab.z("px"), lab.z("py")))
        if lab.z("room") == 3:
            break
    lab.frames(8)
    results.append((saw_riding and (9, 12) in visited and (10, 12) in visited,
                    f"Trail Ride visibly animates on map (banner='TRAIL RIDING', visited={sorted(visited)})"))
    results.append((lab.z("room") == 3
                    and (lab.z("px"), lab.z("py")) == mg2.pos
                    and (lab.z("px"), lab.z("py")) != (7, 12)
                    and lab.z("day") == mg2.day
                    and lab.z("tick") == mg2.tick
                    and lab.z("water") == mg2.water
                    and lab.z("stamina") == mg2.stamina,
                    f"Multi-sector Trail Ride matches model bit-for-bit: "
                    f"pos=({lab.z('px')},{lab.z('py')}) vs {mg2.pos}, "
                    f"D{lab.z('day')}/{mg2.day} T{lab.z('tick')}/{mg2.tick} "
                    f"W{lab.z('water')}/{mg2.water} S{lab.z('stamina')}/{mg2.stamina}"))

    # ------------------------------------------------------------------ 6. Hardware Checks
    lab.finish(results)
    labtest.report(results)


if __name__ == "__main__":
    main()
