"""The Trail Log: 80-bit, 25-digit numeric password for real consoles (SPEC.md).

Saved only at camp (after all in-flight witness riders settle), waking rested
at that camp at dawn. Entered as five groups of five decimal digits (00000 to
99999) by joystick or optional 12-key keypad.

Exact 80-bit layout (SPEC.md, "The trail log"):
  seed(16) + pos(8) + day_step(6) + cash_step(6) + horse(2) + canteen(2) +
  tools(4) + story(4) + spans(8) + rank(3) + rep_iron(2) + rep_range(2) +
  heat_wire(2) + heat_range(2) + sides(5) + check(8) = 80 bits.

Since 2^80 = 1,208,925,819,614,629,174,706,176 < 10^25, every 80-bit value
maps bijectively to 25 decimal digits (5 groups of 5).
"""
from . import basin as B
from . import game as GM

GROUPS, GROUP_LEN = 5, 5
DIGITS = GROUPS * GROUP_LEN          # 25 decimal digits

LAYOUT = (
    ("seed", 16),
    ("pos", 8),
    ("day_step", 6),                 # day // 2 (0..63 -> up to day 126)
    ("cash_step", 6),                # cash // 10 (0..63 -> up to $630)
    ("horse", 2),
    ("canteen", 2),
    ("tools", 4),
    ("story", 4),                    # 0..9
    ("spans", 8),                    # 8 telegraph spans, 1 = intact
    ("rank", 3),                     # 0..4
    ("rep_iron", 2),                 # 0..3
    ("rep_range", 2),                # 0..3
    ("heat_wire", 2),                # 0..3
    ("heat_range", 2),               # 0..3
    ("sides", 5),                    # 5 side stories finished
    ("check", 8),                    # rotl ^ byte checksum
)
TOTAL_BITS = sum(n for _, n in LAYOUT)
assert TOTAL_BITS == 80, TOTAL_BITS
assert (1 << TOTAL_BITS) < (10 ** DIGITS)


def can_log(g):
    """Trail log is offered at camp after witness riders settle."""
    return g.at_camp and not g.witnesses


def fields(g):
    return {
        "seed": g.seed & 0xFFFF,
        "pos": g.pos[1] * B.W + g.pos[0],
        "day_step": min(g.day // 2, 63),
        "cash_step": min(g.cash // 10, 63),
        "horse": g.horse,
        "canteen": g.canteen,
        "tools": g.tools & 0x0F,
        "story": g.story,
        "spans": g.intact_spans & 0xFF,
        "rank": g.rank,
        "rep_iron": g.rep_iron,
        "rep_range": g.rep_range,
        "heat_wire": g.heat_wire,
        "heat_range": g.heat_range,
        "sides": g.sides_done & 0x1F,
    }


def pack(v):
    bits = 0
    for name, n in LAYOUT:
        x = v.get(name, 0)
        assert 0 <= x < (1 << n), (name, x)
        bits = (bits << n) | x
    return bits


def check_of(bits):
    """8-bit rotl-xor checksum over the top 9 payload bytes (bits 79..8)."""
    payload = bits >> 8
    c = 0x5A
    for i in range(9):
        byte = (payload >> (8 * i)) & 0xFF
        c = ((c << 1) | (c >> 7)) & 0xFF
        c ^= byte
    return c


def unpack(bits):
    v = {}
    for name, n in reversed(LAYOUT):
        v[name] = bits & ((1 << n) - 1)
        bits >>= n
    return v


def encode(v):
    """Encode field dict into 5 groups of 5 decimal digits."""
    v = dict(v, check=0)
    bits = pack(v)
    bits |= check_of(bits)
    s = f"{bits:0{DIGITS}d}"
    return " ".join(s[i:i + GROUP_LEN] for i in range(0, DIGITS, GROUP_LEN))


def code(g):
    """Produce the 25-digit trail log for a camped Game."""
    assert can_log(g), "Trail log can only be recorded at camp"
    return encode(fields(g))


def possible(v):
    """Reject impossible states even if checksum collides."""
    if v["seed"] == 0:
        return False
    if v["story"] > GM.STORY_PULL:
        return False
    if v["rank"] >= len(GM.RANK_NAMES):
        return False
    return True


def read(text):
    """Parse 25 digits (with or without spaces) -> fields dict or None if invalid."""
    raw = "".join(text.split())
    if len(raw) != DIGITS or not raw.isdigit():
        return None
    bits = int(raw)
    if bits >= (1 << TOTAL_BITS):
        return None
    v = unpack(bits)
    if v["check"] != check_of(bits):
        return None
    if not possible(v):
        return None
    return v


def restore(text, noise=0):
    """Restore a Game at camp at dawn from a 25-digit trail log."""
    v = read(text)
    if v is None:
        return None
    g = GM.Game(v["seed"], noise=noise)
    g.pos = (v["pos"] % B.W, v["pos"] // B.W)
    g.day = max(1, v["day_step"] * 2)
    g.tick = 0                       # always wake at dawn!
    g.cash = v["cash_step"] * 10
    g.horse = v["horse"]
    g.canteen = v["canteen"]
    g.stamina = GM.HORSE_STAMINA[g.horse]
    g.water = GM.CANTEEN_CAP[g.canteen]
    g.tools = v["tools"]
    g.story = v["story"]
    g.ending = "SPLICE" if g.story == GM.STORY_SPLICE else ("PULL" if g.story == GM.STORY_PULL else None)
    g.intact_spans = v["spans"]
    g.rank = v["rank"]
    g.xp = GM.RANK_XP[g.rank]
    g.rep_iron = v["rep_iron"]
    g.rep_range = v["rep_range"]
    g.heat_wire = v["heat_wire"]
    g.heat_range = v["heat_range"]
    g.sides_done = v["sides"]
    g.at_camp = True
    # Reconstruct story-implied known landmarks & town heat
    g._chart_here()
    story_lms = [
        (1, "Pole Ten"), (2, "Retired Lineman"), (3, "Downed Relay"),
        (4, "Brimstone"), (4, "Red Jack's Roost"), (5, "Splicer's Camp"),
        (6, "Hidden Valley"),
    ]
    for req_stage, name in story_lms:
        if g.story >= req_stage:
            g.known_landmarks.add(B.BY_NAME[name].id)
    for tid in g.known_towns_heat:
        g.known_towns_heat[tid] = g.heat_wire
    return g
