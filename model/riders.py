"""Automated test riders for M1 verification (SPEC.md, Milestone M1).

  - play_story(seed): follows the 8-waypoint Ghost Dispatch spine, taking jobs
    to afford gear (splicer, Horse Tier 2+, Canteen Tier 2+), crossing the
    2-day dry Salt Reach, and reaching SPLICE or PULL.
  - play_freeroam(seed): ignores the main story; roams the Cinder Basin taking
    bounties, outlaw work, cutting/mending telegraph wires, cooling heat, and
    completing regional side stories.
"""
from . import basin as B
from . import game as GM
from . import wire as W


def _pick_step(g, target_pos, salt_push=False):
    """Choose the best adjacent step toward target_pos, preferring water / non-alkali
    when skirting the northern badlands."""
    x, y = g.pos
    cur_d = B.dist(g.pos, target_pos)
    cands = []
    for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
        nx, ny = x + dx, y + dy
        if not (0 <= nx < B.W and 0 <= ny < B.H):
            continue
        nd = B.dist((nx, ny), target_pos)
        if nd >= cur_d:
            continue
        sec = B.sector(g.seed, (nx, ny))
        # Prefer non-alkali (unless pushing across the Salt Reach) and sectors with water!
        pen = 0
        if sec.biome == "alkali" and not salt_push:
            pen += 4
        if not sec.has_water and g.water <= 3:
            pen += 2
        cands.append((pen, nd, nx, ny))
    if cands:
        cands.sort()
        return (cands[0][2], cands[0][3])
    return W.step_toward(g.pos, target_pos)


def _nearest_water_pos(pos):
    """Closest fixed landmark with reliable water (town, spring, or corral)."""
    sources = [lm for lm in B.LANDMARKS if lm.has_water and lm.pos[1] >= 4]
    return min(sources, key=lambda lm: (B.dist(pos, lm.pos), lm.id)).pos


def _travel_toward(g, target_pos, salt_push=False):
    """Advance one safe action toward target_pos (camping if tired/dark or riding rail)."""
    if g.pos == target_pos:
        return

    # Use Iron Line rail if both current pos and target are rail towns and we're clean!
    here = B.BY_POS.get(g.pos)
    dest = B.BY_POS.get(target_pos)
    if (here and dest and here.has_rail and dest.has_rail
            and g.cash >= GM.RAIL_FARE + 15
            and g.known_towns_heat.get(dest.id, 0) == 0):
        if g.take_rail(dest.id):
            return

    nxt = _pick_step(g, target_pos, salt_push=salt_push)
    dest_sec = B.sector(g.seed, nxt)
    alkali = (dest_sec.biome == "alkali")

    # Camp before collapsing in alkali or running low on stamina/night!
    if alkali:
        if g.stamina <= 4:
            g.make_camp(cold=False)
            return
    else:
        if g.stamina <= 2 or (g.tick >= GM.DAYLIGHT_TICKS and g.stamina <= 5):
            g.make_camp(cold=(g.heat_range >= 2))
            return

    dx, dy = nxt[0] - g.pos[0], nxt[1] - g.pos[1]
    conserve = (g.story in (6, 7) and g.pos[1] <= 7)
    use_gallop = (not alkali and not conserve and g.horse >= 1
                  and g.stamina >= 6 and g.water >= 7
                  and g.tick < GM.DAYLIGHT_TICKS)
    g.move_step(dx, dy, gallop=use_gallop)


def _shop_for_story(g):
    """Upgrade gear whenever standing at a town/livery with enough cash."""
    here = B.BY_POS.get(g.pos)
    if here is None:
        return
    if not g.has_tool("splicer") and g.cash >= GM.TOOL_COST["splicer"]:
        g.buy_tool("splicer")
    if g.canteen < 2 and g.cash >= GM.CANTEEN_COST[g.canteen + 1]:
        g.buy_canteen()
    if g.horse < 2 and here.has_livery and g.cash >= GM.HORSE_COST[g.horse + 1]:
        g.buy_horse()
    if g.story >= 4 and not g.has_tool("heavy_iron") and g.cash >= GM.TOOL_COST["heavy_iron"]:
        g.buy_tool("heavy_iron")
    if g.canteen < 3 and g.story >= 5 and g.cash >= GM.CANTEEN_COST[3]:
        g.buy_canteen()
    if g.horse < 3 and here.has_livery and g.story >= 5 and g.cash >= GM.HORSE_COST[3]:
        g.buy_horse()


