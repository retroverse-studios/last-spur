"""Unit and simulation tests for Last Spur M1 Python reference model."""
from . import basin as B
from . import game as GM
from . import log as L
from . import riders
from . import rng
from . import wire as W


def test_lfsr_maximal_and_invertible():
    s = rng.START
    seen = set()
    for _ in range(1000):
        nxt = rng.step(s)
        assert rng.back(nxt) == s
        seen.add(nxt)
        s = nxt
    assert len(seen) == 1000


def test_salt_reach_invariant_across_500_seeds():
    """Rows y=0..3 MUST always be alkali with zero water (except Hidden Valley H-1)."""
    hv = B.BY_NAME["Hidden Valley"].pos
    for seed in range(1, 501):
        for y in range(B.SALT_REACH_ROWS):
            for x in range(B.W):
                sec = B.sector(seed, (x, y))
                assert sec.biome == "alkali"
                assert sec.is_salt_reach
                if (x, y) == hv:
                    assert sec.has_water
                else:
                    assert not sec.has_water


def test_landmarks_and_spans():
    assert len(B.LANDMARKS) == 24
    assert len(B.TOWNS) == 7
    assert len(B.TELEGRAPH_SPANS) == 8
    assert len(B.SIDE_STORIES) == 5
    # All 7 towns start connected in 1 live telegraph circuit
    assert len(W.circuits(0xFF)) == 1


def test_wire_cutting_splits_circuits_and_linemen_repair():
    # Cut spans 0 (Redwater-East Spur) and 6 (East Spur-Bitter) and 2 (East Spur-Cinder Flat):
    # Actually cutting spans 0, 2, 6 isolates East Spur Depot (id 1)!
    mask = 0xFF & ~((1 << 0) | (1 << 2) | (1 << 6))
    comps = W.circuits(mask)
    assert {1} in comps
    assert 0 not in W.connected_towns(1, mask)

    # Verify lineman auto-repair in Game
    g = GM.Game(42)
    g.cash = 200
    assert g.buy_tool("cutters")
    assert g.cut_wire(0)
    assert not (g.intact_spans & 1)
    for _ in range(W.LINEMAN_REPAIR_DAYS):
        g.make_camp()
    assert g.intact_spans & 1


def test_witness_rider_delivery_and_isolated_circuit():
    g = GM.Game(99)
    g.cash = 200
    g.buy_tool("cutters")
    # Isolate East Spur Depot (id 1) from Redwater (id 0) by cutting spans 0, 2, 6
    g.cut_wire(0)
    g.cut_wire(2)
    g.cut_wire(6)
    # Commit an off-wire crime right next to East Spur Depot (L-12 -> nearest town is East Spur L-13)
    g.pos = B.parse("L-12")
    g.report_crime(heat=1)
    assert len(g.witnesses) == 1
    assert g.witnesses[0].target_town_id == 1
    # Advance witnesses: East Spur gets hot, Redwater stays clean because spans were cut!
    g._tick_witnesses(steps=4)
    assert g.known_towns_heat[1] >= 1
    assert g.known_towns_heat[0] == 0


def test_ghost_dispatch_third_night():
    assert not W.is_ghost_dispatch_night(1)
    assert not W.is_ghost_dispatch_night(2)
    assert W.is_ghost_dispatch_night(3)
    assert W.is_ghost_dispatch_night(6)


def test_salt_reach_requires_upgrades():
    """A Tier-0 horse & canteen cannot cross the 4-row dry Salt Reach without collapsing."""
    g = GM.Game(77)
    g.pos = B.parse("H-5")
    g.water = GM.CANTEEN_CAP[0]
    g.stamina = GM.HORSE_STAMINA[0]
    for _ in range(4):
        if g.pos[1] > 0:
            g.move_step(0, -1)
    assert g.stats["collapses"] >= 1

    # With Horse Tier 2 & Canteen Tier 2, a 2-day dry crossing with camp succeeds!
    g2 = GM.Game(77)
    g2.horse = 2
    g2.canteen = 2
    g2.stamina = GM.HORSE_STAMINA[2]
    g2.water = GM.CANTEEN_CAP[2]
    g2.pos = B.parse("H-5")
    g2.tick = 0
    g2.move_step(0, -1)   # H-4 (day 1, tick 4)
    g2.move_step(0, -1)   # H-3 (day 1, tick 8)
    g2.move_step(0, -1)   # H-2 (day 1, tick 12)
    g2.make_camp()        # dry camp in the Reach!
    g2.move_step(0, -1)   # H-1 Hidden Valley (day 2, tick 4 -> spring water!)
    assert g2.pos == B.BY_NAME["Hidden Valley"].pos
    assert g2.stats["collapses"] == 0


def test_80bit_25digit_trail_log_roundtrip_and_tamper_rejection():
    g = GM.Game(0xBEEF)
    g.pos = B.parse("H-9")
    g.day = 24
    g.cash = 190
    g.horse = 2
    g.canteen = 3
    g.tools = GM.TOOL_BITS["cutters"] | GM.TOOL_BITS["splicer"]
    g.story = 5
    g.intact_spans = 0b10110111
    g.rank = 3
    g.rep_iron = 2
    g.rep_range = 3
    g.heat_wire = 1
    g.heat_range = 2
    g.sides_done = 0b10101
    g.make_camp()

    pw = L.code(g)
    groups = pw.split(" ")
    assert len(groups) == 5 and all(len(gr) == 5 and gr.isdigit() for gr in groups)

    restored = L.restore(pw, noise=123)
    assert restored is not None
    assert restored.seed == g.seed
    assert restored.pos == g.pos
    assert restored.tick == 0
    assert restored.cash == 190
    assert restored.horse == 2 and restored.canteen == 3
    assert restored.tools == g.tools
    assert restored.story == 5
    assert restored.intact_spans == g.intact_spans
    assert restored.rank == 3
    assert restored.rep_iron == 2 and restored.rep_range == 3
    assert restored.heat_wire == 1 and restored.heat_range == 2
    assert restored.sides_done == 0b10101

    # Single-digit tamper must fail checksum!
    raw = list("".join(groups))
    raw[10] = str((int(raw[10]) + 1) % 10)
    assert L.read("".join(raw)) is None


def test_story_rider_finishes_across_500_seeds():
    finished = 0
    for i in range(500):
        g = riders.play_story(1000 + i, ending="SPLICE" if (i & 1) else "PULL")
        if g.ending is not None:
            finished += 1
    assert finished == 500, f"only {finished}/500 completed"


def test_freeroam_rider_exercises_bounties_and_wire():
    total_contracts = 0
    total_cuts = 0
    total_mends = 0
    total_witnesses = 0
    for i in range(100):
        g = riders.play_freeroam(2000 + i)
        total_contracts += g.stats["contracts_done"]
        total_cuts += g.stats["wires_cut"]
        total_mends += g.stats["wires_mended"]
        total_witnesses += g.stats["witnesses_spawned"]
    assert total_contracts >= 300
    assert total_cuts >= 100
    assert total_mends >= 50
    assert total_witnesses >= 100


if __name__ == "__main__":
    tests = [(k, v) for k, v in sorted(globals().items()) if k.startswith("test_")]
    for name, fn in tests:
        fn()
        print(f"  ok    {name}")
    print(f"ALL {len(tests)} TESTS PASSED")
