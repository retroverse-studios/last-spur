# Last Spur

An open-world Western for the **Atari 2600**. Ride a closing frontier across a territory too wide to see at once: steer by mesa and camp smoke under a shifting NTSC sky, ride into rail towns, camp at dusk, survive quick-draw showdowns, and live with a law that travels only as fast as a rider or a working telegraph wire.

**Status, 2026-12-13:** M0, M1, M2, M3, M4, M5, and **M6 (*The Ghost Dispatch*)** complete! All three 262-line colour kernel test ROMs are verified ([`m0/ride/`](m0/ride/), [`m0/street/`](m0/street/), [`m0/showdown/`](m0/showdown/)), the M1 Python reference model ([`model/`](model/)) passes 500/500 story seeds and 100 free-roam seeds, and the **M6 64K 3E game cartridge** ([`rom/`](rom/), `build/lastspur.bin`, 64K 3E) is playable start-to-finish across all **9 rooms**: 192-line Western Sunset Title, 96×80 Options & Seed, 192-line Colour Playfield Territory Map, 192-line Horizon Ride, 192-line Colour Town Street (all 7 towns, live/dead overhead wire), 96×80 Town Building Interiors, 192-line High Noon Quick-Draw Showdown (with 2-channel TIA audio), 96×80 People/Faction/Outlaw Camp/Trail Cards, and **Room 8: 96×80 Illustrated Cut Scene Theater** featuring all **8 *Ghost Dispatch* waypoints**, both faction branches (Brimstone Marshal's Archive & Red Jack's Outlaw Ledger), the live WP6 Showdown ambush, the Salt Reach Alkali Crossing, **10 bespoke 96×48 woodcut Western illustrations** with living animated details & TIA Morse sounder clicks, and both playable endings (**`SPLICE THE WIRE`** & **`PULL THE POLES`**) with Final Tally, matching the M1 model bit-for-bit (**13,008/13,008 frames at 262 scanlines**). Next is **M7** (80-bit Trail Log password save/restore, TIA Western music, printed manual & companion book).

## The idea in brief

- **Continuous frontier, not a board game.** Instead of hopping between nodes on a chart, you ride toward visible horizon landmarks—a water tower, a canyon notch, a column of camp smoke, circling buzzards—while the sky cycles from noon ochre through crimson dusk to starlight.
- **The wire and the trail.** Along the settled **Iron Line**, copper telegraph wire links the rail depots; word of a bounty or crime beats you to the next town by sundown. Out in the **Open Range**, there is no wire—only riders, smoke, and witnesses. Cut a wire to buy a day's head start, or mend a downed line to restore a town's circuit.
- **The mainline mystery: *The Ghost Dispatch*.** Three years ago, territorial surveyor Silas Mercer strung a private copper spur north into the dry Salt Reach and vanished. Ten miles north of Redwater the wire is snapped clean in two—yet once every few nights, a short Morse dispatch still clicks into the depot from past the break.
- **Pure 6507, 256K 3E cartridge.** Up to 256K of ROM (2K banks) and 32K of RAM, with no ARM coprocessor: 60fps zero-flicker colour TIA kernels for riding, town streets, and showdowns, paired with `atari-lab-kit`'s 96×80 high-res monochrome screens for the territory map, wanted posters, telegraph tape, and saloon conversations.

- **Deep story, told two ways.** Short cut scenes of 96×80 stills mark the story's turning points on the cartridge, and a printed companion book carries the basin's history, figures, places and legends without giving away the mystery.

## Read

| File | What |
| --- | --- |
| [`SPEC.md`](SPEC.md) | Specification: screens, territory, factions, the wire rule, travel, the mainline story, M0–M7 milestones. **Spoils the main story and its ending** |
| [`PRIOR-ART.md`](PRIOR-ART.md) | Commercial open-world inspirations, classic & homebrew Atari 2600 precedents, and what we claim is new |
| [`AI-USE.md`](AI-USE.md) | Which parts generative AI models made, what Michael did, and how the work is checked |
| [`site/`](site/) | Coming-soon landing page, published to GitHub Pages |

