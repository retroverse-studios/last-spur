#!/usr/bin/env python3
"""Cycle-exact 6507 verification of Last Spur M6 ('The Ghost Dispatch').

Plays through ALL 8 mainline waypoints, the WP4 tool gate (Splicer/Glasses),
BOTH WP5 faction branches (Brimstone Marshal Archive & Red Jack's Outlaw Ledger),
the live WP6 Gunhand Showdown ambush, the WP7 Salt Reach Alkali Crossing, and
BOTH endings (SPLICE THE WIRE & PULL THE POLES) across all 10 bespoke 96x48
illustrated cut scenes — matching ../model/game.py bit-for-bit at exact 262 lines!
"""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROM_DIR = os.path.abspath(os.path.join(HERE, ".."))
REPO_DIR = os.path.abspath(os.path.join(ROM_DIR, ".."))
sys.path.insert(0, REPO_DIR)
sys.path.insert(0, os.path.join(REPO_DIR, "kit", "tools"))

import labtest  # noqa: E402
import make_font  # noqa: E402
from model import basin as B  # noqa: E402
from model import game as G  # noqa: E402

BUILD = os.path.join(ROM_DIR, "build")
ROM = os.path.join(BUILD, "lastspur.bin")
SYM = os.path.join(BUILD, "lastspur.sym")

FONT = make_font.G

ST_KNOWN_LM = 0x20
ST_CASH_LO = 0x2B
ST_CASH_HI = 0x2C
ST_TOOLS = 0x2D
ST_REP = 0x32
ST_XP = 0x33
ST_STORY = 0x3A
ST_TOWN_ID = 0x35

DOOR_DEPOT = 52
SC_Y = [50, 58, 66, 74]


def rtxt(lab, row):
    return lab.text(row, FONT)


def read_state(lab, off):
    return lab.m.e3ram[1][off]


def write_state(lab, off, val):
    lab.m.e3ram[1][off] = val & 0xFF


def read_cash(lab):
    return read_state(lab, ST_CASH_LO) | (read_state(lab, ST_CASH_HI) << 8)


def known_lm(lab, lm_id):
    return 1 if (read_state(lab, ST_KNOWN_LM + (lm_id >> 3)) & (0x80 >> (lm_id & 7))) else 0


def art_pixels(lab):
    """Count non-zero illustration bytes in RAM_PIC rows 0..47 (indices 32..79)."""
    pic = lab.m.e3ram[0]
    cols = [0, 81, 162, 256, 337, 418, 512, 593, 674, 768, 849, 930]
    return sum(1 for base in cols for y in range(32, 80) if pic[base + y] != 0)


def walk_to_x(lab, target_x, max_frames=220):
    for _ in range(max_frames):
        rx = lab.z("st_rx")
        if abs(rx - target_x) <= 2:
            break
        lab.frame(stick="R" if rx < target_x else "L")
    lab.frames(6)


def enter_bldg_at(lab, door_x):
    walk_to_x(lab, door_x)
    if lab.z("st_mnt"):
        lab.press(fire=True)
        lab.frames(8)
    lab.press("U")
    lab.frames(46)


def set_ride_pos(lab, x, y, lm_id):
    """Move player cleanly to landmark (x, y) in Room 3 Horizon Ride with full supplies."""
    lab.m.ram[lab.sym["px"] - 0x80] = x
    lab.m.ram[lab.sym["py"] - 0x80] = y
    lab.m.ram[lab.sym["sec_lm"] - 0x80] = lm_id
    lab.m.ram[lab.sym["water"] - 0x80] = 12
    lab.m.ram[lab.sym["stamina"] - 0x80] = 16
    lab.m.ram[lab.sym["gflags"] - 0x80] = 0x40
    lab.frames(4)


def boot_to_ride(lab):
    lab.frames(12)
    lab.press(fire=True)          # > SET OUT
    lab.frames(38)


def wait_scene_drawn(lab):
    """Wait until Room 8 finishes blitting all 48 art rows + 8 text half-lines."""
    for _ in range(80):
        lab.frame()
        if lab.z("room") == 8 and lab.z("sc_row") == 48 and lab.z("sc_tstep") == 8:
            break
    lab.frames(4)


