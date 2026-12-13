#!/usr/bin/env python3
"""M7 verification suite for Last Spur (64K 3E):
  1. TIA Western Title theme (2-voice AUDC0=$0C lead + AUDC1=$06 bass) & Horizon Ride
     hoofbeats / campfire crackle SFX, with clean silence on room transitions.
  2. Room 9 Trail Log SAVE: 6507 80-bit -> 25-digit decimal encoder matches
     ../model/log.py bit-for-bit (read directly off the 96x80 screen!).
  3. Room 9 Trail Log LOAD:
     - Tamper / zero-seed rejection ("INVALID LOG CODE!") stays in Room 9.
     - Joystick cursor/digit editing updates live digits, '^' caret & POS XX/25.
     - Python-generated 25-digit code restores full ZP + RAM_STATE + LFSR sector
       at dawn bit-for-bit matching model/log.py:restore()!
  4. Hardware timing: EVERY frame exact 262 scanlines, 0 bad reads/writes, stack clear.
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
from model import game as GM  # noqa: E402
from model import log as LOG  # noqa: E402

ROM = os.path.join(ROM_DIR, "build", "lastspur.bin")
SYM = os.path.join(ROM_DIR, "build", "lastspur.sym")
FONT = make_font.G

ST_KNOWN_LM = 0x20
ST_CASH_LO = 0x2B
ST_CASH_HI = 0x2C
ST_TOOLS = 0x2D
ST_HEAT = 0x2E
ST_REP = 0x32
ST_XP = 0x33
ST_RANK = 0x34
ST_STORY = 0x3A
ST_TOWN_HEAT = 0x40
ST_SIDE_BITS = 0x60
ST_LOG_DIG = 0x70

BIOME_IDX = {b: i for i, b in enumerate(B.BIOMES)}
WATER_IDX = {w: i for i, w in enumerate(B.WATERS)}


def read_state(lab, off):
    return lab.m.e3ram[1][off]


def write_state(lab, off, val):
    lab.m.e3ram[1][off] = val & 0xFF


def read_cash(lab):
    return read_state(lab, ST_CASH_LO) | (read_state(lab, ST_CASH_HI) << 8)


def known_lm(lab, lid):
    b = read_state(lab, ST_KNOWN_LM + (lid >> 3))
    return 1 if (b & (0x80 >> (lid & 7))) else 0


def rtxt(lab, row):
    return lab.text(row, FONT)


def pack_model_attr(sec):
    bio = BIOME_IDX[sec.biome]
    wat = WATER_IDX[sec.water]
    return (sec.encounter << 6) | (sec.hazard << 4) | (wat << 2) | bio


class MockSaveKey24LC256:
    """Bit-accurate Microchip 24LC256 I2C EEPROM attached to RIOT Port 2 (SWCHA/SWACNT).

    Models Atari 2600 SaveKey / AtariVox hardware exactly:
      - Bit 2 ($04) = SDA (open-drain, pull-up)
      - Bit 3 ($08) = SCL (open-drain, pull-up)
      - SWACNT bit=1 drives line to SWCHA latch bit; bit=0 releases line to pull-up/slave.
    """
    def __init__(self, eeprom=None):
        self.mem = eeprom if eeprom is not None else bytearray([0xFF] * 0x8000)
        self.swcha_out = 0x00
        self.swacnt = 0x00
        self.prev_scl = 1
        self.prev_sda = 1
        self.slave_sda = 1       # 1 = released, 0 = slave pulling SDA low (ACK or data 0)
        self.state = "IDLE"      # IDLE, CTRL, ADDR_HI, ADDR_LO, WRITE, READ
        self.bit_cnt = 0
        self.shift = 0
        self.addr = 0
        self.ack_phase = False
        self.read_byte = 0xFF
        self.writes = 0
        self.reads = 0

    def attach(self, machine):
        orig_read = machine.read
        orig_write = machine.write
        sk = self

        def hooked_write(addr, v):
            a = addr & 0x1FFF
            if (a & 0x1000) == 0 and (a & 0x284) == 0x280:
                if (a & 3) == 0:
                    sk.swcha_out = v & 0xFF
                    sk._update_bus()
                elif (a & 3) == 1:
                    sk.swacnt = v & 0xFF
                    sk._update_bus()
            return orig_write(addr, v)

        def hooked_read(addr):
            v = orig_read(addr)
            a = addr & 0x1FFF
            if (a & 0x1000) == 0 and (a & 0x284) == 0x280 and (a & 3) == 0:
                # Port 2 bits 2 (SDA) and 3 (SCL) reflect wired-AND of master & slave
                m_sda = (sk.swcha_out & 0x04) if (sk.swacnt & 0x04) else 0x04
                m_scl = (sk.swcha_out & 0x08) if (sk.swacnt & 0x08) else 0x08
                sda = m_sda & (0x04 if sk.slave_sda else 0x00)
                v = (v & ~0x0C) | m_scl | sda
            return v

        machine.write = hooked_write
        machine.read = hooked_read

    def _update_bus(self):
        m_sda = 1 if ((self.swacnt & 0x04) == 0 or (self.swcha_out & 0x04)) else 0
        scl = 1 if ((self.swacnt & 0x08) == 0 or (self.swcha_out & 0x08)) else 0
        sda = m_sda & self.slave_sda

        # Detect START (SDA 1->0 while SCL=1) and STOP (SDA 0->1 while SCL=1)
        if self.prev_scl == 1 and scl == 1:
            if self.prev_sda == 1 and m_sda == 0:
                self.state = "CTRL"
                self.bit_cnt = 0
                self.shift = 0
                self.ack_phase = False
                self.slave_sda = 1
            elif self.prev_sda == 0 and m_sda == 1:
                self.state = "IDLE"
                self.ack_phase = False
                self.slave_sda = 1
        elif self.prev_scl == 0 and scl == 1:
            # Rising edge of SCL: sample incoming bit (or master ACK in READ)
            if self.state in ("CTRL", "ADDR_HI", "ADDR_LO", "WRITE"):
                if not self.ack_phase:
                    self.shift = ((self.shift << 1) | m_sda) & 0xFF
                    self.bit_cnt += 1
            elif self.state == "READ":
                if self.ack_phase:
                    # Master sent ACK (0) to continue reading, or NACK (1) to stop
                    if m_sda == 0:
                        self.addr = (self.addr + 1) & 0x7FFF
                        self.read_byte = self.mem[self.addr]
                        self.reads += 1
                    else:
                        self.state = "IDLE"
        elif self.prev_scl == 1 and scl == 0:
            # Falling edge of SCL: drive slave ACK or next READ data bit
            if self.state in ("CTRL", "ADDR_HI", "ADDR_LO", "WRITE"):
                if self.ack_phase:
                    self.ack_phase = False
                    self.slave_sda = 1
                    if self.state == "READ_PREP":
                        self.state = "READ"
                elif self.bit_cnt == 8:
                    b = self.shift
                    self.bit_cnt = 0
                    self.shift = 0
                    if self.state == "CTRL":
                        if b == 0xA0:
                            self.state = "ADDR_HI"
                            self.ack_phase = True
                            self.slave_sda = 0      # ACK!
                        elif b == 0xA1:
                            self.state = "READ"
                            self.ack_phase = False
                            self.read_byte = self.mem[self.addr]
                            self.reads += 1
                            self.bit_cnt = 0
                            self.slave_sda = 0      # ACK for $A1 (Wait: latch bit 7 on NEXT fall!)
                            self.state = "READ_ACK"
                        else:
                            self.state = "IDLE"
                            self.slave_sda = 1      # NACK!
                    elif self.state == "ADDR_HI":
                        self.addr = (b << 8) & 0x7F00
                        self.state = "ADDR_LO"
                        self.ack_phase = True
                        self.slave_sda = 0
                    elif self.state == "ADDR_LO":
                        self.addr = (self.addr & 0x7F00) | b
                        self.state = "WRITE"
                        self.ack_phase = True
                        self.slave_sda = 0
                    elif self.state == "WRITE":
                        self.mem[self.addr] = b
                        self.writes += 1
                        # 24LC256 wraps within 64-byte page!
                        self.addr = (self.addr & 0x7FC0) | ((self.addr + 1) & 0x3F)
                        self.ack_phase = True
                        self.slave_sda = 0
            elif self.state == "READ_ACK":
                # Finished 9th clock ACK after $A1 -> now drive bit 7 of first read byte!
                self.state = "READ"
                self.bit_cnt = 0
                self.ack_phase = False
                self.slave_sda = 1 if (self.read_byte & 0x80) else 0
            elif self.state == "READ":
                if self.ack_phase:
                    self.ack_phase = False
                    self.bit_cnt = 0
                    self.slave_sda = 1 if (self.read_byte & 0x80) else 0
                else:
                    self.bit_cnt += 1
                    if self.bit_cnt == 8:
                        self.ack_phase = True
                        self.slave_sda = 1          # release SDA so master sends ACK/NACK
                    else:
                        bit = (self.read_byte >> (7 - self.bit_cnt)) & 1
                        self.slave_sda = bit

        self.prev_scl = scl
        self.prev_sda = m_sda


def main():
    lab = labtest.Lab(ROM, SYM)
    res = []

    # ------------------------------------------------------------------ 1. TIA Title Theme
    AUDC0, AUDC1, AUDV0, AUDV1 = 0x15, 0x16, 0x19, 0x1A
    ch0_hits = 0
    ch1_hits = 0
    for _ in range(48):
        lab.frame()
        if lab.m.tia[AUDV0] > 0 and lab.m.tia[AUDC0] == 0x0C:
            ch0_hits += 1
        if lab.m.tia[AUDV1] > 0 and lab.m.tia[AUDC1] == 0x06:
            ch1_hits += 1
    res.append((ch0_hits > 10 and ch1_hits > 5,
                f"TIA Western Title 2-voice theme plays cleanly (lead={ch0_hits}, bass={ch1_hits} frames)"))

    # Start game -> Horizon Ride (Room 3)
    lab.press(fire=True)
    lab.frames(40)
    res.append((lab.z("room") == 3, f"entered Room 3 Horizon Ride (room={lab.z('room')})"))

    # ------------------------------------------------------------------ 2. TIA Ride Audio (Hoofbeats & Campfire)
    hoof_hits = 0
    for _ in range(24):
        lab.frame(stick="U")
        if lab.m.tia[AUDV1] > 0:
            hoof_hits += 1
    lab.frames(4)
    idle_quiet = (lab.m.tia[AUDV0] == 0 and lab.m.tia[AUDV1] == 0)
    res.append((hoof_hits >= 3 and idle_quiet,
                f"Horizon Ride hoofbeats active while riding ({hoof_hits} hits) & silent idle ({idle_quiet})"))

    # Make Camp -> campfire crackle active!
    lab.press("D")
    crackle_hits = 0
    for _ in range(40):
        lab.frame()
        if lab.m.tia[AUDV1] > 0:
            crackle_hits += 1
    res.append((crackle_hits >= 1 and (lab.z("gflags") & 0x80) != 0,
                f"Campfire crackle SFX plays while camped ({crackle_hits} pops)"))

    # ------------------------------------------------------------------ 3. SAVE TRAIL LOG (6507 -> Python exact match!)
    # Populate a rich mid-game camped state in ZP + RAM_STATE
    lab.m.ram[lab.sym["px"] - 0x80] = 5
    lab.m.ram[lab.sym["py"] - 0x80] = 9
    lab.m.ram[lab.sym["day"] - 0x80] = 14
    lab.m.ram[lab.sym["tick"] - 0x80] = 0
    lab.m.ram[lab.sym["gear"] - 0x80] = 0x12     # horse=2, canteen=1
    lab.m.ram[lab.sym["intact"] - 0x80] = 0xDA
    write_state(lab, ST_CASH_LO, 175)
    write_state(lab, ST_CASH_HI, 0)
    write_state(lab, ST_TOOLS, 0x05)             # Cutters + Binocs
    write_state(lab, ST_STORY, 4)
    write_state(lab, ST_RANK, 2)
    write_state(lab, ST_REP, 0x32)               # rep_iron=2, rep_range=3
    write_state(lab, ST_HEAT, 0x12)              # heat_wire=2, heat_range=1
    write_state(lab, ST_SIDE_BITS, 0x0B)

    # Build identical Python model Game and compute expected 25-digit code
    mg = GM.Game(0x1879, noise=0)
    mg.pos = (5, 9)
    mg.day = 14
    mg.tick = 0
    mg.cash = 175
    mg.horse = 2
    mg.canteen = 1
    mg.tools = 0x05
    mg.story = 4
    mg.intact_spans = 0xDA
    mg.rank = 2
    mg.rep_iron = 2
    mg.rep_range = 3
    mg.heat_wire = 2
    mg.heat_range = 1
    mg.sides_done = 0x0B
    mg.at_camp = True
    exp_code = LOG.code(mg)
    exp_digits = exp_code.replace(" ", "")

    # Open Camp & Trail Log Menu (DOWN while camped) -> Choice 0: SAVE TRAIL LOG (CODE)
    lab.press("D")
    lab.frames(48)
    cm_c0 = rtxt(lab, 38).strip()
    lab.press(fire=True)                         # Choice 0 = SAVE TRAIL LOG!
    lab.frames(95)                               # 25 frames Div10 + 18 half-lines draw

    hdr_s = rtxt(lab, 4).strip()
    row_g12 = rtxt(lab, 22).strip()
    row_g34 = rtxt(lab, 38).strip()
    row_g5 = rtxt(lab, 54).strip()
    msg_s = rtxt(lab, 64).strip()
    scr_groups = row_g12.split() + row_g34.split() + [row_g5.split()[0]]
    scr_digits = "".join(scr_groups)
    parsed = LOG.read(scr_digits)

    res.append((lab.z("room") == 9 and "SAVE TRAIL LOG" in cm_c0
                and "SAVE CODE" in hdr_s and "READY" in msg_s
                and scr_digits == exp_digits and parsed is not None,
                f"6507 Save Trail Log matches model/log.py bit-for-bit ({' '.join(scr_groups)} == {exp_code})"))

    # Press FIRE -> returns cleanly to Room 3 Horizon Ride
    lab.press(fire=True)
    lab.frames(14)
    res.append((lab.z("room") == 3, f"Save Trail Log FIRE returns cleanly to Horizon Ride (room={lab.z('room')})"))

    # ------------------------------------------------------------------ 4. LOAD TRAIL LOG (Invalid Rejection + Full Restore)
    # Navigate: Camp Menu -> Options (Choice 2!) -> Item 4 (LOAD: TRAIL LOG) -> Room 9 Load Mode!
    lab.press("D")                               # Camp Menu
    lab.frames(46)
    lab.press("D")                               # Choice 1: SAVE TO SAVEKEY
    lab.frames(14)
    lab.press("D")                               # Choice 2: OPTIONS
    lab.frames(14)
    lab.press(fire=True)                         # -> Room 1 Options
    lab.frames(46)
    opt_load = rtxt(lab, 46).strip()
    for _ in range(4):
        lab.press("D")
        lab.frames(8)                            # Item 4 = LOAD: TRAIL LOG <L/R>
    lab.press(fire=True)                         # -> Room 9 Load Mode!
    lab.frames(56)

    hdr_l = rtxt(lab, 4).strip()
    car_0 = rtxt(lab, 30)
    res.append((lab.z("room") == 9 and "TRAIL LOG" in opt_load
                and "LOAD CODE" in hdr_l and "^" in car_0,
                f"Options LOAD: TRAIL LOG enters Room 9 Load mode ({hdr_l!r})"))

    # Test 4a: All-zero code (seed == 0) -> press Fire -> INVALID LOG CODE!
    lab.press(fire=True)
    lab.frames(32)
    bad_msg = rtxt(lab, 64).strip()
    res.append((lab.z("room") == 9 and "INVALID LOG CODE!" in bad_msg,
                f"Invalid all-zero code rejected in Room 9 ({bad_msg!r})"))

    # Test 4b: Generate a rich custom code in Python with model/log.py!
    target_fields = {
        "seed": 0x42AF,
        "pos": 7 * 16 + 10,                      # K-8 Dry Well Canyon (10, 7)
        "day_step": 6,                           # day = 12
        "cash_step": 18,                         # cash = $180
        "horse": 2,                              # stamina = 16
        "canteen": 1,                            # water = 7
        "tools": 0x07,                           # Cutters + Splicer + Binocs
        "story": 5,                              # Splicer's Camp known!
        "spans": 0xBA,
        "rank": 3,                               # xp = 110
        "rep_iron": 2,
        "rep_range": 3,
        "heat_wire": 2,
        "heat_range": 1,
        "sides": 0x15,
    }
    py_code = LOG.encode(target_fields)
    py_digits = [int(ch) for ch in py_code.replace(" ", "")]
    py_restored = LOG.restore(py_code, noise=0)
    assert py_restored is not None

    # Drive the first 3 digits via real joystick UP & RIGHT presses!
    for idx in range(3):
        for _ in range(py_digits[idx]):
            lab.press("U")
            lab.frames(6)
        lab.press("R")
        lab.frames(8)
    pos_txt = rtxt(lab, 54).strip()
    res.append((lab.z("tl_pos") == 3 and "POS 04/25" in pos_txt
                and [read_state(lab, ST_LOG_DIG + i) for i in range(3)] == py_digits[:3],
                f"Joystick digit entry updates digits & POS indicator ({pos_txt!r})"))

    # Fill remaining 22 digits and test 1-digit tamper rejection first!
    for i in range(3, 25):
        write_state(lab, ST_LOG_DIG + i, py_digits[i])
    write_state(lab, ST_LOG_DIG + 24, (py_digits[24] + 1) % 10)  # flip last digit!
    lab.press(fire=True)
    lab.frames(32)
    tamper_msg = rtxt(lab, 64).strip()
    res.append((lab.z("room") == 9 and "INVALID LOG CODE!" in tamper_msg,
                f"Single-digit tampered code rejected by checksum ({tamper_msg!r})"))

    # Restore exact 25th digit & press FIRE -> full restore + LFSR seek -> ROOM_RIDE at dawn!
    write_state(lab, ST_LOG_DIG + 24, py_digits[24])
    lab.press(fire=True)
    lab.frames(65)                               # 7 frames decode + ~16 frames LFSR seek + RideInit

    r_seed = lab.z("seed") | (lab.z("seed", 1) << 8)
    r_pos = (lab.z("px"), lab.z("py"))
    r_day = lab.z("day")
    r_tick = lab.z("tick")
    r_cash = read_cash(lab)
    r_gear = lab.z("gear")
    r_stam = lab.z("stamina")
    r_wat = lab.z("water")
    r_tools = read_state(lab, ST_TOOLS)
    r_story = read_state(lab, ST_STORY)
    r_intact = lab.z("intact")
    r_rank = read_state(lab, ST_RANK)
    r_xp = read_state(lab, ST_XP)
    r_rep = read_state(lab, ST_REP)
    r_heat = read_state(lab, ST_HEAT)
    r_sides = read_state(lab, ST_SIDE_BITS)
    r_gflags = lab.z("gflags")
    r_theat = [read_state(lab, ST_TOWN_HEAT + i) for i in range(7)]
    exp_attr = pack_model_attr(B.sector(0x42AF, (10, 7)))
    r_attr = lab.z("sec_attr")

    lm_ok = all(known_lm(lab, lid) == 1 for lid in (0, 1, 2, 3, 4, 5, 6, 20, 8, 22, 9, 21, 7))
    match = (
        lab.z("room") == 3
        and r_seed == py_restored.seed
        and r_pos == py_restored.pos
        and r_day == py_restored.day
        and r_tick == 0
        and r_cash == py_restored.cash
        and r_gear == ((py_restored.canteen << 4) | py_restored.horse)
        and r_stam == py_restored.stamina
        and r_wat == py_restored.water
        and r_tools == py_restored.tools
        and r_story == py_restored.story
        and r_intact == py_restored.intact_spans
        and r_rank == py_restored.rank
        and r_xp == py_restored.xp
        and r_rep == ((py_restored.rep_range << 4) | py_restored.rep_iron)
        and r_heat == ((py_restored.heat_range << 4) | py_restored.heat_wire)
        and r_sides == py_restored.sides_done
        and r_gflags == 0xC0
        and r_theat == [py_restored.heat_wire] * 7
        and r_attr == exp_attr
        and lm_ok
    )
    res.append((match,
                f"Python Trail Log '{py_code}' restored bit-for-bit at Dawn "
                f"(seed=${r_seed:04X}, pos={r_pos}, D{r_day} T{r_tick}, ${r_cash}, "
                f"S{r_stam} W{r_wat}, st={r_story}, rk={r_rank}/xp={r_xp}, attr=${r_attr:02X})"))

    # ------------------------------------------------------------------ 5. SAVEKEY / ATARIVOX (Port 2 24LC256 I2C)
    # 5a. Without SaveKey attached -> NO SAVEKEY FOUND!
    lab.press("D")                               # Camp Menu (already camped at dawn!)
    lab.frames(46)
    lab.press("D")                               # Choice 1: SAVE TO SAVEKEY (P2)
    lab.frames(14)
    lab.press(fire=True)
    lab.frames(65)
    sk_none_msg = rtxt(lab, 54).strip()
    res.append((lab.z("room") == 9 and "NO SAVEKEY FOUND!" in sk_none_msg,
                f"Absent SaveKey cleanly reports error ({sk_none_msg!r})"))
    lab.press(fire=True)                         # return to Horizon Ride
    lab.frames(14)

    # 5b. Attach a fresh blank 24LC256 SaveKey -> populate rich FULL state (map, exact cash/day/xp/job!) -> Save!
    shared_eeprom = bytearray([0xFF] * 0x8000)
    sk1 = MockSaveKey24LC256(shared_eeprom)
    sk1.attach(lab.m)

    # Test blank SaveKey load first (via Options -> LOAD: SAVEKEY) -> NO VALID SAVE DATA!
    lab.press("D")
    lab.frames(46)
    lab.press("D")
    lab.frames(12)
    lab.press("D")
    lab.frames(12)
    lab.press(fire=True)                         # Options
    lab.frames(46)
    for _ in range(4):
        lab.press("D")
        lab.frames(8)
    lab.press("R")                               # toggle LOAD: TRAIL LOG -> LOAD: SAVEKEY!
    lab.frames(16)
    opt_sk = rtxt(lab, 46).strip()
    lab.press(fire=True)                         # -> Room 9 SaveKey Load on blank EEPROM!
    lab.frames(95)
    sk_blank_msg = rtxt(lab, 54).strip()
    res.append((lab.z("room") == 9 and "SAVEKEY" in opt_sk and "NO VALID SAVE DATA!" in sk_blank_msg,
                f"Blank SaveKey EEPROM rejected cleanly ({opt_sk!r} -> {sk_blank_msg!r})"))
    lab.press(fire=True)                         # back to Options
    lab.frames(20)
    lab.press(select=True)                       # resume Ride
    lab.frames(14)

    # Populate rich FULL state (including custom charted map bits, exact odd day 17, exact cash $237, job!)
    lab.m.ram[lab.sym["seed"] - 0x80] = 0xC3
    lab.m.ram[lab.sym["seed"] - 0x80 + 1] = 0x51
    lab.m.ram[lab.sym["px"] - 0x80] = 13
    lab.m.ram[lab.sym["py"] - 0x80] = 5
    lab.m.ram[lab.sym["az"] - 0x80] = 64
    lab.m.ram[lab.sym["day"] - 0x80] = 17
    lab.m.ram[lab.sym["water"] - 0x80] = 11
    lab.m.ram[lab.sym["stamina"] - 0x80] = 16
    lab.m.ram[lab.sym["gear"] - 0x80] = 0x22
    lab.m.ram[lab.sym["intact"] - 0x80] = 0x5A
    write_state(lab, 0x05, 0xA5)                 # custom ST_CHARTED bytes!
    write_state(lab, 0x12, 0x3C)
    write_state(lab, ST_KNOWN_LM + 1, 0xFF)      # custom discovered landmarks!
    write_state(lab, 0x23, 22)                   # custom ST_REPAIR[0]
    write_state(lab, ST_CASH_LO, 237)            # exact non-round cash $237!
    write_state(lab, ST_CASH_HI, 0)
    write_state(lab, ST_XP, 73)                  # exact non-round XP 73!
    write_state(lab, ST_RANK, 2)
    write_state(lab, 0x38, 3)                    # active delivery ST_JOB_DST = 3 (Cinder Flat)
    write_state(lab, 0x39, 58)                   # ST_JOB_PAY = $58
    write_state(lab, 0x5F, 4)                    # ST_SHOWS_WON = 4
    saved_ram_state = bytes(lab.m.e3ram[1][0:0x64])

    # Save to SaveKey from Camp Menu!
    lab.press("D")                               # Camp Menu
    lab.frames(46)
    lab.press("D")                               # Choice 1: SAVE TO SAVEKEY (P2)
    lab.frames(14)
    lab.press(fire=True)
    lab.frames(100)                              # 8 pack + 32 I2C write blocks + draw
    sk_saved_msg = rtxt(lab, 54).strip()
    magic_ok = (bytes(shared_eeprom[0x3000:0x3004]) == b"LSP1")
    res.append((lab.z("room") == 9 and "SAVED TO SAVEKEY!" in sk_saved_msg and magic_ok and sk1.writes == 128,
                f"SaveKey 128-byte full binary write succeeded ({sk_saved_msg!r}, writes={sk1.writes}, magic=LSP1)"))

    lab.finish(res)

    # 5c. Cold-boot a BRAND-NEW emulator with the SAME SaveKey EEPROM -> load full state bit-for-bit!
    lab2 = labtest.Lab(ROM, SYM)
    sk2 = MockSaveKey24LC256(shared_eeprom)
    sk2.attach(lab2.m)
    lab2.frames(8)
    lab2.press(select=True)                      # Title -> Options
    lab2.frames(46)
    for _ in range(4):
        lab2.press("D")
        lab2.frames(8)
    lab2.press("R")                              # LOAD: SAVEKEY <L/R>
    lab2.frames(14)
    lab2.press(fire=True)                        # Load 128-byte SaveKey save!
    lab2.frames(115)                             # 32 read + 8 verify + 8 unpack + LFSR seek -> Ride!

    sk_seed = lab2.z("seed") | (lab2.z("seed", 1) << 8)
    sk_ram_state = bytes(lab2.m.e3ram[1][0:0x64])
    sk_attr_exp = pack_model_attr(B.sector(0x51C3, (13, 5)))
    sk_full_ok = (
        lab2.z("room") == 3
        and sk_seed == 0x51C3
        and (lab2.z("px"), lab2.z("py")) == (13, 5)
        and lab2.z("az") == 64
        and lab2.z("day") == 17
        and lab2.z("tick") == 0
        and read_cash(lab2) == 237
        and read_state(lab2, ST_XP) == 73
        and read_state(lab2, 0x38) == 3
        and read_state(lab2, 0x39) == 58
        and sk_ram_state == saved_ram_state
        and lab2.z("sec_attr") == sk_attr_exp
    )
    res.append((sk_full_ok,
                f"Cold-boot SaveKey restore preserved ALL 100 RAM_STATE bytes + exact ZP bit-for-bit "
                f"(seed=${sk_seed:04X}, D{lab2.z('day')}, ${read_cash(lab2)}, XP={read_state(lab2, ST_XP)}, "
                f"job={read_state(lab2, 0x38)}/${read_state(lab2, 0x39)}, reads={sk2.reads})"))

    # 5d. Flip 1 byte in EEPROM -> rejected by rotl-xor checksum!
    shared_eeprom[0x3025] ^= 0x01
    lab2.press("D")                              # Camp Menu
    lab2.frames(46)
    lab2.press("D")
    lab2.frames(10)
    lab2.press("D")
    lab2.frames(10)
    lab2.press(fire=True)                        # Options
    lab2.frames(46)
    for _ in range(4):
        lab2.press("D")
        lab2.frames(8)
    lab2.press("R")
    lab2.frames(14)
    lab2.press(fire=True)                        # SaveKey Load on corrupted EEPROM
    lab2.frames(95)
    sk_corrupt_msg = rtxt(lab2, 54).strip()
    res.append((lab2.z("room") == 9 and "NO VALID SAVE DATA!" in sk_corrupt_msg,
                f"Corrupted SaveKey EEPROM rejected by checksum ({sk_corrupt_msg!r})"))

    lab2.finish(res)
    labtest.report(res)


if __name__ == "__main__":
    main()
