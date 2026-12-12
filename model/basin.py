"""The Cinder Basin: 16x16 territory (A-1 to P-16), seeded sea + 24 written islands.

Coordinates:
  x in 0..15 -> columns A..P
  y in 0..15 -> rows 1..16 (y=0 is far North / Salt Reach; y=15 is far South)
  coord("H-13") -> (7, 12)

Unseeded invariants (SPEC.md):
  - Rows y=0..3 (4 northernmost rows) are ALWAYS the Salt Reach: biome=alkali
    and water=none (except Mercer's Hidden Valley at H-1, which has a spring).
  - The 7 Iron Line rail/stage towns and their 8 telegraph wire spans sit at
    fixed coordinates so every wire runs unbroken from depot to depot.
"""
from dataclasses import dataclass
from . import rng

W, H = 16, 16
SALT_REACH_ROWS = 4          # y = 0, 1, 2, 3 (4 northernmost rows)

BIOMES = ("alkali", "canyon", "prairie", "pine")
WATERS = ("none", "dry_wash", "creek", "spring")


def parse(code):
    """'H-13' -> (7, 12)."""
    col, row = code.split("-")
    return ord(col.upper()) - ord("A"), int(row) - 1


def fmt(pos):
    """(7, 12) -> 'H-13'."""
    x, y = pos
    return f"{chr(ord('A') + x)}-{y + 1}"


def dist(a, b):
    """Manhattan sector distance."""
    return abs(a[0] - b[0]) + abs(a[1] - b[1])


@dataclass(frozen=True)
class Landmark:
    id: int
    code: str
    pos: tuple
    name: str
    tier: str          # "town", "range", "dead_line"
    has_rail: bool = False
    has_water: bool = False
    has_livery: bool = False
    has_outlaw: bool = False
    one_thing: str = ""


# 24 fixed hand-written landmarks across the 16x16 Cinder Basin:
#   7 Rail & Stage Towns (Iron Line, south & mid-basin)
#  13 Open Range landmarks (canyons, dry wells, outlaw camps, ranches, mines)
#   4 Dead Line landmarks (north of Redwater across the Salt Reach)
_RAW_LANDMARKS = [
    # --- 7 Rail & Stage Towns (ids 0..6) ---
    (0,  "H-13", "Redwater",         "town", True,  True,  True,  False, "Last working rail spur; Clara Vance's telegraph office"),
    (1,  "L-13", "East Spur Depot",  "town", True,  True,  True,  False, "Syndicate railhead & territorial Marshal garrison"),
    (2,  "D-14", "Ironbridge",       "town", True,  True,  True,  False, "Trestle crossing where the southern main enters the basin"),
    (3,  "O-14", "Cinder Flat",      "town", True,  True,  False, False, "Coaling stop and freight yards on the eastern spur"),
    (4,  "B-11", "Copper Creek",     "town", False, True,  True,  False, "Stage town & copper-wire storehouse on the western feeder"),
    (5,  "F-10", "Brimstone",        "town", False, True,  False, False, "Mining camp on a short telegraph branch; Marshal archive annex"),
    (6,  "M-10", "Bitter Springs",   "town", False, True,  True,  False, "Border cattle town where Syndicate linemen stage north"),

    # --- 13 Open Range Landmarks (ids 7..19) ---
    (7,  "K-8",  "Dry Well Canyon",  "range", False, False, False, True,  "Off-wire outlaw watering ambush; swap coat/horse to cool heat"),
    (8,  "D-8",  "Retired Lineman",  "range", False, True,  False, False, "Mercer's old pole-climber; knows the private Morse cipher"),
    (9,  "N-6",  "Red Jack's Roost", "range", False, True,  True,  True,  "Open Range strongbox & outlaw ledger; fine salt-reach mounts"),
    (10, "C-6",  "Outlaw Ridge",     "range", False, False, False, True,  "High sandstone lookout that reveals surrounding range sectors"),
    (11, "J-11", "Stagecoach Wreck", "range", False, False, False, False, "Ambush site with locked Syndicate mailbag"),
    (12, "B-14", "Alkali Spring",    "range", False, True,  False, False, "Hidden sweet-water seep known to free ranchers"),
    (13, "E-12", "Preacher's Rock",  "range", False, True,  False, False, "Circuit preacher's camp; remembers every soul you spared"),
    (14, "G-15", "Old Mine Shaft",   "range", False, False, False, False, "Collapsed silver drift holding dynamite and surveyors' stakes"),
    (15, "N-12", "Coyote Wells",     "range", False, True,  False, False, "Ranchstead fighting Syndicate right-of-way fences"),
    (16, "A-9",  "Hangman's Notch",  "range", False, False, False, True,  "Bounty hunters' canyon camp; high-stakes showdowns"),
    (17, "J-6",  "Burnt Relay",      "range", False, False, False, False, "Torched Syndicate experiment shack with melted copper coils"),
    (18, "F-7",  "Horse Thief Hollow","range", False, True,  True,  True,  "Secret corral selling Salt-Reach Thoroughbreds off the wire"),
    (19, "O-8",  "Salt Flats Marker","range", False, False, False, False, "Mercer's weathered brass cairn pointing toward the Reach"),

    # --- 4 Dead Line Landmarks (ids 20..23, running north from Redwater) ---
    (20, "H-9",  "Pole Ten",         "dead_line", False, False, False, False, "The Break: wire cleanly severed, warm sealing wax & fresh hoofprints"),
    (21, "G-7",  "Splicer's Camp",   "dead_line", False, False, False, False, "Cold camp a night's ride from Pole Ten; ambush site for Dispatch #2"),
    (22, "H-5",  "Downed Relay",     "dead_line", False, False, False, False, "Sand-buried shack where Mercer's buried wire surfaces before the Reach"),
    (23, "H-1",  "Hidden Valley",    "dead_line", False, True,  False, False, "Spring-fed basin north of the Salt Reach; Silas Mercer's refuge"),
]

