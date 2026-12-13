#!/usr/bin/env python3
"""Cycle-exact 6507 verification of Last Spur M4 (The Wire & The Law).

Verifies pure-6507 telegraph circuit BFS, span cutting & mending, 5-day
Syndicate lineman auto-repair, "The Wire Beats the Train!" rail deputy fine,
"Beat the Wire!" circuit splitting, overhead Town Street wire loss, Sheriff
local town heat & witness HUD, and off-wire physical WitnessRider propagation
bit-for-bit against ../model/wire.py and ../model/game.py!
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
from model import wire as W  # noqa: E402

BUILD = os.path.join(ROM_DIR, "build")
ROM = os.path.join(BUILD, "lastspur.bin")
SYM = os.path.join(BUILD, "lastspur.sym")

GLYPHS = {}
for ch, rows in make_font.G.items():
    pat = tuple(sum((1 << (2 - x)) for x, c in enumerate(r) if c == "#") for r in rows)
    GLYPHS[pat] = ch

FONT = make_font.G

# RAM_STATE offsets (ls_defs.inc)
ST_REPAIR = 0x23
ST_CASH_LO = 0x2B
ST_CASH_HI = 0x2C
ST_TOOLS = 0x2D
ST_HEAT = 0x2E
ST_REP = 0x32
ST_XP = 0x33
ST_TOWN_HEAT = 0x40
ST_WIT_CNT = 0x47
ST_WIT_X = 0x48
ST_WIT_Y = 0x4C
ST_WIT_DST = 0x50
ST_WIT_TTL = 0x54


def rtxt(lab, row):
    return lab.text(row, FONT)


def decode_ban_at(lab, raw_bytes):
    out = []
    for c in range(6):
        col = [raw_bytes[c * 5 + r] for r in range(4, -1, -1)]
        lpat = tuple((b >> 5) & 7 for b in col)
        rpat = tuple((b >> 1) & 7 for b in col)
        out.append(GLYPHS.get(lpat, "?"))
        out.append(GLYPHS.get(rpat, "?"))
    return "".join(out)


def decode_map_b2(lab):
    off = lab.sym["MAP_BAN2"] - 0xF000
    return decode_ban_at(lab, lab.m.e3ram[0][off : off + 30])


def read_state(lab, off):
    return lab.m.e3ram[1][off]


def write_state(lab, off, val):
    lab.m.e3ram[1][off] = val & 0xFF


def read_cash(lab):
    return read_state(lab, ST_CASH_LO) | (read_state(lab, ST_CASH_HI) << 8)


def read_town_heats(lab):
    return [read_state(lab, ST_TOWN_HEAT + t) for t in range(7)]


def walk_to_x(lab, target_x, max_frames=220):
    for _ in range(max_frames):
        rx = lab.z("st_rx")
        if abs(rx - target_x) <= 2:
            break
        stick = "R" if rx < target_x else "L"
        lab.frame(stick=stick)
    lab.frames(6)


def enter_bldg_at(lab, door_x):
    walk_to_x(lab, door_x)
    if lab.z("st_mnt"):
        lab.press(fire=True)      # hitch horse
        lab.frames(8)
    lab.press("U")                # enter doorway
    lab.frames(45)


def leave_bldg(lab):
    lab.press(select=True)
    lab.frames(18)


def boot_into_redwater_street(lab):
    lab.frames(12)
    lab.press(fire=True)          # > SET OUT
    lab.frames(38)
    lab.press(fire=True)          # FIRE: enter Redwater Town Street!
    lab.frames(18)


# Doorway X targets matching StDoorPos (16, 56, 96, 136)
DOOR_SALOON = 18
DOOR_DEPOT = 52
DOOR_SHERIFF = 92
DOOR_LIVERY = 130

# 96x80 Building interior row Y positions (BgRowY in bldg_txt.inc)
BG_Y = [4, 12, 22, 30, 38, 46, 54, 64, 72]


def run_a_law_cut_repair():
    """Run A: Outlaw Heist -> Circuit Propagation -> Rail Deputy Fine ->
    Buy Cutters -> Cut All 3 East Spur Spans -> Overhead Wire Gone ->
    5-Day Syndicate Lineman Auto-Repair!"""
    lab = labtest.Lab(ROM, SYM)
    mg = G.Game(0x1879)
    res = []

    boot_into_redwater_street(lab)

    # 1. Commit OUTLAW HEIST in Redwater Saloon (item 2: +$45, +12 XP, heat_wire=1)
    enter_bldg_at(lab, DOOR_SALOON)
    lab.press("D")
    lab.frames(10)
    lab.press("D")                # item 2 = OUTLAW HEIST +$45 HOT
    lab.frames(10)
    lab.press(fire=True)
    lab.frames(35)

    mg.add_cash(45)
    mg.add_xp(12)
    mg.rep_range = min(3, mg.rep_range + 1)
    mg.report_crime(1)

    heats_rom = read_town_heats(lab)
    heats_mod = [mg.known_towns_heat[t] for t in range(7)]
    res.append((read_cash(lab) == mg.cash == 80
                and (read_state(lab, ST_HEAT) & 0x0F) == mg.heat_wire == 1
                and heats_rom == heats_mod == [1] * 7,
                f"Saloon Heist propagates wire heat to all 7 live towns ({heats_rom}, ${read_cash(lab)})"))
    leave_bldg(lab)

    # 2. Check Sheriff local town heat & witness readout
    enter_bldg_at(lab, DOOR_SHERIFF)
    sh_r5 = rtxt(lab, BG_Y[5])
    sh_r6 = rtxt(lab, BG_Y[6])
    res.append(("TWN:1 WIRE:1 R:0" in sh_r5 and "WIT:0" in sh_r6,
                f"Sheriff shows local town heat & witnesses ({sh_r5.strip()!r} | {sh_r6.strip()!r})"))
    leave_bldg(lab)

    # 3. "The Wire Beats the Train!" — Take Rail Redwater -> East Spur while wanted!
    enter_bldg_at(lab, DOOR_DEPOT)
    lab.press(fire=True)          # item 0 = RAIL TICKET $15
    lab.frames(35)
    lab.press("D")                # item 1 = EAST SPUR
    lab.frames(12)
    lab.press(fire=True)
    lab.frames(65)

    mg.take_rail(1)               # -$15 ticket, -$30 deputy fine!
    res.append((lab.z("room") == 4 and (lab.z("px"), lab.z("py")) == mg.pos
                and read_cash(lab) == mg.cash == 35
                and (read_state(lab, ST_HEAT) & 0x0F) == mg.heat_wire == 0
                and read_state(lab, ST_TOWN_HEAT + 1) == mg.known_towns_heat[1] == 0,
                f"Wire Beats Train! Deputy fined $30 at East Spur (${read_cash(lab)}/${mg.cash}, hw={read_state(lab, ST_HEAT)&0xF})"))

    # 4. Fund Wire Cutters ($40) via East Spur Saloon Heist (+$45 -> $80), buy Cutters at Livery ($80 -> $40)
    enter_bldg_at(lab, DOOR_SALOON)
    lab.press("D")
    lab.frames(10)
    lab.press("D")                # OUTLAW HEIST
    lab.frames(10)
    lab.press(fire=True)
    lab.frames(35)
    mg.add_cash(45)
    mg.add_xp(12)
    mg.rep_range = min(3, mg.rep_range + 1)
    mg.report_crime(1)
    leave_bldg(lab)

    enter_bldg_at(lab, DOOR_LIVERY)
    lab.press("D")
    lab.frames(10)
    lab.press("D")                # item 2 = WIRE CUTTERS $40
    lab.frames(10)
    lab.press(fire=True)
    lab.frames(35)
    mg.buy_tool("cutters")
    res.append((read_state(lab, ST_TOOLS) == 1 and read_cash(lab) == mg.cash == 40,
                f"Bought Wire Cutters at Livery (tools=${read_state(lab, ST_TOOLS):02X}, ${read_cash(lab)})"))
    leave_bldg(lab)

    # 5. Open East Spur Depot -> WIRE SPURS (item 2) -> Cut all 3 spans touching East Spur (0, 2, 6)!
    enter_bldg_at(lab, DOOR_DEPOT)
    lab.press("D")
    lab.frames(10)
    lab.press("D")                # item 2 = WIRE SPURS (CUT/MEND)
    lab.frames(10)
    lab.press(fire=True)
    lab.frames(40)

    wire_hdr = rtxt(lab, BG_Y[0])
    wire_s0 = rtxt(lab, BG_Y[2])
    res.append(("EAST SPUR WIRE" in wire_hdr and "REDWATER" in wire_s0 and "LIVE" in wire_s0,
                f"Depot Wire Spurs screen OK ({wire_hdr.strip()!r} | {wire_s0.strip()!r})"))

    # Cut span 0 (Redwater), span 2 (Cinder Flat), span 6 (Bitter Springs)
    lab.press(fire=True)          # cut span 0
    lab.frames(40)
    mg.cut_wire(0)
    cut0_msg = rtxt(lab, BG_Y[7]).strip()
    cut0_row = rtxt(lab, BG_Y[2]).strip()
    res.append((lab.z("intact") == mg.intact_spans == 0xFE
                and read_state(lab, ST_REPAIR + 0) == mg.repair_due[0] == lab.z("day") + 5
                and "WIRE CUT" in cut0_msg and "CUT" in cut0_row,
                f"Cut Span 0 matches model (intact=${lab.z('intact'):02X}, due=D{read_state(lab, ST_REPAIR)}, msg={cut0_msg!r})"))

    lab.press("D")
    lab.frames(10)
    lab.press(fire=True)          # cut span 2 (East Spur - Cinder Flat)
    lab.frames(35)
    mg.cut_wire(2)

    lab.press("D")
    lab.frames(10)
    lab.press(fire=True)          # cut span 6 (East Spur - Bitter Springs)
    lab.frames(35)
    mg.cut_wire(6)

    # Leave Wire Spurs submenu -> Depot -> Town Street: overhead wire must be GONE!
    leave_bldg(lab)               # bg_sub 2 -> 0 (Depot main menu)
    leave_bldg(lab)               # Depot -> Room 4 Town Street
    wire_live_flag = (lab.z("st_bdirty") & 0x80) != 0
    res.append((lab.z("room") == 4 and lab.z("intact") == mg.intact_spans == 0xBA and not wire_live_flag,
                f"Cutting all 3 East Spur spans kills Town Street overhead wire (intact=${lab.z('intact'):02X}, live={wire_live_flag})"))

    # Check Map WIRE overlay reports "WIRE  5/8 OK" (move cursor off East Spur so F:TOWN yields to 5/8 OK)
    lab.press(select=True)        # Street -> Map
    lab.frames(35)
    lab.press(select=True)        # TERR -> WIRE
    lab.frames(25)
    lab.press("R")                # point cursor 1 tile east off town
    lab.frames(25)
    b2_wire = decode_map_b2(lab)
    res.append((b2_wire == "WIRE  5/8 OK",
                f"Map WIRE overlay shows 5/8 OK after 3 cuts ({b2_wire!r})"))

    # Return cursor to East Spur & re-enter Town Street (F:TOWN)
    lab.press("L")
    lab.frames(20)
    lab.press(select=True)        # WIRE -> WATR
    lab.frames(12)
    lab.press(select=True)        # WATR -> TERR
    lab.frames(12)
    lab.press(fire=True)          # F:TOWN -> Room 4 Street
    lab.frames(18)

    # 6. 5-Day Syndicate Lineman Auto-Repair! Rest 5 nights in East Spur Saloon (day 1 -> day 6)
    enter_bldg_at(lab, DOOR_SALOON)
    lab.press("D")                # item 1 = REST UNTIL DAWN
    lab.frames(10)
    for d in range(5):
        lab.press(fire=True)
        lab.frames(35)
        mg._advance_time(24 - mg.tick if mg.tick else 24)
    leave_bldg(lab)

    wire_back_flag = (lab.z("st_bdirty") & 0x80) != 0
    res.append((lab.z("intact") == mg.intact_spans == 0xFF
                and read_state(lab, ST_REPAIR + 0) == 0
                and read_state(lab, ST_REPAIR + 2) == 0
                and read_state(lab, ST_REPAIR + 6) == 0
                and wire_back_flag,
                f"5-Day Syndicate linemen auto-repaired all 3 spans on Day {lab.z('day')} (intact=${lab.z('intact'):02X}, overhead={wire_back_flag})"))

    return lab, res


def run_b_beat_wire_mend_witness():
    """Run B: Beat the Wire! (cut Span 0 before heist -> West towns stay heat 0 ->
    safe rail ride to Redwater with NO deputy!) + Splicer Mend (+$25, +10 XP) +
    Off-Wire WitnessRider step & MakeCamp settlement!"""
    lab = labtest.Lab(ROM, SYM)
    mg = G.Game(0x1879)
    res = []

    boot_into_redwater_street(lab)

    # 1. Cleanly earn $66 via Courier Delivery Redwater -> East Spur (ZERO heat!)
    enter_bldg_at(lab, DOOR_SALOON)
    lab.press(fire=True)          # item 0 = COURIER DELIVERY -> East Spur ($46)
    lab.frames(35)
    leave_bldg(lab)

    enter_bldg_at(lab, DOOR_DEPOT)
    lab.press(fire=True)          # RAIL TICKET $15
    lab.frames(35)
    lab.press("D")                # EAST SPUR
    lab.frames(12)
    lab.press(fire=True)
    lab.frames(65)
    mg.take_rail(1)

    enter_bldg_at(lab, DOOR_SALOON)   # East Spur Saloon -> press Fire on item 0 to deliver +$46!
    lab.press(fire=True)
    lab.frames(35)
    mg.add_cash(46)
    mg.add_xp(16)
    leave_bldg(lab)

    # Buy Wire Cutters ($40 -> $26) at East Spur Livery
    enter_bldg_at(lab, DOOR_LIVERY)
    lab.press("D")
    lab.frames(10)
    lab.press("D")                # WIRE CUTTERS $40
    lab.frames(10)
    lab.press(fire=True)
    lab.frames(35)
    mg.buy_tool("cutters")
    leave_bldg(lab)

    # 2. Cut bridge Span 0 (Redwater - East Spur) BEFORE committing the heist!
    enter_bldg_at(lab, DOOR_DEPOT)
    lab.press("D")
    lab.frames(10)
    lab.press("D")                # WIRE SPURS
    lab.frames(10)
    lab.press(fire=True)
    lab.frames(35)
    lab.press(fire=True)          # Cut Span 0 (TO REDWATER)
    lab.frames(35)
    mg.cut_wire(0)
    leave_bldg(lab)               # submenu -> Depot
    leave_bldg(lab)               # Depot -> Street

    # 3. Commit OUTLAW HEIST in East Spur Saloon (+$45 -> $71, heat_wire=1)
    enter_bldg_at(lab, DOOR_SALOON)
    lab.press("D")
    lab.frames(10)
    lab.press("D")                # OUTLAW HEIST
    lab.frames(10)
    lab.press(fire=True)
    lab.frames(35)
    mg.add_cash(45)
    mg.add_xp(12)
    mg.rep_range = min(3, mg.rep_range + 1)
    mg.report_crime(1)
    leave_bldg(lab)

    heats_rom = read_town_heats(lab)
    east_conn = W.connected_towns(1, mg.intact_spans)
    expected = [1 if t in east_conn else 0 for t in range(7)]
    res.append((heats_rom == expected == [0, 1, 0, 1, 0, 0, 1],
                f"Cut bridge Span 0 splits circuit! East hot, West clean ({heats_rom} == {expected})"))

    # 4. BEAT THE WIRE! Ride train East Spur -> Redwater ($71 - $15 = $56, NO $30 deputy fine!)
    enter_bldg_at(lab, DOOR_DEPOT)
    lab.press(fire=True)          # RAIL TICKET $15
    lab.frames(35)
    lab.press(fire=True)          # item 0 = REDWATER!
    lab.frames(65)
    mg.take_rail(0)

    res.append((lab.z("room") == 4 and (lab.z("px"), lab.z("py")) == (7, 12)
                and read_cash(lab) == mg.cash == 56
                and read_state(lab, ST_TOWN_HEAT + 0) == 0,
                f"Beat the Wire! Arrived Redwater cleanly with NO deputy fine (${read_cash(lab)}/${mg.cash})"))

    # Verify Redwater Sheriff confirms local TWN:0 while global WIRE:1
    enter_bldg_at(lab, DOOR_SHERIFF)
    sh_r5 = rtxt(lab, BG_Y[5])
    res.append(("TWN:0 WIRE:1" in sh_r5,
                f"Redwater Sheriff shows clean local town despite East Spur heist ({sh_r5.strip()!r})"))
    leave_bldg(lab)

    # 5. Buy Splicer Kit ($55 -> $1) at Redwater Livery & MEND Span 0 (+$25, +10 XP, rep_iron+1)!
    # Note: In Livery, item 2 is Tools (Left/Right selects 0=Cutters, 1=Splicer, 2=Heavy Iron, 3=Binocs)!
    enter_bldg_at(lab, DOOR_LIVERY)
    lab.press("D")
    lab.frames(10)
    lab.press("D")                # item 2 = TOOL selector
    lab.frames(10)
    lab.press("R")                # Right -> tool 1 = SPLICER KIT $55!
    lab.frames(25)
    lab.press(fire=True)
    lab.frames(35)
    mg.buy_tool("splicer")
    leave_bldg(lab)

    enter_bldg_at(lab, DOOR_DEPOT)
    lab.press("D")
    lab.frames(10)
    lab.press("D")                # WIRE SPURS
    lab.frames(10)
    lab.press(fire=True)
    lab.frames(40)
    s0_before = rtxt(lab, BG_Y[2]).strip()
    xp_before = read_state(lab, ST_XP)
    lab.press(fire=True)          # MEND Span 0 (TO EAST SPUR CUT -> LIVE!)
    lab.frames(40)
    mg.mend_wire(0)
    mend_msg = rtxt(lab, BG_Y[7]).strip()
    s0_after = rtxt(lab, BG_Y[2]).strip()
    res.append((lab.z("intact") == mg.intact_spans == 0xFF
                and read_cash(lab) == mg.cash == 26
                and read_state(lab, ST_XP) == xp_before + 10
                and "CUT" in s0_before and "LIVE" in s0_after and "MENDED" in mend_msg,
                f"Splicer mended Span 0 matching model (+$25 -> ${read_cash(lab)}, XP+10, {mend_msg!r})"))
    leave_bldg(lab)               # submenu -> Depot
    leave_bldg(lab)               # Depot -> Street

    # 6. Physical Off-Wire WitnessRider propagation + Map WIRE pip + MakeCamp settlement!
    # Ride off Redwater Street into Horizon Ride
    walk_to_x(lab, 10, max_frames=260)
    for _ in range(40):
        if lab.z("room") == 3:
            break
        lab.frame(stick="L")
    lab.frames(12)

    # Spawn a physical WitnessRider at (7, 10) bolting South toward Redwater (town 0: 7, 12), ttl=16
    write_state(lab, ST_WIT_CNT, 1)
    write_state(lab, ST_WIT_X + 0, 7)
    write_state(lab, ST_WIT_Y + 0, 10)
    write_state(lab, ST_WIT_DST + 0, 0)
    write_state(lab, ST_WIT_TTL + 0, 16)
    mg.witnesses.append(W.WitnessRider((7, 10), 0, heat_delta=1, ttl=16))

    # Open Map WIRE overlay -> confirm witness pip is plotted in Layer A!
    lab.press(select=True)        # Ride -> Map
    lab.frames(35)
    lab.press(select=True)        # TERR -> WIRE
    lab.frames(40)
    # Cell (7, 10): Layer A offset for x=7 is 0*16 + 10 = 10 or PF byte; check MapGrid non-zero at y=10
    # Specifically, Layer A of grid is e3ram[0][0..79], Layer B is [80..159]
    wit_cell_bits = sum(bin(lab.m.e3ram[0][col * 16 + 10]).count("1") for col in range(5))
    res.append((wit_cell_bits > 0 and read_state(lab, ST_WIT_CNT) == 1,
                f"Map WIRE overlay renders active WitnessRider pip (row10 LayerA bits={wit_cell_bits})"))

    # Return to Horizon Ride and ride 1 sector North -> WitnessRider steps 1 tile South (7,10)->(7,11)!
    lab.press(select=True)        # WIRE -> WATR
    lab.frames(10)
    lab.press(select=True)        # WATR -> TERR
    lab.frames(10)
    lab.press("R")                # point off town so F:BACK returns to Horizon Ride
    lab.frames(8)
    lab.press(fire=True)          # F:BACK -> Horizon Ride
    lab.frames(15)

    # Face North (az == 0)
    for _ in range(140):
        if lab.z("az") == 0:
            break
        lab.frame(stick="L")
    for _ in range(36):           # ride 1 sector North (7,12) -> (7,11)
        lab.frame(stick="U")
        if lab.z("py") == 11:
            break
    lab.frames(10)
    mg.witnesses, _ = W.advance_witnesses(mg.witnesses, mg.intact_spans, steps=1)
    wx1, wy1, wt1 = read_state(lab, ST_WIT_X), read_state(lab, ST_WIT_Y), read_state(lab, ST_WIT_TTL)
    res.append(((wx1, wy1) == mg.witnesses[0].pos == (7, 11) and wt1 == mg.witnesses[0].ttl == 15,
                f"StepTravel advances WitnessRider 1 step matching model/wire.py ({(wx1, wy1)}, ttl={wt1})"))

    # MakeCamp (DOWN) -> settles WitnessRider into Redwater (7,12), clears ST_WIT_CNT=0,
    # bumps heat_wire (1->2) and wires heat=2 to all 7 live towns!
    lab.press("D")
    lab.frames(18)
    _, delivered = W.advance_witnesses(mg.witnesses, mg.intact_spans, steps=24)
    for _, hdelta, circuit in delivered:
        mg.heat_wire = min(3, mg.heat_wire + hdelta)
        for tid in circuit:
            mg.known_towns_heat[tid] = max(mg.known_towns_heat[tid], mg.heat_wire)
    mg.witnesses = []

    heats_after = read_town_heats(lab)
    res.append((read_state(lab, ST_WIT_CNT) == 0
                and (read_state(lab, ST_HEAT) & 0x0F) == mg.heat_wire == 2
                and heats_after == [2] * 7,
                f"MakeCamp settles WitnessRider into Redwater & wires heat=2 across circuit ({heats_after})"))

    return lab, res


def main():
    lab_a, res_a = run_a_law_cut_repair()
    lab_b, res_b = run_b_beat_wire_mend_witness()

    results = list(res_a)
    lab_a.finish(results)
    results.extend(res_b)
    lab_b.finish(results)
    labtest.report(results)


if __name__ == "__main__":
    main()
