#!/usr/bin/env python3
"""Cycle-exact 6507 verification of Last Spur M3 (Town Street, Interiors & Economy).

Tests Room 4 (192-line Colour Town Street) and Room 5 (96x80 Warm-Parchment
Building Interiors: Saloon, Depot/Rail, Sheriff, Livery) bit-for-bit against
../model/game.py, verifying exact 262-line NTSC framing on every single frame!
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

GLYPHS = {}
for ch, rows in make_font.G.items():
    pat = tuple(sum((1 << (2 - x)) for x, c in enumerate(r) if c == "#") for r in rows)
    GLYPHS[pat] = ch

FONT = make_font.G


def rtxt(lab, row):
    return lab.text(row, FONT)


def decode_ban(lab):
    base = lab.sym["ban_buf"] - 0x80
    out = []
    for c in range(6):
        col = [lab.m.ram[base + c * 5 + r] for r in range(4, -1, -1)]
        lpat = tuple((b >> 5) & 7 for b in col)
        rpat = tuple((b >> 1) & 7 for b in col)
        out.append(GLYPHS.get(lpat, "?"))
        out.append(GLYPHS.get(rpat, "?"))
    return "".join(out)


def read_state(lab, off):
    return lab.m.e3ram[1][off]


def read_cash(lab):
    return read_state(lab, 0x2B) | (read_state(lab, 0x2C) << 8)


def walk_to_x(lab, target_x, max_frames=220):
    for _ in range(max_frames):
        rx = lab.z("st_rx")
        if abs(rx - target_x) <= 2:
            break
        stick = "R" if rx < target_x else "L"
        lab.frame(stick=stick)
    lab.frames(6)


def main():
    lab = labtest.Lab(ROM, SYM)
    results = []

    # ------------------------------------------------------------------ 1. Start Game -> Discoverable Town Entry!
    lab.frames(12)
    lab.press(fire=True)           # > SET OUT
    lab.frames(35)
    mg = G.Game(0x1879)
    results.append((lab.z("room") == 3 and (lab.z("px"), lab.z("py")) == (7, 12),
                    f"Started in Horizon Ride at Redwater (room={lab.z('room')})"))

    # Confirm Horizon Ride panning Left shows live "HEAD: WEST  " in the 48px banner!
    for _ in range(32):
        lab.frame(stick="L")       # turn 64 degrees West from North (0 -> 192)
    lab.frames(4)
    b_west = decode_ban(lab)
    results.append((b_west == "HEAD: WEST  ",
                    f"Panning Left in Horizon Ride displays live heading ({b_west!r})"))
    # Turn back North (0) and wait for heading toast to expire -> see "FIRE: TOWN! "
    for _ in range(32):
        lab.frame(stick="R")
    lab.frames(55)
    saw_ftown_ride = False
    for _ in range(130):
        lab.frame()
        if decode_ban(lab) == "FIRE: TOWN! ":
            saw_ftown_ride = True
            break
    results.append((saw_ftown_ride, "Horizon Ride alternates banner to 'FIRE: TOWN! ' in town"))

    # Confirm Map cursor auto-facing: point 2 squares West (F-13, uncharted) -> F:BACK -> faces West (az=192)!
    lab.press(select=True)
    lab.frames(35)
    lab.press("L")
    lab.frames(6)
    lab.press("L")
    lab.frames(12)
    lab.press(fire=True)           # F:BACK from uncharted F-13 -> auto-faces West!
    lab.frames(16)
    b_af = decode_ban(lab)
    results.append((lab.z("room") == 3 and lab.z("az") == 192 and b_af == "HEAD: WEST  ",
                    f"Map cursor F:BACK auto-faces West (az={lab.z('az')}, ban={b_af!r})"))

    # Re-open Map on own town square -> confirm "F:TOWN" and Fire enters Room 4 Town Street!
    lab.press(select=True)
    lab.frames(35)
    b2_off = lab.sym["MAP_BAN2"] - 0xF000
    b2_buf = lab.m.e3ram[0][b2_off:b2_off + 30]
    b2_txt = ""
    for pair in range(6):
        c0 = tuple((b2_buf[pair * 5 + r] >> 5) & 7 for r in range(4, -1, -1))
        c1 = tuple((b2_buf[pair * 5 + r] >> 1) & 7 for r in range(4, -1, -1))
        b2_txt += GLYPHS.get(c0, "?") + GLYPHS.get(c1, "?")
    results.append((lab.z("room") == 2 and "F:TOWN" in b2_txt,
                    f"Map on current town shows F:TOWN prompt (B2={b2_txt!r})"))

    # Press FIRE on Map's F:TOWN -> enters Room 4 (192-line Town Street)!
    lab.press(fire=True)
    lab.frames(18)
    b_st = decode_ban(lab)
    results.append((lab.z("room") == 4 and b_st == "REDWATR $035",
                    f"FIRE on F:TOWN enters Room 4 Town Street (room={lab.z('room')}, ban={b_st!r})"))

    # ------------------------------------------------------------------ 2. Street Movement, Hitch & Enter Livery!
    # Ride right to Livery door (X=132 -> door 136), hitch horse, check banner!
    walk_to_x(lab, 130)
    b_hitch = decode_ban(lab)
    results.append((b_hitch == "FIRE: HITCH " and lab.z("st_mnt") == 1,
                    f"Mounted at Livery doorway prompts hitch ({b_hitch!r})"))

    lab.press(fire=True)           # Dismount & hitch!
    lab.frames(8)
    b_liv = decode_ban(lab)
    results.append((lab.z("st_mnt") == 0 and b_liv == "UP: LIVERY  ",
                    f"Dismounted at Livery lights door ({b_liv!r})"))

    # Press UP -> enters Room 5 (96x80 Livery interior)!
    lab.press("U")
    lab.frames(42)
    hdr = rtxt(lab, 4)
    stat = rtxt(lab, 12)
    row_c = rtxt(lab, 30)
    results.append((lab.z("room") == 5 and "REDWATER LIVERY" in hdr and "$035" in stat and "CANTEEN T1" in row_c,
                    f"Entered Livery 96x80 ({hdr!r} | {stat!r} | {row_c!r})"))

    # Buy Canteen Tier 1 ($35 -> $0, water 4 -> 7) matching model/game.py:buy_canteen!
    mg.buy_canteen()
    lab.press("D")                 # cursor -> item 1 (CANTEEN T1 $035)
    lab.frames(16)
    lab.press(fire=True)           # BUY!
    lab.frames(40)
    msg = rtxt(lab, 64)
    canteen_tier = (lab.z("gear") >> 4) & 3
    results.append((canteen_tier == mg.canteen and lab.z("water") == mg.water and read_cash(lab) == mg.cash
                    and "BOUGHT!" in msg,
                    f"BuyCanteen T1 matches model (T{canteen_tier}/{mg.canteen}, W{lab.z('water')}/{mg.water}, "
                    f"${read_cash(lab)}/${mg.cash}, msg={msg!r})"))

    # Leave Livery via SELECT -> returns to Town Street on foot outside Livery!
    lab.press(select=True)
    lab.frames(12)
    results.append((lab.z("room") == 4 and lab.z("st_mnt") == 0,
                    f"SELECT leaves Livery back to Street on foot (room={lab.z('room')}, mnt={lab.z('st_mnt')})"))

    # Remount horse (FIRE) and ride left to Saloon (door 16 -> X=18)!
    lab.press(fire=True)
    lab.frames(6)
    results.append((lab.z("st_mnt") == 1, f"FIRE near hitched horse remounts (mnt={lab.z('st_mnt')})"))

    # ------------------------------------------------------------------ 3. Saloon: Take Delivery Job + Rest!
    walk_to_x(lab, 18)
    lab.press(fire=True)           # hitch at Saloon
    lab.frames(6)
    lab.press("U")                 # enter Saloon!
    lab.frames(42)
    sal_hdr = rtxt(lab, 4)
    results.append((lab.z("room") == 5 and "REDWATER SALOON" in sal_hdr,
                    f"Entered Saloon ({sal_hdr!r})"))

    # Take Courier Delivery Job (item 0)
    lab.press(fire=True)
    lab.frames(40)
    job_dst = read_state(lab, 0x38)
    job_pay = read_state(lab, 0x39)
    sal_msg = rtxt(lab, 64)
    results.append((0 <= job_dst < 7 and job_dst != 0 and job_pay >= 34 and "JOB TAKEN" in sal_msg,
                    f"Took Courier Delivery -> town {job_dst} (+${job_pay}, {sal_msg!r})"))

    # Rest until Dawn (item 1) -> day increments, tick=0
    prev_day = lab.z("day")
    lab.press("D")
    lab.frames(16)
    lab.press(fire=True)
    lab.frames(40)
    results.append((lab.z("day") == prev_day + 1 and lab.z("tick") == 0 and "RESTED" in rtxt(lab, 64),
                    f"Rest until Dawn advances Day {prev_day}->{lab.z('day')} ({rtxt(lab, 64)!r})"))

    # Leave Saloon via menu item 4 ("BACK TO STREET")
    lab.press("D")
    lab.frames(12)
    lab.press("D")
    lab.frames(12)
    lab.press("D")
    lab.frames(16)
    lab.press(fire=True)
    lab.frames(12)
    results.append((lab.z("room") == 4, f"BACK TO STREET menu item returns to Room 4 (room={lab.z('room')})"))

    # ------------------------------------------------------------------ 4. Sheriff & Depot + Rail Ticket ($15) to East Spur!
    # Give player $60 via fresh game? Better: test Rail Ticket from a fresh game (starting $35 >= $15)!
    # First walk off left edge of Street to verify clean exit back to Horizon Ride!
    lab.press(fire=True)           # remount
    lab.frames(4)
    for _ in range(30):
        lab.frame(stick="L")
        if lab.z("room") == 3:
            break
    lab.frames(8)
    results.append((lab.z("room") == 3 and (lab.z("px"), lab.z("py")) == (7, 12),
                    f"Riding off Street edge exits cleanly to Horizon Ride (room={lab.z('room')})"))

    # Fresh game -> Redwater Street -> Depot (door 56) -> Rail Ticket ($15) -> East Spur Depot!
    lab.press(reset=True)
    lab.frames(10)
    lab.press("D")
    lab.press(fire=True)           # Options
    lab.frames(32)
    lab.press("D")
    lab.press("D")
    lab.press(fire=True)           # NEW GAME ($35 at Redwater)
    lab.frames(30)
    mg2 = G.Game(0x1879)

    lab.press(fire=True)           # Enter Redwater Street
    lab.frames(10)
    walk_to_x(lab, 54)             # Depot door X=56
    lab.press(fire=True)           # Hitch
    lab.frames(6)
    lab.press("U")                 # Enter Depot!
    lab.frames(42)
    dep_hdr = rtxt(lab, 4)
    results.append((lab.z("room") == 5 and "REDWATER DEPOT" in dep_hdr,
                    f"Entered Telegraph Depot ({dep_hdr!r})"))

    # Open Rail Ticket submenu (item 0) -> select East Spur (item 1) -> buy $15 ticket!
    lab.press(fire=True)
    lab.frames(40)
    rail_hdr = rtxt(lab, 4)
    results.append(("REDWATER RAIL" in rail_hdr, f"Opened Rail Destination Picker ({rail_hdr!r})"))

    mg2.take_rail(1)               # East Spur id = 1
    lab.press("D")                 # item 1 = EAST SPUR $15
    lab.frames(16)
    lab.press(fire=True)           # Board train!
    for _ in range(80):
        lab.frame()
        if lab.z("room") == 4:
            break
    lab.frames(10)
    es_ban = decode_ban(lab)
    results.append((lab.z("room") == 4
                    and (lab.z("px"), lab.z("py")) == mg2.pos
                    and read_cash(lab) == mg2.cash
                    and lab.z("tick") == mg2.tick
                    and lab.z("water") == mg2.water
                    and lab.z("stamina") == mg2.stamina
                    and es_ban == "E. SPUR $020",
                    f"TakeRail Redwater->East Spur matches model bit-for-bit "
                    f"(pos=({lab.z('px')},{lab.z('py')}) vs {mg2.pos}, ${read_cash(lab)}/${mg2.cash}, "
                    f"T{lab.z('tick')}/{mg2.tick}, ban={es_ban!r})"))

    # Confirm Room 5 Building Interior ALSO renders cleanly in 30Hz FLICKER mode!
    walk_to_x(lab, 52)             # ride right to East Spur Depot doorway
    lab.press(fire=True)           # dismount & hitch
    lab.frames(8)
    lab.m.ram[lab.sym["flicker"] - 0x80] = 1
    lab.press("U")                 # enter East Spur Depot in 30Hz FLICKER mode!
    lab.frames(46)
    flk_hdr = rtxt(lab, 4)
    results.append((lab.z("room") == 5 and lab.z("flicker") == 1 and "EAST SPUR DEPOT" in flk_hdr,
                    f"Room 5 Building Interior renders in 30Hz FLICKER mode ({flk_hdr!r})"))

    # ------------------------------------------------------------------ 5. Hardware Checks (262 lines, bounds, stack!)
    lab.finish(results)
    labtest.report(results)


if __name__ == "__main__":
    main()
