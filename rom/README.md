# Last Spur — Cartridge ROM (`rom/`)

The pure-6507 Atari 2600 **3E bankswitched cartridge** for *Last Spur*, built on a dual-mode 262-line NTSC 3E shell (`src/ls_fixed.inc`) that pairs full **192-line colour kernels** with `atari-lab-kit`'s proven **96×80 Scanlines / 30Hz Flicker** text & map engine in warm frontier parchment colours, verified against the M1 reference model (`../model/`).

Currently at **Milestone M2: Territory & Ride** (32K 3E / 16 × 2K slices, growing up to 256K / 128 slices through M3–M6).

## What is in M2

- **Room 0 — Full-Colour 192-Line Western Title (`src/title_color.inc`):** Twilight-to-crimson sunset gradient, bold 40-column **`LAST SPUR`** marquee, solid 60fps 48-pixel **`CINDER BASIN`** subtitle, silhouetted telegraph poles, mesa & lone rider against the sunset, and solid 48-pixel **`> SET OUT`** / **`OPTIONS`** menus.
- **Room 1 — 96×80 Warm Ivory-Gold Options & Seed (`src/options.inc`, `$1E`):** Editable 16-bit territory `SEED` (`1879` default), live **Display Option** (`SCANLINES` vs `FLICKER`, also synced live with the Left Difficulty console switch), `NEW GAME`, `BACK TO TITLE`, and controls legend.
- **Room 2 — Full-Colour 192-Line Playfield Territory Map (`src/map_kern.inc`, `src/map_logic.inc`):** The full 16×16 Cinder Basin (`A-1`..`P-16`) rendered in a dedicated 192-line NTSC colour playfield kernel with four regional bands (bone-white **Salt Reach** rows 0–3 with rust boundary, terracotta **Badlands**, sandstone **Open Range**, deep-earth **Iron Line**), a blinking crimson/white **Player Marker** (`P0`), hollow white **Cursor Frame** (`P1`), live Cyan Water / Gold Stamina gauge bars, TWO solid 60fps 48-pixel banners (cursor coordinate/name + overlay & action prompt), **animated Trail Ride (quick travel)** on Fire when pointing at any known town or charted sector (with exact `model/game.py:trail_ride` low-water/stamina safety stop and live trail plotting), and 3 colour overlays cycled by **SELECT**:
  - `TERRAIN`: gleaming gold known landmarks + sage-tan charted trails & Dead Line
  - `WIRE`: gleaming ivory towns + all 8 copper Bresenham telegraph spans (`8/8 OK`) + Dead Line
  - `WATER`: gold town pips + vivid spring-cyan creeks, springs, and town wells
- **Room 3 — Full-192-Line Horizon Ride (`src/ride_kern.inc`, `src/ride_logic.inc`):** Restores M0-1's full sweeping 7-band NTSC sky (56 lines), 2 real nearby Cinder Basin landmarks projected onto the horizon (Water Towers, Smoke Plumes, Mesas), 40-column asymmetrical panning ridge, wide biome-tinted scrolling desert, 18-row Horse & Rider or Night Campfire, a colour **Compass Needle + Cyan Water / Gold Stamina Gauge strip**, and ONE **solid 60fps 48-pixel gold status banner** (`H-13 REDWATR`, `H-9 POLE 10`, `CAMPED DAWN`, `CANTEEN FULL`).
- **M1-exact 6507 Engine (`src/basin.inc`):** 16-bit Galois LFSR (`$B400`), invertible `GalStep8`/`GalBack8`, incremental `GalSeekStep`, exact `DecodeSector` matching `../model/basin.py`, and exact `StepTravel` / `MakeCamp` / `TrailNextDir` matching `../model/game.py`.

## Controls (Stella / Atari 2600)

| Screen | Input | Action |
| --- | --- | --- |
| **Western Title** | Up / Down | Choose `SET OUT` or `OPTIONS` |
| | Fire | Start/resume Ride (`SET OUT`) or open Options (`OPTIONS`) |
| | Select | Open Options directly |
| **Options & Seed** | Up / Down | Move cursor (`SEED`, `DISP`, `NEW GAME`, `BACK TO TITLE`) |
| | Left / Right | Step `SEED` or toggle `SCANLINES` / `FLICKER` |
| | Fire | Randomize `SEED`, toggle `DISP`, start `NEW GAME`, or go back |
| | Reset | Return to Western Title |
| **Horizon Ride** | Left / Right | Pan 360° smoothly across the horizon |
| | Up | Ride forward across Cinder Basin sectors (breaks camp if camped) |
| | Down / Fire | Make Camp until dawn (or break camp) |
| | Select | Open 192-line Colour Territory Map |
| | Reset | Return to Western Title |
| **Territory Map** | Joystick | Move white cursor frame across `A-1`..`P-16` |
| | Select | Cycle colour overlays (`TERRAIN` → `WIRE` → `WATER`) |
| | Fire | **Trail Ride** (`F:RIDE`), **Make Camp** (`F:CAMP` if low supplies), or return to Horizon Ride (`F:BACK`) |
| | Reset | Return to Western Title |
| **Any screen** | Left Difficulty | Flip 96×80 screens between Scanlines (B) and 30Hz Flicker (A) live |

## Build, Test, Play

```bash
cd last-spur/rom
make             # generates tables from ../model/ and builds build/lastspur.bin (32K 3E)
make test        # runs 1,190-frame cycle-exact 6507 parity & 262-line verification (tests/test_m2.py)
make capture     # renders 6 full-192-line NTSC TIA PNG screenshots in build/
stella -type 3E build/lastspur.bin
```

> Note: pass `-type 3E` to Stella so it loads the 32K 3E cartridge with 3E RAM banks enabled.

## Slice & Zero-Page Budget (M2)

| Slice | Contents | Free Bytes |
| --- | --- | --- |
| `0` (`SL_TITLE`) | Room table + 192-line Western Title + marquee/panorama/48px tables | 588 |
| `1` (`SL_OPTS`) | 96×80 Warm Ivory-Gold Options & Seed | 1,667 |
| `2` (`SL_MAP`) | 192-line Colour Playfield Territory Map kernel + trampolines | 1,718 |
| `3` (`SL_RIDE`) | 192-line Horizon Ride colour kernel + aligned sprites/palettes | 58 |
| `4` (`SL_BASIN`) | Generated tables + M1-exact LFSR, sector decode, travel, camp, Trail Ride | 930 |
| `5` (`SL_RIDE_LOGIC`) | Ridge packer, horizon landmark projector, gauges, 48px banner builder | 24 |
| `6` (`SL_TEXT`) | 4×5 Font, 96×80 DrawStr, 48px PackBan48Impl & Options UI | 993 |
| `7` (`SL_MAP_LOGIC`) | Colour Map grid builder, 3 overlays, Trail Ride engine, dual 48px banners | 29 |
| `8..14` | Reserved for M3–M6 (Town Street, Showdown, Wire, Story, Audio) | 14,336 |
| `15` (Fixed) | `ls_fixed.inc` (Dual-mode 192-line Colour + 96×80 + MapGridKern + Ban48) | 343 |

- **Zero Page:** deepest room ends at `$F0` (stack lowest observed `$F0`, 16 bytes stack).
- **Timing:** 1,190/1,190 frames locked at **262 scanlines** across all 4 rooms (both Scanlines and 30Hz Flicker modes on 96×80 screens), 0 bad reads, 0 bad writes.
