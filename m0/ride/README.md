# M0-1: The Horizon Ride

The first of the spec's three colour-kernel test ROMs ([`../../SPEC.md`](../../SPEC.md), "M0: three test ROMs first"). A plain 4K NTSC cartridge locked to 262 scanlines.

![Horizon Ride M0-1 — panning across the Cinder Basin, approaching landmarks, sunset, and night camp](ride.gif)

## Questions answered

1. **Does smooth horizon panning fit at 60 fps with zero flicker on a pure 6507?**
   **Yes.** Up to two simultaneous multi-colour landmarks (`P0`, `P1`) pan smoothly at 1-pixel resolution across all 8 compass headings (256 azimuth steps) in front of a 40-column asymmetrical panning distant mountain ridge (`PF0`/`PF1`/`PF2`), with zero flicker and 262 locked scanlines. Snap turning is **not** needed.
2. **Does Camp fit inside the same kernel?**
   **Yes.** Toggling camp freezes ground scroll, swaps foreground `P0`/`P1` from the overlaid multi-colour horse and rider to a seated rider and a 4-frame crackling campfire, and shifts the lower ground bands to a warm flickering firelight glow — using the exact same kernel with zero extra scanlines or code paths.

## Running it

```sh
make                      # build/ride.bin (plain 4K NTSC cartridge)
stella build/ride.bin     # judge by eye in Stella
make test                 # cycle-exact 6507 test: 628 frames, all 262 lines
make capture              # render build/shot_*.png stills and ride.gif
```

## Controls

| Input | Action |
| --- | --- |
| **Left / Right** | Pan horizon smoothly across 360° (8 compass headings); horse leans into turns |
| **Up** | Ride forward: scrolls perspective ground, animates 4-frame gallop, advances day/night clock, and approaches any centred landmark through 4 scales (Far → Mid → Near → Close) |
| **Down** | Back away from a centred landmark |
| **Fire** | Toggle **Camp** mode (halt horse, light crackling campfire with seated rider) |
| **Select** | Step time of day immediately through all 16 phases (Noon → Golden Hour → Sunset → Twilight → Starry Night → Dawn → Morning) |

## What it shows

- **NTSC day-night sky (72 lines):** 9 colour bands shifting across 16 time-of-day phases, with a panning Sun/Moon disc (`BL`) and twinkling night stars (`M0`, `M1`, plus sparse reflected `PF` constellations). Zero mid-screen `HMOVE` in the sky or horizon.
- **Horizon & landmarks (32 lines):** Three landmarks placed ~120° apart around the 256-unit compass so at most two ever enter the forward field of view simultaneously:
  - **Red Rock Mesa** (North, `az = 0`): stepped red-rock silhouette with sunlit cap and dark talus base.
  - **Camp Smoke Plume** (ESE, `az = 85`): animated 2-frame drifting smoke rising above a campfire glow that remains bright at night.
  - **Redwater Water Tower** (WSW, `az = 171`): conical roof, slatted tank with side spout, and cross-braced stilts.
  - Behind them sits a 64-column wrap-around **distant mountain/mesa ridge** packed into 3 elevation tiers of non-reflected 40-column playfield (`PF0`–`PF2` left and right).
- **Scrolling open-range ground (30 lines) + Foreground (40 lines):** Non-linear perspective depth bands (`UpperGndZ`, `FgGndZ`) with scattered passing sagebrush (`PF1`/`PF2`) rather than a fixed road. Foreground uses `P0` + `P1` at 2× width: layered multi-colour horse & rider in riding mode, or seated rider (`P0`) + 4-frame crackling campfire (`P1`) in camp mode.
- **Bottom compass & approach strip (12 lines):** Scrolling 40-column compass tick tape (double-wide tick at North), centre foresight pip that lights gold when a landmark is lined up, and an approach-distance / campfire status bar.

## Measurements (cycle-exact 6507)

- **Frame structure:** 3 VSYNC + 37 VBLANK + 192 Visible + 30 Overscan = **262 scanlines** (0 deviations across 628 test frames and 300 diagonal-stress frames).
- **Mid-screen `HMOVE` count:** **1** per frame (on line 137 of the ground transition, positioning foreground `P0`/`P1`).
- **RAM:** 100 of 128 bytes used; lowest stack pointer `$F7` (25 bytes of stack margin).
- **ROM:** 3,754 of 4,096 bytes used (342 bytes free, including page-aligned 256-byte landmark graphics block).
- **Hardware hygiene:** 0 bad reads, 0 bad writes, 0 timer overruns.

### Worst-case routine timings

| Routine | Worst-case cycles | Scanlines | Where it runs |
| --- | ---: | ---: | --- |
| `PackRidge01` (tiers 0 & 1) | 1,445 | 19.0 | VBLANK |
| `PackCompass` | 753 | 9.9 | Overscan |
| `PackRidge2` (tier 2) | 721 | 9.5 | Overscan |
| `PrepSkyAndLandmarks` | 681 | 9.0 | Overscan |
| `DrawSkyBand` (1 band of 9) | 594 | 7.8 | Visible kernel |
| `Pos` (1 object) | 151 | 2.0 | VBLANK / ground transition |
| `ReadInput` | 135 | 1.8 | Overscan |
| `PrepForeground` | 90 | 1.2 | VBLANK |
| `UpdateWorld` | 21 | 0.3 | Overscan |

- **VBLANK entry headroom:** 565–1,213 cycles (7.4–16.0 lines) free before `INTIM` expires.
- **Overscan entry headroom:** 75–492 cycles (1.0–6.5 lines) free before `INTIM` expires.

## What the spike found and fixed

- **Upper Ground loop timing:** The first draft's per-line scrub shift (`3× lsr` + two table reads) hit 78 cycles on alternating bands, stretching 29 ground lines to 48. Scaling `UpperGndZ` to test bit 6 via `BIT` (`bvc`) brought worst-case `.ug_loop` down to 72 cycles (4 cycles spare before `WSYNC`).
- **VBLANK / Overscan balance:** Packing all three 40-column ridge tiers plus the compass tape in one blanking window overran Overscan. Splitting tiers 0–1 into VBLANK and tier 2 + compass into Overscan gave both clean headroom.
- **Buffer isolation:** `PackOneTier` initially shared `cmp_pf` as scratch output, overwriting the compass tape with ridge tier 1 during VBLANK. Adding a dedicated 6-byte `pf_tmp` buffer isolated them cleanly.
- **Zero-seam colour transitions:** Shifting `COLUBK` from upper to lower horizon sky and from horizon to ground inside HBLANK eliminated 1-line left-edge colour seams spotted in the first rendered stills.

## What to judge by eye

- Does panning left and right through the 8 headings feel smooth and wide enough to read as open country?
- Do the Mesa, Camp Smoke Plume, and Water Tower read clearly as they grow from Far to Close?
- Does the NTSC sky cycle (Noon → Sunset → Starry Night → Dawn) feel right on a CRT / in Stella?
- Does stopping at night to camp feel atmospheric and clearly distinct from riding, even though it shares the same kernel?
