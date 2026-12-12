"""Core rules and state machine for Last Spur (M1 reference model, whole numbers).

All tunable balance constants live at the top of this file. When the 6507 ROM
and this model disagree, one of them has a bug.
"""
from dataclasses import dataclass, field
from . import basin as B
from . import rng
from . import wire as W

# ------------------------------------------------------------------ TUNABLES
TICKS_PER_DAY = 24             # 0..11 daylight (2 min), 12..23 dusk/night (2 min)
DAYLIGHT_TICKS = 12

FREE_RIDE_TICKS = 2            # 6 sectors of daylight (12 / 2)
GALLOP_TICKS = 1               # 2x speed, costs extra stamina & water
ALKALI_TICKS = 4               # half free-ride speed, no gallop -> 3 sectors/day

HORSE_STAMINA = (8, 12, 16, 20)
HORSE_COST = (0, 60, 140, 260)
CANTEEN_CAP = (4, 7, 11, 16)   # Salt Reach 4-row dry crossing needs 9 water -> Tier 2+ (Tier 3 crosses from F-7 on 100% of seeds!)
CANTEEN_COST = (0, 35, 85, 160)

TOOL_BITS = {"cutters": 1, "splicer": 2, "glasses": 4, "heavy_iron": 8}
TOOL_COST = {"cutters": 40, "splicer": 55, "glasses": 65, "heavy_iron": 110}

RAIL_FARE = 15
BOUNTY_FINE = 30
COOL_COST = 35
DOCTOR_LOSS = 25
CASH_MAX = 630                 # fits 6-bit $10 steps in 80-bit trail log (63 * 10)

RANK_NAMES = ("Drifter", "Hand", "Gun", "Name", "Legend")
RANK_XP = (0, 20, 55, 110, 180)

# Main story stages (0..9 -> fits 4 bits in trail log):
#   0: fresh arrival at Redwater
#   1: got Clara's ghost dispatch at Redwater
#   2: inspected Pole Ten (warm wax & hoofprints)
#   3: learned Mercer's cipher from Retired Lineman
#   4: tapped Downed Relay (found Salt Reach route)
#   5: read Marshal's Archive (Iron>=2) OR Outlaw Ledger (Range>=2)
#   6: confronted/saved splicer (Second Dispatch)
#   7: entered the Salt Reach alkali crossing (y <= 2)
#   8: ENDING — SPLICED THE WIRE
#   9: ENDING — PULLED THE POLES
STORY_SPLICE = 8
STORY_PULL = 9


@dataclass
class Contract:
    kind: str                  # "bounty", "delivery", "outlaw"
    origin_id: int
    target_pos: tuple
    pay: int
    faction: str               # "iron" or "range"
    crime: bool = False        # outlaw jobs risk witness/wire heat