def _story_target(g):
    """Choose the next destination for the StoryRider."""
    if g.story == 0:
        return B.BY_NAME["Redwater"].pos
    if g.story == 1:
        return B.BY_NAME["Pole Ten"].pos
    if g.story == 2:
        return B.BY_NAME["Retired Lineman"].pos
    if g.story == 3:
        if g.has_tool("splicer") and g.canteen >= 2 and g.horse >= 1:
            return B.BY_NAME["Downed Relay"].pos
        return None  # earn cash & buy splicer + Horse 1 + Canteen 2 before northern badlands!
    if g.story == 4:
        if g.rep_iron >= 2:
            return B.BY_NAME["Brimstone"].pos
        if g.rep_range >= 2:
            return B.BY_NAME["Red Jack's Roost"].pos
        return None  # do town contracts to earn faction trust
    if g.story == 5:
        if g.horse >= 1 and g.canteen >= 1:
            return B.BY_NAME["Splicer's Camp"].pos
        return None
    if g.story in (6, 7):
        # Need Horse Tier 2+ and Canteen Tier 3 (15 water) to cross the 4-row dry Salt Reach
        # cleanly on every seed! Stage at Horse Thief Hollow (F-7, water), align with column H
        # (H-5, Downed Relay) BEFORE stepping north into y=0..3 so we cross in 4 alkali rows!
        if g.horse >= 2 and g.canteen >= 3:
            if g.pos[1] >= 4 and g.water < 9:
                return B.BY_NAME["Horse Thief Hollow"].pos
            if g.pos[1] >= 4 and g.pos[0] != B.BY_NAME["Hidden Valley"].pos[0]:
                return B.BY_NAME["Downed Relay"].pos
            return B.BY_NAME["Hidden Valley"].pos
        return None
    return None


def play_story(seed, ending="PULL", max_days=120, trace=False):
    """Run an automated StoryRider from Redwater to the ending of The Ghost Dispatch."""
    g = GM.Game(seed)
    g.trace_enabled = trace
    steps = 0
    refilling = False

    while g.ending is None and g.day <= max_days and steps < 2500:
        steps += 1
        _shop_for_story(g)
        g.do_side_story()

        if g.advance_story(ending_choice=ending):
            continue

        # Finish active contract if we're at its destination
        if g.contract is not None and g.pos == g.contract.target_pos:
            g.complete_contract()
            _shop_for_story(g)
            continue

        # Dedicated water-refill state (only outside the Salt Reach crossing!)
        if g.pos[1] >= 4:
            if g.water <= 2:
                refilling = True
            elif g.water >= GM.CANTEEN_CAP[g.canteen] - 1:
                refilling = False
            if refilling:
                _travel_toward(g, _nearest_water_pos(g.pos))
                continue

        # Decide whether to pursue next story waypoint or earn cash/rep via contracts
        tgt = _story_target(g)
        if tgt is not None:
            if g.pos == tgt:
                if g.pos[1] >= 4 and (g.water < 10 or g.stamina < 12):
                    g.make_camp(cold=False)
                else:
                    g.advance_story(ending_choice=ending)
            else:
                # Stage cleanly at H-5 before entering the Salt Reach if we have plenty of water
                salt_push = (tgt == B.BY_NAME["Hidden Valley"].pos and g.pos[1] <= 4)
                if salt_push and g.pos[1] == 4 and g.tick >= 6 and g.water >= 10:
                    g.make_camp(cold=False)
                else:
                    _travel_toward(g, tgt, salt_push=salt_push)
            continue

        # Need cash, splicer, horse>=2, canteen>=3, or rep_iron>=2: work contracts!
        if g.contract is not None:
            _travel_toward(g, g.contract.target_pos)
        else:
            here = B.BY_POS.get(g.pos)
            if here is not None and here.tier == "town":
                if not g.take_contract():
                    # Ride to another rail town for fresh board
                    nxt_town = B.TOWNS[(here.id + 1) % len(B.TOWNS)]
                    _travel_toward(g, nxt_town.pos)
            else:
                _travel_toward(g, B.nearest_town(g.pos).pos)

    return g


