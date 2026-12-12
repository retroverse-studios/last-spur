# M0-2: Redwater Main Street

The second of the spec's three colour-kernel test ROMs ([`../../SPEC.md`](../../SPEC.md), "M0: three test ROMs first"). A plain 4K NTSC cartridge locked to 262 scanlines with zero flicker.

![Redwater Main Street M0-2 — riding, hitching, walking to doorways, sunset, and night](street.gif)

## What it proves

- **Four distinct Western false-front buildings in colour at 60 fps, zero flicker:** Saloon, Telegraph Depot, Sheriff's Office, and Livery rendered with a 40-column asymmetrical playfield (`PF0`–`PF2`) and a mid-scanline `COLUPF` split at cycle 49/50 separating left-side cedar/redwood buildings from right-side sandstone/timber storefronts.
- **Mount, dismount, hitch, and door entry:** The rider can ride mounted along the street (`P0` horse + `P1` rider overlaid), press **Fire** to dismount and leave the horse hitched in place, walk freely to any of the four doorways (which light up warm gold when aligned), press **Up** to step inside, press **Down** or **Fire** to step back out, and return to the hitched horse to remount.
- **Hybrid status banner in the same frame:** Beneath the street sits a centred 48-pixel, 12-column text strip using `atari-lab-kit`'s 3×5 font (`REDWATER ST`, `FIRE: HITCH`, `SALOON UP`, `IN DEPOT`, `IN SHERIFF`, `FIRE: MOUNT`), leaving nearly 30 lines of VBLANK headroom and 23 lines of Overscan headroom for full town logic in M3.

## Running it

```sh
make                      # build/street.bin (plain 4K NTSC cartridge)
stella build/street.bin   # judge by eye in Stella
make test                 # cycle-exact 6507 test: 626 frames, all 262 lines
make capture              # render build/shot_*.png stills and street.gif
```

## Controls

| Input | Action |
| --- | --- |
| **Left / Right** | Ride mounted along Redwater Main Street, or walk on foot after dismounting |
| **Fire** | Dismount and hitch horse anywhere on the street; walk back beside your hitched horse and press Fire to mount up again; steps back outside when inside a building |
| **Up** | When on foot in front of a lit doorway, step inside that building |
| **Down** | When inside a building, step back out onto the street |
| **Select** | Cycle time of day: **Noon** → **Sunset** → **Night** (glowing amber windows + subtle winking Depot Morse lamp at dusk/night only) |
| **Left Difficulty** | **B (default):** solid 60 fps zero-flicker banner text (no blank lines); **A:** scanline banner text (blank even line between rows) |

## Measurements (cycle-exact 6507)

- **Frame structure:** 3 VSYNC + 37 VBLANK + 192 Visible + 30 Overscan = **262 scanlines** (0 deviations across 629 test frames covering Day, Sunset, Night, and Left Difficulty A/B).
- **Visible zones:** 44 Sky & telegraph wire + 76 Buildings (38 rows × 2 lines) + 8 Boardwalk & hitching rail + 40 Street (Horse & Rider) + 10 Street edge & banner setup + 14 Banner (48-pixel 12-column text) = **192 lines**.
- **RAM:** 46 of 128 bytes used; lowest stack pointer `$FD`.
- **ROM:** 3,700 of 4,096 bytes used (396 bytes free).
- **Hardware hygiene:** 0 bad reads, 0 bad writes, 0 timer overruns.

### Worst-case routine timings & blanking headroom

| Routine / Window | Worst-case cycles | Scanlines |
| --- | ---: | ---: |
| `PrepFrame` | 408 | 5.4 |
| `Pos` (1 object) | 151 | 2.0 |
| `ReadInput` | 124 | 1.6 |
| **VBLANK entry headroom** | 2,197–2,273 | 28.9–29.9 free |
| **Overscan entry headroom** | 1,773–1,872 | 23.3–24.6 free |

## What the spike found and fixed

- **Night palette page crossing:** Putting all nine 38-byte building colour tables under a single `ALIGN 256` caused `BldColLNgt` to cross a page boundary, adding 1 cycle to `(bld_cl),y` on 20 rows and stretching Night frames from 262 to 282 lines. Grouping each time-of-day palette (3 × 38 = 114 bytes) under `ALIGN 128` locked all three lighting phases to 262 lines.
- **48-pixel banner preload timing:** Preloading bytes 0–2 at cycles 21–35 on the blank Line A ran before the beam crossed `TX = 56`, drawing copies 0–1 on even lines. Waiting until cycle 57 (past `X = 103`) made all 12 columns crisp.
- **Single-loop zero-branch overlays:** Using page-aligned 38-byte pointers (`door_ptr`, `lamp_ptr`) lets Line A's tail update both the active doorway glow (`P0`) and the winking Telegraph Depot Morse lamp (`P1`) in 16 cycles with zero branches.

## What to judge by eye

- Do the four storefronts (Saloon, Telegraph Depot, Sheriff's Office, Livery) read clearly at a glance across Noon, Sunset, and Night?
- Does dismounting, leaving the horse hitched, walking to a lit doorway, and stepping inside feel natural with one joystick?
- Is the 12-column 48-pixel status banner legible and steady in Stella and on a CRT?
