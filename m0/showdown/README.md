# M0-3: High Noon Showdown

The third of the spec's three colour-kernel test ROMs ([`../../SPEC.md`](../../SPEC.md), "M0: three test ROMs first"). A plain 4K NTSC cartridge locked to 262 scanlines with zero flicker and 2-channel TIA sound.

![High Noon Showdown M0-3 — standoff, sunset twitch tell, quick-draw bullet streak, and dusk duel](showdown.gif)

## What it proves

- **Two towering multi-colour gunslingers at 60 fps, zero flicker:** 30-row (60-scanline) silhouettes (`P0` and `P1` at 2× width) facing off across a dust-banded canyon horizon with a rolling tumbleweed, muzzle-flash glare, and a flying bullet streak (`M0`).
- **Tension and tell with TIA audio:** Channel 0 sweeps soft desert wind noise (`AUDC0 = $08`); Channel 1 beats a slow *lub-dub* heartbeat (`AUDC1 = $0C`) that quickens as the randomized standoff timer runs down. On the real flinch tell, the wind cuts dead with a crisp metallic hammer-click + leather slap, while a bright white steel glint flashes beside the opponent's holster. Firing unleashes a two-channel six-shooter crack and low-end echo.
- **Bluffs and fair draws:** **Drifter** never bluffs so you can learn the real flinch cleanly; **Gunhand** and **Deadeye** include a ~50% chance of a subtle false-twitch bluff (hat/shoulder dip, no holster glint, soft rustle). Drawing before the real tell wins the shot as **`SHOT FIRST!`**. Waiting for the real crouch-and-glint tell and drawing within the opponent's window lands a **`CLEAN DRAW!`** (or **`LIGHTNING!`** in ≤ 12 frames / ~200 ms). Waiting too long ends in **`TOO SLOW...`**.

## Running it

```sh
make                        # build/showdown.bin (plain 4K NTSC cartridge)
stella build/showdown.bin   # judge by eye and ear in Stella
make test                   # cycle-exact 6507 test: 902 frames, all 262 lines
make capture                # render build/shot_*.png stills and showdown.gif
```

## Controls

| Input | Action |
| --- | --- |
| **Fire** | Start standoff → hold steady and watch the opponent's hand/stance → press **Fire** the moment they make the real twitch tell! Press **Fire** after the result for a fresh standoff. |
| **Select** | Cycle opponent speed & lighting: **Drifter** (High Noon, ~730 ms window, no bluffs) → **Gunhand** (Sunset Canyon, ~500 ms, bluffs) → **Deadeye** (Deep Dusk, ~365 ms, bluffs) |
| **Left Difficulty** | **B (default):** solid 60 fps zero-flicker banner text; **A:** scanline banner text |

## Measurements (cycle-exact 6507)

- **Frame structure:** 3 VSYNC + 37 VBLANK + 192 Visible + 30 Overscan = **262 scanlines** (0 deviations across 1,083 test frames covering all 4 outcomes, bluffs, all 3 presets, bullet flight, and Left Difficulty A/B).
- **Visible zones:** 64 High-noon dust sky & sun + 32 Reflected canyon mesas & tumbleweed + 12 Far ground & sprite positioning + 60 Two-gunslinger showdown arena + 10 Foreground shadow & banner setup + 14 Banner (48-pixel 12-column text) = **192 lines**.
- **RAM:** 36 of 128 bytes used; lowest stack pointer `$FB`.
- **ROM:** 2,550 of 4,096 bytes used (1,546 bytes free).
- **Hardware hygiene:** 0 bad reads, 0 bad writes, 0 timer overruns.

### Worst-case routine timings & blanking headroom

| Routine / Window | Worst-case cycles | Scanlines |
| --- | ---: | ---: |
| `UpdateDuel` | 181 | 2.4 |
| `Pos` (1 object) | 128 | 1.7 |
| `UpdateAudio` | 119 | 1.6 |
| `PrepFrame` | 93 | 1.2 |
| **VBLANK entry headroom** | 2,506 | 33.0 free |
| **Overscan entry headroom** | 1,914–2,066 | 25.2–27.2 free |

## What the spike found and fixed

- **Variable-X bullet positioning jitter:** Positioning `M0` and `M1` back-to-back after `Pos(P1)` at `X = 114` spilled 1 scanline once `bullet_x` crossed `92` (263-line frames mid-shot). Consolidating the tracer to `M0` with a clean `WSYNC` between `Pos(P1)` and `Pos(M0)` locked every frame to 262 lines for all `bullet_x` from 0 to 159.
- **High-noon poncho contrast:** The first draft's tan poncho (`$F6`) matched High Noon `GndMid` (`$F6`). Shifting the upper poncho to pale cream/sand (`$FE`/`$FC`/`$EA`) made the silhouette pop across Noon, Sunset, and Dusk.

## What to judge by eye and ear

- Does the TIA wind + quickening heartbeat build genuine Western standoff tension in Stella and on a television?
- Is the difference between a false-twitch bluff (head/shoulder dip) and the real draw tell (deep crouch, white eye/holster glint, wind cutting out) clear and fair to read without a "DRAW" billboard?
- Do the three reaction speeds (Drifter, Gunhand, Deadeye) feel well-calibrated?