def play_freeroam(seed, max_days=60, trace=False):
    """Run an automated FreeRoamRider who ignores the main story: bounties, outlaw jobs,
    cutting & mending telegraph wires, cooling heat, and completing side stories."""
    g = GM.Game(seed)
    g.trace_enabled = trace
    steps = 0
    side_targets = [B.BY_NAME[lm_name].pos for _, _, lm_name, _ in B.SIDE_STORIES]

    while g.day <= max_days and steps < 1800:
        steps += 1
        here = B.BY_POS.get(g.pos)

        # Shop for cutters, splicer, glasses, horse, canteen
        if here is not None:
            if not g.has_tool("cutters") and g.cash >= GM.TOOL_COST["cutters"]:
                g.buy_tool("cutters")
            if not g.has_tool("splicer") and g.cash >= GM.TOOL_COST["splicer"]:
                g.buy_tool("splicer")
            if not g.has_tool("glasses") and g.cash >= GM.TOOL_COST["glasses"]:
                g.buy_tool("glasses")
            if g.horse < 2 and here.has_livery and g.cash >= GM.HORSE_COST[g.horse + 1]:
                g.buy_horse()
            if g.canteen < 2 and here.tier == "town" and g.cash >= GM.CANTEEN_COST[g.canteen + 1]:
                g.buy_canteen()

            # Periodically cut or mend a telegraph span to exercise wire math!
            if here.tier == "town":
                for sid, (a, b, _) in enumerate(B.TELEGRAPH_SPANS):
                    if here.id in (a, b):
                        if (g.intact_spans & (1 << sid)) and g.has_tool("cutters") and g.stats["wires_cut"] < 2:
                            g.cut_wire(sid)
                            break
                        elif not (g.intact_spans & (1 << sid)) and g.has_tool("splicer") and g.stats["wires_mended"] < 2:
                            g.mend_wire(sid)
                            break

            # Cool bounty at outlaw camps when heat gets high
            if here.has_outlaw and (g.heat_wire >= 2 or g.heat_range >= 2):
                g.cool_bounty()

        g.do_side_story()

        if g.contract is not None and g.pos == g.contract.target_pos:
            g.complete_contract()
            continue

        # If hot and near outlaw camp, go cool bounty
        if g.heat_wire >= 2 and g.cash >= GM.COOL_COST:
            _travel_toward(g, B.BY_NAME["Dry Well Canyon"].pos)
            continue

        # Work active contract
        if g.contract is not None:
            _travel_toward(g, g.contract.target_pos)
            continue

        # Seek unfinished side stories when reasonably geared
        unfinished = [pos for idx, pos in enumerate(side_targets) if not (g.sides_done & (1 << idx))]
        if unfinished and g.horse >= 1 and (g.day % 3 == 0):
            _travel_toward(g, unfinished[0])
            continue

        # Visit an outlaw camp (Dry Well Canyon) to take outlaw jobs & test off-wire witnesses!
        if g.stats["witnesses_spawned"] < 2 and g.horse >= 1:
            if here is not None and here.has_outlaw:
                if g.take_contract():
                    continue
            else:
                _travel_toward(g, B.BY_NAME["Dry Well Canyon"].pos)
                continue

        # Otherwise visit a town or outlaw camp and take work!
        if here is not None and (here.tier == "town" or here.has_outlaw):
            if g.take_contract():
                continue
            nxt_town = B.TOWNS[(here.id + 1) % len(B.TOWNS)]
            _travel_toward(g, nxt_town.pos)
        else:
            _travel_toward(g, B.nearest_town(g.pos).pos)

    return g
