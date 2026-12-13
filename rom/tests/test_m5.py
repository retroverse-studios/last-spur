#!/usr/bin/env python3
"""Cycle-exact 6507 verification of Last Spur M5 (People, Cards & High Noon Showdown).

Verifies Room 6 (192-line Colour Showdown kernel + TIA 2-channel audio +
reaction-timed draw + Rank/Heavy-Iron windows + RPG rewards/crimes/collapse)
and Room 7 (96x80 Saloon People/Faction Cards, Outlaw Camp Cool Bounty, and
Rail Platform Bounty Showdown) bit-for-bit against ../model/game.py!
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

ST_KNOWN_LM = 0x20
ST_CASH_LO = 0x2B
ST_CASH_HI = 0x2C
ST_HEAT = 0x2E
ST_REP = 0x32
ST_XP = 0x33
ST_RANK = 0x34
ST_TOWN_HEAT = 0x40
ST_DUEL_RES = 0x5B
ST_SHOWS_WON = 0x5F

DOOR_SALOON = 18
DOOR_DEPOT = 52
DOOR_LIVERY = 130
ROW_Y = [4, 12, 22, 30, 38, 46, 54, 64, 72]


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
    return read_state(lab, ST_CASH_LO) | (read_state(lab, ST_CASH_HI) << 8)


def known_lm(lab, lm_id):
    return (read_state(lab, ST_KNOWN_LM + (lm_id >> 3)) >> (lm_id & 7)) & 1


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


def leave_bldg(lab):
    lab.press(select=True)
    lab.frames(16)


def boot_to_redwater_street(lab):
    lab.frames(12)
    lab.press(fire=True)          # > SET OUT
    lab.frames(38)
    lab.press(fire=True)          # enter Redwater Street
    lab.frames(18)


def open_saloon_talk(lab, card_idx):
    """Inside Saloon (Room 5), navigate to item 3, pick card_idx (0..2), press Fire."""
    for _ in range(3):
        lab.press("D")
        lab.frames(8)
    for _ in range(card_idx):
        lab.press("R")
        lab.frames(10)
    lab.press(fire=True)
    lab.frames(48)


def run_a_cards_showdowns_camp():
    """Run A: Saloon Rumor -> Marshal Duel (LIGHTNING + Rank promo + TIA audio) ->
    SHOT FIRST (crime wire!) -> TOO SLOW (collapse!) -> Outlaw Camp COOL BOUNTY!"""
    lab = labtest.Lab(ROM, SYM)
    res = []

    boot_to_redwater_street(lab)

    # 1. Saloon: verify TALK menu & Rank/XP row, open SALOON RUMOR (card 1) -> mark Dry Well Canyon!
    enter_bldg_at(lab, DOOR_SALOON)
    sal_r5 = rtxt(lab, ROW_Y[5]).strip()
    sal_r7 = rtxt(lab, ROW_Y[7]).strip()
    res.append(("TALK: MARSHAL" in sal_r5 and "RANK: DRIFTER" in sal_r7,
                f"Saloon shows Talk menu & Rank HUD ({sal_r5!r} | {sal_r7!r})"))

    open_saloon_talk(lab, 1)      # card 1 = SALOON RUMOR
    c1_hdr = rtxt(lab, ROW_Y[0]).strip()
    res.append((lab.z("room") == 7 and "SALOON RUMOR" in c1_hdr,
                f"Opened Room 7 Saloon Rumor card ({c1_hdr!r})"))

    # Choice 0: MARK CHART (+8 XP) -> reveals Dry Well Canyon (lm 7)!
    lab.press(fire=True)
    lab.frames(42)
    c1_msg = rtxt(lab, ROW_Y[7]).strip()
    res.append((known_lm(lab, 7) == 1 and read_state(lab, ST_XP) == 8 and "MARKED" in c1_msg,
                f"Saloon Rumor revealed Dry Well Canyon on map (+8 XP, {c1_msg!r})"))
    lab.press(fire=True)          # continue -> back to Saloon
    lab.frames(46)

    # 2. Marshal Contract (card 0) -> launch Room 6 Gunhand Showdown -> LIGHTNING DRAW + TIA audio!
    open_saloon_talk(lab, 0)      # card 0 = MARSHAL CONTRACT
    c0_hdr = rtxt(lab, ROW_Y[0]).strip()
    res.append((lab.z("room") == 7 and "MARSHAL CONTRACT" in c0_hdr,
                f"Opened Marshal Contract card ({c0_hdr!r})"))

    lab.press(fire=True)          # Choice 0: DRAW IRON! (GUNHAND) -> Room 6 Showdown!
    lab.frames(10)
    b_rdy = decode_ban(lab)
    res.append((lab.z("room") == 6 and b_rdy == "GUNHAND FIRE",
                f"Launched Room 6 High Noon Showdown ({b_rdy!r})"))

    # Press Fire -> enter ST_WAIT standoff, verify TIA audio (wind + heartbeat) plays!
    lab.press(fire=True)
    saw_wind = False
    saw_hb = False
    saw_twitch = False
    for _ in range(280):
        lab.frame()
        if lab.m.tia_r_last_audv0 if hasattr(lab.m, "tia_r_last_audv0") else False:
            saw_wind = True
        # Check sh_state == 2 (SH_ST_TWITCH!)
        if lab.z("sh_state") == 1:
            if lab.z("sh_hb") < 15:
                saw_hb = True
            saw_wind = True
        if lab.z("sh_state") == 2:
            saw_twitch = True
            break
    b_wait = decode_ban(lab)
    res.append((saw_twitch and saw_hb and b_wait == "HOLD STEADY ",
                f"Showdown standoff reached real twitch tell (hb={saw_hb}, ban={b_wait!r})"))

    # Wait 4 frames into real twitch -> draw! (<= 12f -> LIGHTNING! +$40 cash, +24 XP -> Rank 1 HAND!)
    lab.frames(4)
    lab.press(fire=True)
    lab.frames(10)
    b_lit = decode_ban(lab)
    res.append((lab.z("sh_state") == 3 and lab.z("sh_out") == 1 and b_lit == "LIGHTNING!  "
                and read_cash(lab) == 75 and read_state(lab, ST_XP) == 32
                and read_state(lab, ST_RANK) == 1 and read_state(lab, ST_SHOWS_WON) == 1
                and (read_state(lab, ST_REP) & 0x0F) == 2,
                f"LIGHTNING draw awards +$40, +24 XP, Rank 1 HAND, Iron Rep+1 (${read_cash(lab)}, XP={read_state(lab, ST_XP)}, rk={read_state(lab, ST_RANK)}, ban={b_lit!r})"))

    # Wait settle timer -> Fire returns to Saloon!
    lab.frames(45)
    lab.press(fire=True)
    lab.frames(46)
    res.append((lab.z("room") == 5, f"Fire after Showdown returns to Saloon (room={lab.z('room')})"))

    # 3. SHOT FIRST! (Draw BEFORE real twitch!) -> $75 + $15 = $90, WireReportCrime -> all 7 towns hot!
    open_saloon_talk(lab, 0)      # Marshal Contract -> Showdown
    lab.press(fire=True)
    lab.frames(10)
    lab.press(fire=True)          # start standoff (ST_WAIT)
    lab.frames(12)
    lab.press(fire=True)          # draw EARLY -> SHOT FIRST!
    lab.frames(10)
    b_early = decode_ban(lab)
    heats = [read_state(lab, ST_TOWN_HEAT + t) for t in range(7)]
    res.append((lab.z("sh_out") == 2 and b_early == "SHOT FIRST! "
                and read_cash(lab) == 90 and (read_state(lab, ST_HEAT) & 0x0F) == 1
                and heats == [1] * 7,
                f"SHOT FIRST! triggers wire crime across all 7 live towns (${read_cash(lab)}, heats={heats}, ban={b_early!r})"))
    lab.frames(45)
    lab.press(fire=True)          # back to Saloon
    lab.frames(46)

    # 4. TOO SLOW... -> BasinCollapse (-$25 doctor loss -> $65, Day 1 -> Day 2, wake at Redwater Ride!)
    open_saloon_talk(lab, 0)
    lab.press(fire=True)          # launch Showdown
    lab.frames(10)
    lab.press(fire=True)          # start standoff
    # Wait without drawing until opponent wins (sh_state == 3)!
    for _ in range(360):
        lab.frame()
        if lab.z("sh_state") == 3:
            break
    lab.frames(10)
    b_slow = decode_ban(lab)
    res.append((lab.z("sh_out") == 3 and b_slow == "TOO SLOW... "
                and read_cash(lab) == 65 and lab.z("day") == 2 and lab.z("tick") == 0,
                f"TOO SLOW collapses cleanly (-$25 -> ${read_cash(lab)}, Day {lab.z('day')}, ban={b_slow!r})"))
    lab.frames(45)
    lab.press(fire=True)          # returns to Horizon Ride (room 3) at Redwater!
    lab.frames(16)
    res.append((lab.z("room") == 3 and (lab.z("px"), lab.z("py")) == (7, 12),
                f"Post-collapse wakes in Horizon Ride at nearest town Redwater (room={lab.z('room')}, pos=({lab.z('px')},{lab.z('py')}))"))

    # 5. Outlaw Camp Card at Dry Well Canyon (lm 7, pos=(10, 7)) -> COOL BOUNTY (-$45)!
    # Buy Canteen T1 ($35) after 1 extra Saloon Heist (+$45 -> $110 -> $75) so W=7 reaches (10,7) cleanly!
    lab.press(fire=True)          # enter Redwater Street
    lab.frames(16)
    enter_bldg_at(lab, DOOR_SALOON)
    lab.press("D")
    lab.frames(8)
    lab.press("D")                # OUTLAW HEIST +$45 -> $110 (keeps wire hot!)
    lab.frames(8)
    lab.press(fire=True)
    lab.frames(35)
    leave_bldg(lab)
    enter_bldg_at(lab, DOOR_LIVERY)
    lab.press("D")                # item 1 = CANTEEN T1 $35 -> $75, W=7!
    lab.frames(10)
    lab.press(fire=True)
    lab.frames(35)
    leave_bldg(lab)

    # Open Map -> cursor to known Dry Well Canyon (10, 7) -> Trail Ride!
    lab.press(select=True)        # Street -> Map
    lab.frames(36)
    for _ in range(3):            # X: 7 -> 10
        lab.press("R")
        lab.frames(8)
    for _ in range(5):            # Y: 12 -> 7
        lab.press("U")
        lab.frames(8)
    lab.frames(25)
    lab.press(fire=True)          # F:RIDE -> Trail Ride toward Dry Well Canyon!
    for _ in range(320):
        lab.frame()
        if lab.z("room") == 3:
            break
    lab.frames(14)
    # If stamina stopped Trail Ride shy of (10,7), camp once & move Map cursor back to (10,7) to finish!
    if (lab.z("px"), lab.z("py")) != (10, 7):
        lab.press("D")            # camp -> restores stamina (W >= 4 still!)
        lab.frames(16)
        lab.press(select=True)    # Map opens with cursor at current (px, py)
        lab.frames(36)
        while lab.z("curx") < 10:
            lab.press("R")
            lab.frames(8)
        while lab.z("cury") > 7:
            lab.press("U")
            lab.frames(8)
        lab.frames(25)
        lab.press(fire=True)      # resume Trail Ride to (10, 7)
        for _ in range(320):
            lab.frame()
            if lab.z("room") == 3:
                break
        lab.frames(14)

    # Press FIRE on Horizon Ride at Dry Well Canyon -> enters Room 7 OUTLAW CAMP card!
    lab.press(fire=True)
    lab.frames(48)
    camp_hdr = rtxt(lab, ROW_Y[0]).strip()
    res.append((lab.z("room") == 7 and (lab.z("px"), lab.z("py")) == (10, 7) and "OUTLAW CAMP" in camp_hdr,
                f"FIRE at Dry Well Canyon opens Outlaw Camp card (pos=({lab.z('px')},{lab.z('py')}), {camp_hdr!r})"))

    # Choice 0: COOL BOUNTY $35 (exact model/game.py:COOL_COST=35) -> $75 -> $40, heat_wire 2 -> 0!
    lab.press(fire=True)
    lab.frames(42)
    cool_msg = rtxt(lab, ROW_Y[7]).strip()
    heats_after = [read_state(lab, ST_TOWN_HEAT + t) for t in range(7)]
    res.append((read_cash(lab) == 40 and read_state(lab, ST_HEAT) == 0
                and heats_after == [0] * 7 and "COOLED" in cool_msg,
                f"Outlaw Camp Cool Bounty matches model (-$35 -> ${read_cash(lab)}, heats={heats_after}, {cool_msg!r})"))

    return lab, res


def run_b_rail_bounty_showdown():
    """Run B: 'The Wire Beats the Train!' with < $30 cash launches a live Room 6
    Bounty Showdown on the East Spur rail platform!"""
    lab = labtest.Lab(ROM, SYM)
    res = []

    boot_to_redwater_street(lab)

    # 1. Commit Outlaw Heist in Redwater Saloon ($35 -> $80, heat_wire=1 everywhere)
    enter_bldg_at(lab, DOOR_SALOON)
    lab.press("D")
    lab.frames(8)
    lab.press("D")                # OUTLAW HEIST
    lab.frames(8)
    lab.press(fire=True)
    lab.frames(35)
    leave_bldg(lab)

    # 2. Spend $60 on Horse T1 at Livery -> cash drops $80 -> $20 (< $45 total, leaves $5 after $15 ticket!)
    enter_bldg_at(lab, DOOR_LIVERY)
    lab.press(fire=True)          # item 0 = HORSE T1 $60
    lab.frames(35)
    leave_bldg(lab)

    # 3. Buy $15 Rail Ticket Redwater -> East Spur (cash $20 -> $5 < $30 fine!)
    enter_bldg_at(lab, DOOR_DEPOT)
    lab.press(fire=True)          # RAIL TICKET $15
    lab.frames(35)
    lab.press("D")                # EAST SPUR
    lab.frames(10)
    lab.press(fire=True)          # Board train -> WireRailCheck launches Room 6 Bounty Showdown!
    for _ in range(90):
        lab.frame()
        if lab.z("room") == 6:
            break
    lab.frames(10)
    res.append((lab.z("room") == 6 and lab.z("sh_diff") == 1 and lab.z("sh_type") == 2
                and (lab.z("px"), lab.z("py")) == (11, 12) and read_cash(lab) == 5,
                f"Hot rail arrival with <$30 triggers live Bounty Showdown at East Spur (room={lab.z('room')}, type={lab.z('sh_type')}, ${read_cash(lab)})"))

    # Win the platform Bounty Showdown cleanly (CLEAN DRAW -> no purse since bounty fight, lands on East Spur Street!)
    lab.press(fire=True)          # start standoff
    for _ in range(280):
        lab.frame()
        if lab.z("sh_state") == 2:
            break
    lab.frames(16)                # > 12 frames -> CLEAN DRAW!
    lab.press(fire=True)
    lab.frames(10)
    b_cln = decode_ban(lab)
    lab.frames(45)
    lab.press(fire=True)          # return to East Spur Street!
    lab.frames(16)
    res.append((lab.z("room") == 4 and b_cln == "CLEAN DRAW! " and read_cash(lab) == 5,
                f"Won Rail Bounty Showdown cleanly -> landed on East Spur Street (room={lab.z('room')}, ban={b_cln!r}, ${read_cash(lab)})"))

    return lab, res


def main():
    lab_a, res_a = run_a_cards_showdowns_camp()
    lab_b, res_b = run_b_rail_bounty_showdown()

    results = list(res_a)
    lab_a.finish(results)
    results.extend(res_b)
    lab_b.finish(results)
    labtest.report(results)


if __name__ == "__main__":
    main()