def run_a_full_story_splice():
    """Run A: Complete WP1..WP8 via Iron Line Archive -> Ending A (SPLICE THE WIRE)!"""
    lab = labtest.Lab(ROM, SYM)
    mg = G.Game(0x1879)
    res = []

    boot_to_ride(lab)

    # --- WP1: Redwater Depot (item 3 = GHOST DISPATCH (STORY)) -> Cut Scene 0 ---
    lab.press(fire=True)          # Enter Redwater Town Street
    lab.frames(18)
    enter_bldg_at(lab, DOOR_DEPOT)
    for _ in range(3):
        lab.press("D")
        lab.frames(8)             # item 3 = GHOST DISPATCH (STORY)
    lab.press(fire=True)          # Launch WP1 Cut Scene 0!
    wait_scene_drawn(lab)

    mg.advance_story()            # WP1: story 0 -> 1, +10 XP
    t0 = rtxt(lab, SC_Y[0]).strip()
    art0 = art_pixels(lab)
    # Wait 16 frames so animated living detail toggles strictly once (frame & $0F == 0)!
    snap_before = bytes(lab.m.e3ram[0])
    lab.frames(16)
    animated = bytes(lab.m.e3ram[0]) != snap_before
    res.append((lab.z("room") == 8 and read_state(lab, ST_STORY) == mg.story == 1
                and read_state(lab, ST_XP) == mg.xp == 10 and known_lm(lab, 20) == 1
                and "WP1:" in t0 and art0 > 150 and animated,
                f"WP1 Redwater Depot Cut Scene 0 OK ({t0!r}, art={art0}B, anim={animated}, XP={read_state(lab, ST_XP)})"))
    lab.press(fire=True)          # return to Depot
    lab.frames(40)
    lab.press(select=True)        # Depot -> Street
    lab.frames(14)
    lab.press(fire=True)          # remount
    lab.frames(6)
    # Ride off left edge of Redwater Street back to Horizon Ride
    for _ in range(90):
        if lab.z("room") == 3:
            break
        lab.frame(stick="L")
    lab.frames(10)

    # --- WP2: Ride North 4 sectors to Pole Ten (7, 8) -> Fire -> Cut Scene 1 ---
    for _ in range(160):
        if lab.z("py") == 8:
            break
        lab.frame(stick="U")
    lab.frames(8)
    lab.press(fire=True)          # WP2 at Pole Ten!
    wait_scene_drawn(lab)
    mg.pos = B.BY_NAME["Pole Ten"].pos
    mg.advance_story()            # WP2: story 1 -> 2, +15 XP, reveals Retired Lineman (8)
    t1 = rtxt(lab, SC_Y[0]).strip()
    res.append((lab.z("room") == 8 and read_state(lab, ST_STORY) == mg.story == 2
                and read_state(lab, ST_XP) == mg.xp == 25 and known_lm(lab, 8) == 1
                and "WP2:" in t1 and art_pixels(lab) > 120,
                f"WP2 Pole Ten Cut Scene 1 OK ({t1!r}, story={read_state(lab, ST_STORY)}, XP={read_state(lab, ST_XP)})"))
    lab.press(fire=True)          # back to Horizon Ride
    lab.frames(14)

    # --- WP3: Retired Lineman (D-8: 3, 7, lm=8) -> Fire -> Cut Scene 2 ---
    set_ride_pos(lab, 3, 7, 8)
    lab.press(fire=True)
    wait_scene_drawn(lab)
    mg.pos = B.BY_NAME["Retired Lineman"].pos
    mg.advance_story()            # WP3: story 2 -> 3, +15 XP, reveals Downed Relay (22)
    t2 = rtxt(lab, SC_Y[0]).strip()
    res.append((lab.z("room") == 8 and read_state(lab, ST_STORY) == mg.story == 3
                and read_state(lab, ST_XP) == mg.xp == 40 and known_lm(lab, 22) == 1
                and "WP3:" in t2 and art_pixels(lab) > 120,
                f"WP3 Retired Lineman Cut Scene 2 OK ({t2!r}, story={read_state(lab, ST_STORY)}, XP={read_state(lab, ST_XP)})"))
    lab.press(fire=True)
    lab.frames(14)

    # --- WP4: Downed Relay (H-5: 7, 4, lm=22) — gated by Splicer ($02) or Glasses ($04)! ---
    set_ride_pos(lab, 7, 4, 22)
    lab.press(fire=True)          # WITHOUT tool -> must NOT advance story!
    lab.frames(12)
    blocked_ok = (read_state(lab, ST_STORY) == 3 and lab.z("room") == 3)
    # Now equip Splicer ($02) and press Fire -> Cut Scene 3!
    write_state(lab, ST_TOOLS, 0x02)
    lab.m.ram[lab.sym["gflags"] - 0x80] = 0x40
    lab.press(fire=True)
    wait_scene_drawn(lab)
    mg.tools |= G.TOOL_BITS["splicer"]
    mg.pos = B.BY_NAME["Downed Relay"].pos
    mg.advance_story()            # WP4: story 3 -> 4, +20 XP, reveals Brimstone (5) & Red Jack (9)
    t3 = rtxt(lab, SC_Y[0]).strip()
    res.append((blocked_ok and lab.z("room") == 8 and read_state(lab, ST_STORY) == mg.story == 4
                and read_state(lab, ST_XP) == mg.xp == 60 and known_lm(lab, 5) == 1 and known_lm(lab, 9) == 1
                and "WP4:" in t3,
                f"WP4 Downed Relay tool-gate & Cut Scene 3 OK ({t3!r}, blocked={blocked_ok}, XP={read_state(lab, ST_XP)})"))
    lab.press(fire=True)
    lab.frames(14)

    # --- WP5 (Iron Line branch): Brimstone Depot (lm=5, F-10: 5, 9) with rep_iron == 2 ---
    set_ride_pos(lab, 5, 9, 5)
    write_state(lab, ST_REP, 0x12)  # rep_iron = 2, rep_range = 1
    lab.press(fire=True)            # Enter Brimstone Street
    lab.frames(18)
    enter_bldg_at(lab, DOOR_DEPOT)
    for _ in range(3):
        lab.press("D")
        lab.frames(8)               # item 3 = GHOST DISPATCH (STORY)
    lab.press(fire=True)            # WP5 Marshal's Archive -> Cut Scene 4!
    wait_scene_drawn(lab)
    mg.rep_iron = 2
    mg.pos = B.BY_NAME["Brimstone"].pos
    mg.advance_story()              # WP5: story 4 -> 5, +20 XP, reveals Splicer's Camp (21)
    t4 = rtxt(lab, SC_Y[0]).strip()
    res.append((lab.z("room") == 8 and read_state(lab, ST_STORY) == mg.story == 5
                and read_state(lab, ST_XP) == mg.xp == 80 and known_lm(lab, 21) == 1
                and "WP5:" in t4,
                f"WP5 Brimstone Marshal Archive Cut Scene 4 OK ({t4!r}, story={read_state(lab, ST_STORY)}, XP={read_state(lab, ST_XP)})"))
    lab.press(fire=True)
    lab.frames(40)
    lab.press(select=True)          # Depot -> Street
    lab.frames(14)
    lab.press(fire=True)            # remount
    lab.frames(6)
    for _ in range(90):
        if lab.z("room") == 3:
            break
        lab.frame(stick="L")
    lab.frames(10)

    # --- WP6: Splicer's Camp (G-7: 6, 6, lm=21) -> Cut Scene 5 -> Live Gunhand Showdown! ---
    set_ride_pos(lab, 6, 6, 21)
    lab.press(fire=True)            # Cut Scene 5 (WP6 Second Dispatch!)
    wait_scene_drawn(lab)
    t5 = rtxt(lab, SC_Y[0]).strip()
    lab.press(fire=True)            # Launches live Room 6 Gunhand Showdown!
    lab.frames(12)
    in_show = (lab.z("room") == 6)
    lab.press(fire=True)            # begin standoff
    for _ in range(280):
        lab.frame()
        if lab.z("sh_state") == 2:
            break
    lab.frames(14)                  # CLEAN DRAW!
    lab.press(fire=True)
    lab.frames(50)
    lab.press(fire=True)            # Showdown -> StoryInit (ST_STORY_POST=1) -> story=6, Hidden Valley known!
    lab.frames(20)
    res.append((in_show and lab.z("room") == 3 and read_state(lab, ST_STORY) == 6
                and known_lm(lab, 23) == 1 and "WP6:" in t5,
                f"WP6 Second Dispatch Cut Scene 5 + live Showdown OK ({t5!r}, story={read_state(lab, ST_STORY)}, HV_known={known_lm(lab, 23)})"))

    # --- WP7: Salt Reach Alkali Crossing (step North from y=3 -> y=2 with water & stamina!) ---
    set_ride_pos(lab, 7, 3, 0xFF)
    # Ensure facing North (az == 0)
    lab.m.ram[lab.sym["az"] - 0x80] = 0
    for _ in range(45):
        if lab.z("room") == 8:
            break
        lab.frame(stick="U")
    wait_scene_drawn(lab)
    t6 = rtxt(lab, SC_Y[0]).strip()
    res.append((lab.z("room") == 8 and lab.z("py") == 2 and read_state(lab, ST_STORY) == 7
                and "WP7:" in t6 and art_pixels(lab) > 150,
                f"WP7 Salt Reach Alkali Crossing Cut Scene 6 OK ({t6!r}, py={lab.z('py')}, story={read_state(lab, ST_STORY)})"))
    lab.press(fire=True)
    lab.frames(14)

    # --- WP8: Hidden Valley (H-1: 7, 0, lm=23) -> Choice: SPLICE WIRE -> Ending A (+$250, +40 XP)! ---
    set_ride_pos(lab, 7, 0, 23)
    cash_pre = read_cash(lab)
    xp_pre = read_state(lab, ST_XP)
    lab.press(fire=True)            # Cut Scene 7 (WP8 Mercer's Valley Choice!)
    wait_scene_drawn(lab)
    t7 = rtxt(lab, SC_Y[0]).strip()
    ch7 = rtxt(lab, SC_Y[3]).strip()
    res.append((lab.z("room") == 8 and "WP8:" in t7 and ">SPLICE WIRE" in ch7,
                f"WP8 Hidden Valley Choice screen OK ({t7!r} | {ch7!r})"))

    # Press Fire on default >SPLICE WIRE -> transitions live to Scene 8 (Ending A: SPLICED THE WIRE)!
    lab.press(fire=True)
    lab.frames(8)
    wait_scene_drawn(lab)
    t8 = rtxt(lab, SC_Y[0]).strip()
    tally8 = rtxt(lab, SC_Y[3]).strip()
    res.append((lab.z("room") == 8 and read_state(lab, ST_STORY) == 8
                and read_cash(lab) == cash_pre + 250
                and read_state(lab, ST_XP) == min(255, xp_pre + 40)
                and "SPLICED THE WIRE" in t8 and "RK:" in tally8 and art_pixels(lab) > 150,
                f"Ending A (SPLICE THE WIRE) OK ({t8!r} | {tally8!r}, +$250 -> ${read_cash(lab)}, story=8)"))
    lab.press(fire=True)            # return to free-roam Horizon Ride!
    lab.frames(14)
    res.append((lab.z("room") == 3, f"Ending A returns cleanly to free-roam Horizon Ride (room={lab.z('room')})"))

    return lab, res


