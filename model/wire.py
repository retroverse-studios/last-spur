"""The Wire, Witness Riders, and The Ghost Dispatch (SPEC.md).

Signature rule:
  - News and bounty heat along the Iron Line travel across any unbroken
    connected component of the 8 telegraph spans within half a day.
  - Cutting a span splits the network; towns on the far side of a cut do NOT
    receive wired news until Syndicate linemen repair the span.
  - Off the wire (Open Range), a witness spawns a physical WitnessRider in RAM
    moving sector-by-sector toward the nearest working Iron Line town.
  - The Ghost Dispatch: Mercer's northern line is cut at Pole Ten, so for law
    and news it counts as dead — except every 3rd night (day % 3 == 0), when
    the valley's splicer bridges Pole Ten with wax-sealed copper.
"""
from dataclasses import dataclass
from . import basin as B

LINEMAN_REPAIR_DAYS = 5     # Syndicate linemen repair a cut span after 5 days
GHOST_PERIOD_DAYS = 3       # Splicer bridges Pole Ten every 3rd night


@dataclass
class WitnessRider:
    pos: tuple              # current (x, y)
    target_town_id: int     # Iron Line town id they are riding toward
    heat_delta: int = 1     # how much wire heat they will report on arrival
    ttl: int = 24           # steps before giving up


def connected_towns(start_town_id, intact_mask):
    """Set of town IDs reachable from start_town_id over intact telegraph spans."""
    seen = {start_town_id}
    stack = [start_town_id]
    while stack:
        cur = stack.pop()
        for idx, (a, b, _) in enumerate(B.TELEGRAPH_SPANS):
            if not (intact_mask & (1 << idx)):
                continue
            nxt = b if cur == a else (a if cur == b else None)
            if nxt is not None and nxt not in seen:
                seen.add(nxt)
                stack.append(nxt)
    return seen


def circuits(intact_mask):
    """Partition all 7 Iron Line towns into live connected telegraph circuits."""
    remaining = {t.id for t in B.TOWNS}
    out = []
    while remaining:
        t0 = min(remaining)
        comp = connected_towns(t0, intact_mask)
        out.append(comp)
        remaining -= comp
    return out


def is_ghost_dispatch_night(day):
    """True every 3rd night when the splicer bridges Pole Ten."""
    return day > 0 and (day % GHOST_PERIOD_DAYS) == 0


def step_toward(src, dst):
    """Move 1 sector along Manhattan path from src toward dst."""
    x, y = src
    tx, ty = dst
    if x < tx:
        return (x + 1, y)
    if x > tx:
        return (x - 1, y)
    if y < ty:
        return (x, y + 1)
    if y > ty:
        return (x, y - 1)
    return src


def advance_witnesses(witnesses, intact_mask, steps=1):
    """Advance all in-flight WitnessRiders by `steps` sectors.

    Returns (remaining_witnesses, delivered_reports), where each report is
    (town_id, heat_delta, reachable_circuit_set).
    """
    remaining = []
    delivered = []
    for w in witnesses:
        pos = w.pos
        ttl = w.ttl
        target = B.LANDMARKS[w.target_town_id].pos
        arrived = False
        for _ in range(steps):
            if pos == target:
                arrived = True
                break
            pos = step_toward(pos, target)
            ttl -= 1
            if pos == target:
                arrived = True
                break
            if ttl <= 0:
                break
        if arrived:
            delivered.append((w.target_town_id, w.heat_delta,
                              connected_towns(w.target_town_id, intact_mask)))
        elif ttl > 0:
            remaining.append(WitnessRider(pos, w.target_town_id, w.heat_delta, ttl))
    return remaining, delivered