LANDMARKS = tuple(
    Landmark(i, c, parse(c), name, tier, rail, water, livery, outlaw, one)
    for (i, c, name, tier, rail, water, livery, outlaw, one) in _RAW_LANDMARKS
)
assert len(LANDMARKS) == 24

BY_POS = {lm.pos: lm for lm in LANDMARKS}
BY_NAME = {lm.name: lm for lm in LANDMARKS}
TOWNS = tuple(lm for lm in LANDMARKS if lm.tier == "town")
RAIL_TOWNS = tuple(lm for lm in TOWNS if lm.has_rail)

# 8 fixed telegraph wire spans linking the 7 Iron Line towns (1 bit each in 80-bit trail log!)
# Span index 0..7 -> (town_a_id, town_b_id, label)
TELEGRAPH_SPANS = (
    (0, 1, "Redwater - East Spur"),       # span 0 (Iron Line trunk)
    (0, 2, "Redwater - Ironbridge"),      # span 1 (Western trunk)
    (1, 3, "East Spur - Cinder Flat"),    # span 2 (Eastern trunk)
    (2, 4, "Ironbridge - Copper Creek"),  # span 3 (West stage feeder)
    (0, 5, "Redwater - Brimstone"),       # span 4 (North-west branch)
    (4, 5, "Copper Creek - Brimstone"),   # span 5 (West loop)
    (1, 6, "East Spur - Bitter Springs"), # span 6 (North-east branch)
    (3, 6, "Cinder Flat - Bitter Springs"),# span 7 (East loop)
)
assert len(TELEGRAPH_SPANS) == 8

# 5 hand-written regional side stories (1 bit each in 80-bit trail log!)
SIDE_STORIES = (
    (0, "Coyote Wells Fence War",   "Coyote Wells",     "iron_or_range"),
    (1, "The Locked Mailbag",       "Stagecoach Wreck", "iron_or_range"),
    (2, "Preacher's Lost Flock",    "Preacher's Rock",  "independent"),
    (3, "Silver Drift Claim",       "Old Mine Shaft",   "independent"),
    (4, "Bounty at Hangman's Notch","Hangman's Notch",  "bounty"),
)
assert len(SIDE_STORIES) == 5


@dataclass(frozen=True)
class Sector:
    pos: tuple
    biome: str
    hazard: int        # 0..3
    water: str
    encounter: int     # 0..3
    landmark: Landmark | None = None

    @property
    def is_salt_reach(self):
        return self.pos[1] < SALT_REACH_ROWS

    @property
    def has_water(self):
        if self.landmark is not None and self.landmark.has_water:
            return True
        return self.water in ("creek", "spring")


def sector(seed, pos):
    """Generate a sector from (seed, pos), overlaying Salt Reach & fixed landmarks."""
    x, y = pos
    assert 0 <= x < W and 0 <= y < H, pos
    lm = BY_POS.get(pos)
    st = rng.sector_state(seed, y * W + x)
    lo, hi = st & 0xFF, (st >> 8) & 0xFF

    if y < SALT_REACH_ROWS:
        # Unseeded Salt Reach invariant: always alkali flat, zero water!
        biome = "alkali"
        water = "none"
        hazard = 2 + (lo & 1)
        encounter = (hi & 1)
    else:
        # Rows 4..6 are the northern transition badlands (25% alkali flats);
        # rows 7..15 are the settled basin & open range (prairie, canyon, pine).
        if y < 7:
            biome = BIOMES[lo & 3]
        else:
            biome = ("prairie", "canyon", "prairie", "pine")[lo & 3]
        hazard = (lo >> 2) & 3
        wroll = (lo >> 4) & 7
        if biome == "alkali":
            water = "dry_wash" if wroll == 0 else "none"
        elif wroll < 2:
            water = "none"
        elif wroll < 4:
            water = "dry_wash"
        elif wroll < 7:
            water = "creek"
        else:
            water = "spring"
        encounter = (hi >> 4) & 3

    return Sector(pos, biome, hazard, water, encounter, lm)


def nearest_town(pos):
    """Return the closest Iron Line town Landmark to pos."""
    return min(TOWNS, key=lambda t: (dist(pos, t.pos), t.id))