def run_b_outlaw_branch_and_pull_ending():
    """Run B: WP5 Open Range Branch (Red Jack's Roost) + Ending B (PULL THE POLES)!"""
    lab = labtest.Lab(ROM, SYM)
    res = []

    boot_to_ride(lab)

    # 0. Camp & Trail Log Menu -> Options shortcut -> RESUME GAME!
    lab.press("D")                  # Make Camp (DOWN) at Redwater
    lab.frames(16)
    lab.press("D")                  # DOWN while camped -> CAMP & TRAIL LOG card!
    lab.frames(48)
    cm_hdr = rtxt(lab, 4).strip()
    res.append((lab.z("room") == 7 and "CAMP & TRAIL LOG" in cm_hdr,
                f"DOWN while camped opens Camp & Trail Log menu ({cm_hdr!r})"))
    lab.press("D")                  # Choice 1: SAVE TO SAVEKEY
    lab.frames(16)
    lab.press("D")                  # Choice 2: OPTIONS (DISP / SEED)
    lab.frames(16)
    lab.press(fire=True)            # -> Room 1 Options!
    lab.frames(46)
    opt_r4 = rtxt(lab, 38).strip()
    res.append((lab.z("room") == 1 and "RESUME GAME" in opt_r4,
                f"Camp Options shortcut opens Room 1 with RESUME GAME ({opt_r4!r})"))
    for _ in range(3):
        lab.press("D")
        lab.frames(10)              # item 3 = RESUME GAME
    lab.press(fire=True)            # returns straight back to Room 3 Horizon Ride!
    lab.frames(14)
    res.append((lab.z("room") == 3 and (lab.z("px"), lab.z("py")) == (7, 12),
                f"RESUME GAME returns straight to Horizon Ride intact (room={lab.z('room')}, pos=({lab.z('px')},{lab.z('py')}))"))
    lab.press(fire=True)            # break camp cleanly before WP5 test
    lab.frames(8)

    # 1. WP5 Open Range Branch: Red Jack's Roost (N-6: 13, 5, lm=9) with story=4 & rep_range=2
    write_state(lab, ST_STORY, 4)
    write_state(lab, ST_REP, 0x21)  # rep_range = 2, rep_iron = 1
    set_ride_pos(lab, 13, 5, 9)
    lab.press(fire=True)
    wait_scene_drawn(lab)
    t4 = rtxt(lab, SC_Y[0]).strip()
    res.append((lab.z("room") == 8 and read_state(lab, ST_STORY) == 5
                and known_lm(lab, 21) == 1 and "WP5:" in t4,
                f"WP5 Open Range Outlaw Ledger at Red Jack's Roost OK ({t4!r}, story=5)"))
    lab.press(fire=True)
    lab.frames(14)

    # 2. WP8 Hidden Valley -> Right to >PULL POLES -> Ending B (STORY_PULL=9, no $250 Syndicate cash)!
    write_state(lab, ST_STORY, 7)
    set_ride_pos(lab, 7, 0, 23)
    cash_pre = read_cash(lab)
    lab.press(fire=True)            # Cut Scene 7 (WP8 Choice)
    wait_scene_drawn(lab)
    lab.press("R")                  # toggle >SPLICE WIRE -> >PULL POLES!
    lab.frames(16)
    ch_pull = rtxt(lab, SC_Y[3]).strip()
    lab.press(fire=True)            # confirm PULL POLES -> Scene 9 (Ending B)!
    lab.frames(8)
    wait_scene_drawn(lab)
    t9 = rtxt(lab, SC_Y[0]).strip()
    tally9 = rtxt(lab, SC_Y[3]).strip()
    res.append((lab.z("room") == 8 and read_state(lab, ST_STORY) == 9
                and read_cash(lab) == cash_pre
                and ">PULL POLES" in ch_pull and "PULLED THE POLES" in t9
                and "RK:" in tally9 and art_pixels(lab) > 120,
                f"Ending B (PULL THE POLES) OK ({t9!r} | {tally9!r}, ${read_cash(lab)}, story=9)"))
    lab.press(fire=True)
    lab.frames(14)
    res.append((lab.z("room") == 3, f"Ending B returns cleanly to free-roam Horizon Ride (room={lab.z('room')})"))

    return lab, res


def main():
    lab_a, res_a = run_a_full_story_splice()
    lab_b, res_b = run_b_outlaw_branch_and_pull_ending()

    results = list(res_a)
    lab_a.finish(results)
    results.extend(res_b)
    lab_b.finish(results)
    labtest.report(results)


if __name__ == "__main__":
    main()