## Related

- [Long Haul](https://github.com/retroverse-studios/long-haul) — sibling open-world space cartridge; shares the RetroVerse open-world design pattern while deliberately diverging in travel, setting, and core loop.
- [Wake Diver](https://github.com/retroverse-studios/wake-diver) — first-person salvage cartridge built on `atari-lab-kit`.
- `atari-game-design` — shared RetroVerse game-design notebook, including the open-world pattern (`PATTERN.md`). Not yet published.
- [Atari Lab Kit](https://github.com/retroverse-studios/atari-lab-kit) — the 96×80 picture, 24-column text, card engine, and 3E 6507 test harness.

## Next: M0-1, the Horizon Ride

Planned steps:

1. **Scaffold like Long Haul.** `python3 ../atari-lab-kit/tools/vendor.py .` copies the kit into `kit/` (check later with `python3 kit/tools/vendor.py --check`). Create `m0/ride/` with `src/`, `tools/`, a `Makefile` and a README, modelled on `../long-haul/m0/galaxy/`.
2. **The sky.** Scanline colour bands moving through noon, dusk, night, dawn. Confirm a steady 262 lines headless before going on.
3. **Ground and trail** scrolling as you ride.
4. **Landmarks:** a mesa, smoke plume and water tower that pan across the screen as you turn through 8 headings and grow as you ride toward a centred one. This is the real test: does smooth panning fit at 60 fps, zero flicker? If not, switch to snap turning and write down why.
5. **Horse and rider** in the foreground.
6. **Camp:** stop at night in the same kernel, with a fire and a seated rider, to prove camp needs no kernel of its own.
7. Judge by eye in Stella, record a GIF, note cycle counts per part in `m0/ride/README.md`.

Then M0-2 (Redwater street) and M0-3 (showdown).

## Working notes: tools and this machine

- **Installed:** `dasm` and `stella` (Homebrew), `python3`.
- **Headless checker:** Long Haul's `make check` runs `node ~/.claude/skills/atari-2600/scripts/check.mjs` (frames, joystick taps, register watches, screenshots). It is a plain Node script on disk, usable from any tool. The same skill folder has 2600 reference notes; the kit also has its own Python harness in `kit/tools/` (`run_rom.py`, `vcs.py`, `check_page.py`).
- **dasm include path:** Long Haul's Makefile finds `machines/atari2600` (vcs.h, macro.h) relative to the `dasm` binary. Copy that line.
- **External exFAT drive:** macOS writes `._*` AppleDouble files next to everything. They are gitignored; ignore them in listings.
- **`sed` here is GNU sed** (`sed -i`, not `sed -i ''`).
- **Commits:** the owner asks for each commit and push explicitly. Commit messages so far explain the why in a short body.

## Who made this, and how

I have followed the Atari 2600 scene for years, mostly from the edges, and I am not an expert on this machine. The people credited in [`PRIOR-ART.md`](PRIOR-ART.md) are.

Working with generative AI models lets me make things I could not make on my own. The specification and the site here were drafted by generative AI models under my direction, and the code, pictures and sound will be made the same way. I review, edit and approve the work. [`AI-USE.md`](AI-USE.md) says which parts the models made and how the work is checked.

More of what I make this way is at [2600.retroverse.studio](https://2600.retroverse.studio/) and [worlds.retroverse.studio](https://worlds.retroverse.studio/), and I wrote about the method in [*Design the Game, Direct the AI*](https://michael-borck.github.io/design-the-game-direct-ai/).

## Licence

- **Source code, tools, and cartridge ROMs:** MIT ([`LICENSE`](LICENSE)).
- **Specification, story, manuals, and art:** CC BY-NC-SA 4.0 ([`LICENSE-DOCS`](LICENSE-DOCS)).
