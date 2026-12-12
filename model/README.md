# The Model (M1)

Milestone M1 of [`SPEC.md`](../SPEC.md): the complete rules of *Last Spur* in Python, using whole-number 6507-exact math. It is the reference model — when the 6507 cartridge ROM and this model disagree, one of them has a bug.

```sh
python3 -m model.test_model                # 10 unit & 500-seed invariant tests
python3 -m model.sim                       # 500 story seeds + 100 free-roam seeds
python3 -m model.sim --trace 42            # single story run, turn by turn
```

## Files

| File | What |
| --- | --- |
| [`rng.py`](rng.py) | 16-bit Galois LFSR (`$B400`, start `$ACE1`): invertible sector generation, `mix`, and `Coin` |
| [`basin.py`](basin.py) | 16×16 Cinder Basin (`A-1`..`P-16`), unseeded 4-row dry Salt Reach (`y=0..3`), 24 fixed landmarks (7 Iron Line towns, 13 Open Range, 4 Dead Line), 8 telegraph spans, 5 regional side stories |
| [`wire.py`](wire.py) | Live telegraph circuit connectivity (`connected_towns`, `circuits`), 5-day lineman repair, physical `WitnessRider` sector-by-sector movement, and 3rd-night Ghost Dispatch timing |
| [`game.py`](game.py) | Core rules & tunables: 24-tick day/night clock, free ride / gallop / trail ride / rail, camp & cold camp, water/stamina reach, wire cutting/mending, cooling bounties, quick-draw showdowns, contracts, side stories, and all 8 *Ghost Dispatch* waypoints |
| [`log.py`](log.py) | 80-bit, 25-digit numeric Trail Log (5 groups of 5 decimal digits), checksummed (`rotl ^ byte`), validated, and restored at camp at dawn |
| [`riders.py`](riders.py) | Automated `StoryRider` (8-waypoint spine to `SPLICE` or `PULL`) and `FreeRoamRider` (bounties, outlaw work, wire cutting/mending, witnesses, side stories) |
| [`sim.py`](sim.py) | Batch simulation runner and turn-by-turn story tracer |
| [`test_model.py`](test_model.py) | Automated verification suite (LFSR invertibility, Salt Reach invariants across 500 seeds, circuit splitting, witness isolation, Salt Reach upgrade gates, 80-bit Trail Log tamper rejection, 500-seed story completion) |

## Verified M1 Results (2026-12-12)

| Rider, seeds | Outcome | Days | Cash | Contracts | Charted | Showdowns won |
| --- | --- | --- | --- | --- | --- | --- |
| **StoryRider**, 500 | **500/500** (`SPLICE` 250, `PULL` 250) | 15–36 (median 23) | $0–$440 (median $212) | 4–12 (median 7) | median 65/256 | 3,590/4,749 (75.6%) |
| **FreeRoamRider**, 100 (60-day cap) | 100 still riding | 61 | $505–$630 (median $630) | 17–38 (median 26) | median 150/256 | 1,590/2,199 (72.3%) |

- **Wire & witnesses (FreeRoamRider, 100 seeds):** 200 telegraph spans cut, 101 mended, 661 witness riders spawned and tracked; median 5/5 regional side stories finished.
- **Salt Reach invariant:** Across all 500 seeds, rows `y = 0..3` are 100% dry alkali (except Mercer's spring at Hidden Valley `H-1`). A starting Tier-0 horse & canteen reliably collapses in the Reach; upgrading to Horse Tier 2+ and Canteen Tier 2–3 enables the 2-day dry crossing with a dry camp in the middle.
- **Trail Log:** Exact 80-bit budget from `SPEC.md` packs bijectively into 25 decimal digits (`5 × 5`), wakes at camp at dawn, and rejects single-digit corruption.

## Design Findings Surfaced by M1

1. **Southern biome distribution:** Making random `alkali` flats appear across the entire southern basin caused early riders to hit random dry walls near towns. Restricting random `alkali` flats to the northern transition badlands (`y = 4..6`) while keeping rows `y = 7..15` prairie/canyon/pine and rows `y = 0..3` the 100% dry Salt Reach gave clean geographic pacing across all 500 seeds.
2. **Gear is reach for town bounties:** Gating northern badlands bounties (`y < 7`) behind `Canteen Tier 2+` (rather than Rank) prevents early riders who earn Rank from story waypoints from being handed impossible dry-country bounties before they have a larger canteen.
3. **Staging at Downed Relay (`H-5`):** Aligning horizontally with `H-5` before pushing north into `y = 0..3` crosses the Salt Reach in the exact 4-row minimum (9 water including 1 dry camp), confirming why WP4 (`Downed Relay`) sits at `H-5` and tuning Canteen Tier 3 to 16 water so every seed can reach `H-1` cleanly from `Horse Thief Hollow` (`F-7`).