class Game:
    def __init__(self, seed, noise=0):
        self.seed = (seed & 0xFFFF) or rng.START
        self.coin = rng.Coin(rng.mix(self.seed, noise & 0xFFFF))

        self.pos = B.BY_NAME["Redwater"].pos
        self.day = 1
        self.tick = 0          # 0..23
        self.cash = 35

        self.horse = 0         # 0..3
        self.canteen = 0       # 0..3
        self.stamina = HORSE_STAMINA[0]
        self.water = CANTEEN_CAP[0]
        self.tools = 0         # 4-bit mask (TOOL_BITS)

        self.xp = 0
        self.rank = 0          # 0..4
        self.rep_iron = 1      # 0..3
        self.rep_range = 1     # 0..3
        self.heat_wire = 0     # 0..3 (shared across live Iron Line circuit)
        self.heat_range = 0    # 0..3 (carried off-wire by riders/bounty hunters)

        self.story = 0         # 0..9
        self.sides_done = 0    # 5-bit mask
        self.ending = None     # None, "SPLICE", or "PULL"
        self.at_camp = False   # True right after making camp (allows Trail Log save)

        # Telegraph state: all 8 spans intact at start
        self.intact_spans = 0xFF
        self.repair_due = {}   # span_id -> day Syndicate linemen mend it
        self.witnesses = []    # physical WitnessRiders in RAM
        self.known_towns_heat = {t.id: 0 for t in B.TOWNS}

        # Map & active work
        self.charted = {t.pos for t in B.TOWNS}
        self.known_landmarks = {t.id for t in B.TOWNS} | {B.BY_NAME["Pole Ten"].id}
        self.contract = None
        self.log = []          # optional human-readable trace lines
        self.trace_enabled = False

        # Telemetry for M1 verification
        self.stats = {
            "rides": 0, "gallops": 0, "trail_rides": 0, "rail_trips": 0,
            "camps": 0, "cold_camps": 0, "showdowns": 0, "showdowns_won": 0,
            "wires_cut": 0, "wires_mended": 0, "witnesses_spawned": 0,
            "witnesses_delivered": 0, "witnesses_outrun": 0, "collapses": 0,
            "contracts_done": 0, "ghost_nights": 0,
        }

    # ------------------------------------------------------------------ HELPERS
    def _note(self, msg):
        if self.trace_enabled:
            self.log.append(f"D{self.day:02d}:{self.tick:02d} {B.fmt(self.pos)} | {msg}")

    def has_tool(self, name):
        return bool(self.tools & TOOL_BITS[name])

    def sector(self, pos=None):
        return B.sector(self.seed, self.pos if pos is None else pos)

    def add_cash(self, delta):
        self.cash = max(0, min(CASH_MAX, self.cash + delta))

    def add_xp(self, amount):
        self.xp += amount
        for r in range(len(RANK_XP) - 1, -1, -1):
            if self.xp >= RANK_XP[r]:
                self.rank = r
                break

    def _advance_time(self, ticks):
        """Advance clock by ticks, handle day rollover, lineman repairs & ghost nights."""
        self.tick += ticks
        while self.tick >= TICKS_PER_DAY:
            self.tick -= TICKS_PER_DAY
            self.day += 1
            if W.is_ghost_dispatch_night(self.day):
                self.stats["ghost_nights"] += 1
            # Linemen repair cut spans whose due day arrived
            repaired = [sp for sp, due in self.repair_due.items() if self.day >= due]
            for sp in repaired:
                self.intact_spans |= (1 << sp)
                del self.repair_due[sp]
                self._note(f"Linemen mended span {sp} ({B.TELEGRAPH_SPANS[sp][2]})")

    def _tick_witnesses(self, steps=1):
        """Advance physical WitnessRiders in RAM; deliver wire heat on arrival."""
        if not self.witnesses:
            return
        before = len(self.witnesses)
        rem, delivered = W.advance_witnesses(self.witnesses, self.intact_spans, steps=steps)
        self.witnesses = rem
        expired = before - len(rem) - len(delivered)
        if expired > 0:
            self.stats["witnesses_outrun"] += expired
        for town_id, delta, circuit in delivered:
            self.stats["witnesses_delivered"] += 1
            self.heat_wire = min(3, self.heat_wire + delta)
            for tid in circuit:
                self.known_towns_heat[tid] = max(self.known_towns_heat[tid], self.heat_wire)
            self._note(f"Witness reached {B.LANDMARKS[town_id].name}; circuit {sorted(circuit)} now hot (wire={self.heat_wire})")

    def _chart_here(self):
        self.charted.add(self.pos)
        lm = B.BY_POS.get(self.pos)
        if lm is not None:
            self.known_landmarks.add(lm.id)
        # Field glasses reveal adjacent landmarks on the horizon!
        if self.has_tool("glasses"):
            x, y = self.pos
            for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                np = (x + dx, y + dy)
                if 0 <= np[0] < B.W and 0 <= np[1] < B.H:
                    self.charted.add(np)
                    nlm = B.BY_POS.get(np)
                    if nlm is not None:
                        self.known_landmarks.add(nlm.id)

    def _collapse(self, reason):
        """Failure rule (SPEC.md Open #8 proposal): wake at nearest town, poorer, day gone."""
        self.stats["collapses"] += 1
        town = B.nearest_town(self.pos)
        self._note(f"Collapsed ({reason}) -> woke at {town.name} doctor")
        self.pos = town.pos
        self.add_cash(-DOCTOR_LOSS)
        self.day += 1
        self.tick = 0
        self.stamina = HORSE_STAMINA[self.horse]
        self.water = CANTEEN_CAP[self.canteen]
        self.at_camp = False
        self._chart_here()

    # ------------------------------------------------------------------ TRAVEL
    def move_step(self, dx, dy, gallop=False):
        """Move 1 sector via Free Ride or Gallop. Returns True if step succeeded."""
        assert abs(dx) + abs(dy) == 1
        nx, ny = self.pos[0] + dx, self.pos[1] + dy
        if not (0 <= nx < B.W and 0 <= ny < B.H):
            return False

        self.at_camp = False
        dest_sec = B.sector(self.seed, (nx, ny))
        is_alkali = (dest_sec.biome == "alkali")
        night = (self.tick >= DAYLIGHT_TICKS)

        if is_alkali:
            gallop = False     # SPEC.md: alkali is half pace, no gallop!
            ticks = ALKALI_TICKS
            water_cost = 2
            stam_cost = 3 + (1 if night else 0)
        elif gallop:
            ticks = GALLOP_TICKS
            water_cost = 2
            stam_cost = 3 + (1 if night else 0)
            self.stats["gallops"] += 1
        else:
            ticks = FREE_RIDE_TICKS
            water_cost = 1
            stam_cost = 1 + (1 if night else 0)
            self.stats["rides"] += 1

        self.pos = (nx, ny)
        self.water = max(0, self.water - water_cost)
        self.stamina = max(0, self.stamina - stam_cost)
        self._advance_time(ticks)
        self._tick_witnesses(steps=1 if gallop else 2)
        self._chart_here()

        # Refill automatically at creeks/springs/towns!
        if dest_sec.has_water:
            self.water = CANTEEN_CAP[self.canteen]

        # Story stage 7 trigger: surviving deep into the Salt Reach (y <= 2)
        if self.story == 6 and ny <= 2 and self.water > 0 and self.stamina > 0:
            self.story = 7
            self.add_xp(15)
            self._note("Crossed into the Salt Reach alkali flats!")

        # Check dehydration / exhausted horse collapse
        if self.water == 0 and not dest_sec.has_water and is_alkali:
            self._collapse("ran dry in the alkali")
            return True
        if self.stamina == 0 and is_alkali:
            self._collapse("horse gave out in the alkali")
            return True

        # Trail encounter chance (higher at night or with heat)
        if dest_sec.landmark is None and not is_alkali:
            enc_chance = 10 + dest_sec.encounter * 6 + self.heat_range * 8
            if self.coin.chance(enc_chance):
                self._resolve_trail_encounter()
        return True

    def trail_ride(self, target_pos):
        """Fast-forward travel to a known place. Time, water & witnesses advance in full;
        stops if an encounter interrupts or stamina/water runs low."""
        self.stats["trail_rides"] += 1
        steps = 0
        while self.pos != target_pos and steps < 32:
            if self.stamina <= 3 or self.water <= 2:
                break
            nxt = W.step_toward(self.pos, target_pos)
            dx, dy = nxt[0] - self.pos[0], nxt[1] - self.pos[1]
            self.move_step(dx, dy, gallop=False)
            steps += 1
            # Stop if we hit a newly discovered landmark along the way
            lm = B.BY_POS.get(self.pos)
            if lm is not None and self.pos == target_pos:
                break
        return self.pos == target_pos

    def take_rail(self, dest_town_id):
        """Instant rail travel between southern Iron Line rail depots.
        Costs fare; if wanted on a live circuit reaching dest, a deputy meets the train!"""
        here = B.BY_POS.get(self.pos)
        dest = B.LANDMARKS[dest_town_id]
        if here is None or not here.has_rail or not dest.has_rail or here.id == dest.id:
            return False
        if self.cash < RAIL_FARE:
            return False

        self.at_camp = False
        self.add_cash(-RAIL_FARE)
        self.pos = dest.pos
        self._advance_time(2)          # fast rail hop
        self.water = CANTEEN_CAP[self.canteen]
        self.stamina = HORSE_STAMINA[self.horse]
        self.stats["rail_trips"] += 1
        self._chart_here()

        # The wire beats the train! Check if destination knows your wire heat
        if self.known_towns_heat.get(dest.id, 0) > 0:
            self._note(f"Deputy waiting on {dest.name} platform (wire beat the train!)")
            if self.cash >= BOUNTY_FINE:
                self.add_cash(-BOUNTY_FINE)
                self.heat_wire = max(0, self.heat_wire - 1)
                self.known_towns_heat[dest.id] = self.heat_wire
            else:
                self.quick_draw(difficulty=1, bounty_fight=True)
        return True

    # ------------------------------------------------------------------ CAMPCRAFT
    def make_camp(self, cold=False):
        """Make camp: settles witness riders in motion, rests horse, wakes at dawn.
        Enables Trail Log password saving."""
        if cold:
            self.stats["cold_camps"] += 1
        else:
            self.stats["camps"] += 1

        # Settle all witness riders in motion (SPEC.md: nothing in motion in Trail Log!)
        if self.witnesses:
            self._tick_witnesses(steps=24)
            self.witnesses = []

        sec = self.sector()
        if sec.has_water:
            self.water = CANTEEN_CAP[self.canteen]
        elif self.water > 0:
            self.water -= 1            # dry camp costs 1 water

        # Cold camp hides smoke from hunters but rests horse less
        restore = HORSE_STAMINA[self.horse] if not cold else max(4, (HORSE_STAMINA[self.horse] * 3) // 4)
        self.stamina = min(HORSE_STAMINA[self.horse], max(self.stamina, restore))

        # Advance cleanly to next dawn (tick 0)
        if self.tick > 0:
            self._advance_time(TICKS_PER_DAY - self.tick)
        else:
            self._advance_time(TICKS_PER_DAY)

        # Warm campfire smoke when hot on the range risks bounty hunters!
        if not cold and self.heat_range >= 2 and not sec.is_salt_reach:
            if self.coin.chance(64):
                self._note("Bounty hunter spotted camp smoke!")
                self.quick_draw(difficulty=1, bounty_fight=True)

        self.at_camp = True
        return True

    # ------------------------------------------------------------------ WIRE & LAW
    def cut_wire(self, span_id):
        """Cut an intact telegraph span using wire-cutters."""
        if not self.has_tool("cutters") or not (self.intact_spans & (1 << span_id)):
            return False
        self.intact_spans &= ~(1 << span_id)
        self.repair_due[span_id] = self.day + W.LINEMAN_REPAIR_DAYS
        self.rep_range = min(3, self.rep_range + 1)
        self.rep_iron = max(0, self.rep_iron - 1)
        self.stats["wires_cut"] += 1
        self._note(f"Cut telegraph span {span_id} ({B.TELEGRAPH_SPANS[span_id][2]})")
        return True

    def mend_wire(self, span_id):
        """Mend a cut telegraph span using splicer kit for Syndicate pay & standing."""
        if not self.has_tool("splicer") or (self.intact_spans & (1 << span_id)):
            return False
        self.intact_spans |= (1 << span_id)
        self.repair_due.pop(span_id, None)
        self.rep_iron = min(3, self.rep_iron + 1)
        self.add_cash(25)
        self.add_xp(10)
        self.stats["wires_mended"] += 1
        self._note(f"Mended telegraph span {span_id} (+$25)")
        return True

    def report_crime(self, heat=1):
        """Commit an outlaw act here: spreads over live wire if in town, or spawns a WitnessRider off-wire!"""
        here = B.BY_POS.get(self.pos)
        if here is not None and here.tier == "town":
            self.heat_wire = min(3, self.heat_wire + heat)
            for tid in W.connected_towns(here.id, self.intact_spans):
                self.known_towns_heat[tid] = max(self.known_towns_heat[tid], self.heat_wire)
            self._note(f"Crime in {here.name} wired to circuit (heat_wire={self.heat_wire})")
        else:
            self.heat_range = min(3, self.heat_range + heat)
            target = B.nearest_town(self.pos)
            self.witnesses.append(W.WitnessRider(self.pos, target.id, heat_delta=heat, ttl=16))
            self.stats["witnesses_spawned"] += 1
            self._note(f"Witness rider bolted toward {target.name}!")

    def cool_bounty(self):
        """Swap horse coat/gear at an outlaw camp to cool bounty heat."""
        here = B.BY_POS.get(self.pos)
        if here is None or not here.has_outlaw or self.cash < COOL_COST:
            return False
        self.add_cash(-COOL_COST)
        self.heat_wire = max(0, self.heat_wire - 2)
        self.heat_range = max(0, self.heat_range - 2)
        for tid in self.known_towns_heat:
            self.known_towns_heat[tid] = min(self.known_towns_heat[tid], self.heat_wire)
        self._note(f"Cooled bounty at {here.name} (wire={self.heat_wire}, range={self.heat_range})")
        return True

    # ------------------------------------------------------------------ SHOWDOWNS & CARDS
    def quick_draw(self, difficulty=0, bounty_fight=False):
        """Resolve a quick-draw showdown (weighted by Rank + heavy_iron)."""
        self.stats["showdowns"] += 1
        win_chance = 165 + self.rank * 16 + (28 if self.has_tool("heavy_iron") else 0) - difficulty * 28
        win_chance = max(64, min(240, win_chance))
        if self.coin.chance(win_chance):
            self.stats["showdowns_won"] += 1
            self.add_xp(12 + difficulty * 6)
            if not bounty_fight:
                self.add_cash(20 + difficulty * 10)
            return True
        self._collapse("lost a quick-draw showdown")
        return False

    def _resolve_trail_encounter(self):
        """Procedural trail card: parley, ride away, or showdown."""
        # Fast horse can ride away cleanly
        if self.horse >= 2 and self.coin.chance(140):
            return
        # High rank / rep can parley
        if (self.rank >= 2 or self.rep_range >= 2) and self.coin.chance(140):
            self.add_xp(4)
            return
        self.quick_draw(difficulty=0)

    # ------------------------------------------------------------------ GEAR & WORK
    def buy_horse(self):
        here = B.BY_POS.get(self.pos)
        if here is None or not here.has_livery or self.horse >= 3:
            return False
        # Tier 3 (Salt-Reach Thoroughbred) requires either outlaw camp OR Rank >= 2
        nxt = self.horse + 1
        if nxt == 3 and not here.has_outlaw and self.rank < 2:
            return False
        cost = HORSE_COST[nxt]
        if self.cash < cost:
            return False
        self.add_cash(-cost)
        self.horse = nxt
        self.stamina = HORSE_STAMINA[nxt]
        self._note(f"Bought Horse Tier {nxt} at {here.name} (-${cost})")
        return True

    def buy_canteen(self):
        here = B.BY_POS.get(self.pos)
        if here is None or here.tier != "town" or self.canteen >= 3:
            return False
        nxt = self.canteen + 1
        cost = CANTEEN_COST[nxt]
        if self.cash < cost:
            return False
        self.add_cash(-cost)
        self.canteen = nxt
        self.water = CANTEEN_CAP[nxt]
        self._note(f"Bought Canteen Tier {nxt} at {here.name} (-${cost})")
        return True

    def buy_tool(self, name):
        here = B.BY_POS.get(self.pos)
        if here is None or (here.tier != "town" and not here.has_outlaw):
            return False
        if self.has_tool(name) or self.cash < TOOL_COST[name]:
            return False
        self.add_cash(-TOOL_COST[name])
        self.tools |= TOOL_BITS[name]
        self._note(f"Bought {name} at {here.name} (-${TOOL_COST[name]})")
        return True

    def offer_contract(self):
        """Deterministically offer a saloon/sheriff/outlaw contract at the current landmark."""
        here = B.BY_POS.get(self.pos)
        if here is None or (here.tier != "town" and not here.has_outlaw):
            return None
        h = rng.mix(self.seed, here.id, self.day)
        if here.has_outlaw:
            # Outlaw raids hit Open Range ranches/stage wrecks off the wire -> spawn WitnessRiders!
            targets = [lm for lm in B.LANDMARKS if lm.tier == "range" and not lm.has_outlaw]
            dst = targets[h % len(targets)]
            pay = 50 + (h >> 4 & 3) * 10
            return Contract("outlaw", here.id, dst.pos, pay, "range", crime=True)
        # Town board: bounty or courier delivery
        if (h & 1) == 0:
            # Gear is reach (SPEC.md): northern badlands bounties (y < 7) open once you carry Canteen Tier 2+!
            min_y = 7 if self.canteen < 2 else 4
            targets = [lm for lm in B.LANDMARKS if lm.tier == "range" and lm.pos[1] >= min_y]
            dst = targets[(h >> 2) % len(targets)]
            pay = 40 + self.rank * 8 + (h >> 6 & 3) * 5
            return Contract("bounty", here.id, dst.pos, pay, "iron", crime=False)
        else:
            targets = [t for t in B.TOWNS if t.id != here.id]
            dst = targets[(h >> 2) % len(targets)]
            pay = 30 + B.dist(here.pos, dst.pos) * 4
            return Contract("delivery", here.id, dst.pos, pay, "iron", crime=False)

    def take_contract(self):
        if self.contract is not None:
            return False
        c = self.offer_contract()
        if c is None:
            return False
        self.contract = c
        lm = B.BY_POS.get(c.target_pos)
        if lm is not None:
            self.known_landmarks.add(lm.id)
        self._note(f"Took {c.kind} -> {B.fmt(c.target_pos)} (${c.pay})")
        return True

    def complete_contract(self):
        """Complete active contract when standing at its target sector."""
        c = self.contract
        if c is None or self.pos != c.target_pos:
            return False
        if c.kind == "bounty":
            if not self.quick_draw(difficulty=min(2, self.rank // 2)):
                return False
        if c.crime:
            self.report_crime(heat=1)
        self.add_cash(c.pay)
        self.add_xp(16)
        if c.faction == "iron":
            self.rep_iron = min(3, self.rep_iron + 1)
        else:
            self.rep_range = min(3, self.rep_range + 1)
        self.stats["contracts_done"] += 1
        self._note(f"Completed {c.kind} (+${c.pay})")
        self.contract = None
        return True

    def do_side_story(self):
        """Complete the regional side story at the current landmark if not yet finished."""
        here = B.BY_POS.get(self.pos)
        if here is None:
            return False
        for sid, title, lm_name, kind in B.SIDE_STORIES:
            if here.name == lm_name and not (self.sides_done & (1 << sid)):
                if kind == "bounty":
                    if not self.quick_draw(difficulty=1):
                        return False
                self.sides_done |= (1 << sid)
                self.add_cash(45)
                self.add_xp(22)
                if kind == "iron_or_range":
                    self.rep_range = min(3, self.rep_range + 1)
                self._note(f"Finished side story: {title}")
                return True
        return False

    # ------------------------------------------------------------------ MAIN STORY
    def advance_story(self, ending_choice="PULL"):
        """Check and advance the 8-waypoint Ghost Dispatch spine at current landmark."""
        here = B.BY_POS.get(self.pos)
        if here is None or self.ending is not None:
            return False

        if self.story == 0 and here.name == "Redwater":
            self.story = 1
            self.known_landmarks.add(B.BY_NAME["Pole Ten"].id)
            self.add_xp(10)
            self._note("WP1 Redwater Depot: Clara hands over the ghost dispatch strip")
            return True

        if self.story == 1 and here.name == "Pole Ten":
            self.story = 2
            self.known_landmarks.add(B.BY_NAME["Retired Lineman"].id)
            self.add_xp(15)
            self._note("WP2 Pole Ten: severed wire, warm wax & fresh hoofprints")
            return True

        if self.story == 2 and here.name == "Retired Lineman":
            self.story = 3
            self.known_landmarks.add(B.BY_NAME["Downed Relay"].id)
            self.add_xp(15)
            self._note("WP3 Retired Lineman: learned Mercer's private Morse cipher")
            return True

        if self.story == 3 and here.name == "Downed Relay":
            if not (self.has_tool("splicer") or self.has_tool("glasses")):
                return False
            self.story = 4
            self.known_landmarks.add(B.BY_NAME["Brimstone"].id)
            self.known_landmarks.add(B.BY_NAME["Red Jack's Roost"].id)
            self.add_xp(20)
            self._note("WP4 Downed Relay: traced buried wire route into the Salt Reach")
            return True

        if self.story == 4:
            if here.name == "Brimstone" and self.rep_iron >= 2:
                self.story = 5
                self.known_landmarks.add(B.BY_NAME["Splicer's Camp"].id)
                self.add_xp(20)
                self._note("WP5 Marshal's Archive (Brimstone): learned why Syndicate sealed Mercer's survey")
                return True
            if here.name == "Red Jack's Roost" and self.rep_range >= 2:
                self.story = 5
                self.known_landmarks.add(B.BY_NAME["Splicer's Camp"].id)
                self.add_xp(20)
                self._note("WP5 Outlaw Ledger (Red Jack's Roost): learned Syndicate's water-stop secret")
                return True
            return False

        if self.story == 5 and here.name in ("Splicer's Camp", "Pole Ten"):
            if not self.quick_draw(difficulty=1):
                return False
            self.story = 6
            self.known_landmarks.add(B.BY_NAME["Hidden Valley"].id)
            self.add_xp(25)
            self._note("WP6 Second Dispatch: survived ambush & learned the valley coordinates")
            return True

        if self.story == 7 and here.name == "Hidden Valley":
            if ending_choice == "SPLICE":
                self.story = STORY_SPLICE
                self.ending = "SPLICE"
                self.add_cash(250)
                self._note("WP8 Hidden Valley: SPLICED THE WIRE — railroad & fortune enter the Reach")
            else:
                self.story = STORY_PULL
                self.ending = "PULL"
                self._note("WP8 Hidden Valley: PULLED THE POLES — the valley stays off every map")
            self.add_xp(40)
            return True

        return False
