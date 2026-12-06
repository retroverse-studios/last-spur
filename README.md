# Last Spur

An open-world Western for the **Atari 2600**. Ride a closing frontier across a territory too wide to see at once: steer by mesa and camp smoke under a shifting NTSC sky, ride into rail towns, camp at dusk, survive quick-draw showdowns, and live with a law that travels only as fast as a rider or a working telegraph wire.

**Status, 2026-12-04:** scaffolded — first-draft spec ([`SPEC.md`](SPEC.md)), prior art and inspirations ([`PRIOR-ART.md`](PRIOR-ART.md)), and the coming-soon page ([`site/`](site/)). No ROM yet. M0 starts with three kernel test ROMs: the horizon ride, the town street, and the quick-draw showdown.

## The idea in brief

- **Continuous frontier, not a board game.** Instead of hopping between nodes on a chart, you ride toward visible horizon landmarks—a water tower, a canyon notch, a column of camp smoke, circling buzzards—while the sky cycles from noon ochre through crimson dusk to starlight.
- **The wire and the trail.** Along the settled **Iron Line**, copper telegraph wire links the rail depots; word of a bounty or crime beats you to the next town by sundown. Out in the **Open Range**, there is no wire—only riders, smoke, and witnesses. Cut a wire to buy a day's head start, or mend a downed line to restore a town's circuit.
- **The mainline mystery: *The Ghost Dispatch*.** Three years ago, territorial surveyor Silas Mercer strung a private copper spur north into the dry Salt Reach and vanished. Ten miles north of Redwater the wire is snapped clean in two—yet once every few nights, a short Morse dispatch still clicks into the depot from past the break.
- **Pure 6507, 256K 3E cartridge.** Up to 256K of ROM (2K banks) and 32K of RAM, with no ARM coprocessor: 60fps zero-flicker colour TIA kernels for riding, town streets, and showdowns, paired with `atari-lab-kit`'s 96×80 high-res monochrome screens for the territory map, wanted posters, telegraph tape, and saloon conversations.

## Read

| File | What |
| --- | --- |
| [`SPEC.md`](SPEC.md) | First-draft specification: screens, territory, factions, the wire rule, the mainline story, M0–M7 milestones |
| [`PRIOR-ART.md`](PRIOR-ART.md) | Commercial open-world inspirations, classic & homebrew Atari 2600 precedents, and what we claim is new |
| [`site/`](site/) | Coming-soon landing page, published to GitHub Pages |

## Related

- `../long-haul` — sibling open-world space cartridge; shares the RetroVerse open-world design pattern while deliberately diverging in travel, setting, and core loop.
- `../wake-diver` — first-person salvage cartridge built on `atari-lab-kit`.
- [`../atari-game-design`](../atari-game-design) — shared RetroVerse game-design notebook, including the open-world pattern (`PATTERN.md`).
- `../atari-lab-kit` — the 96×80 picture, 24-column text, card engine, and 3E 6507 test harness.

## Licence

- **Source code, tools, and cartridge ROMs:** MIT ([`LICENSE`](LICENSE)).
- **Specification, story, manuals, and art:** CC BY-NC-SA 4.0 ([`LICENSE-DOCS`](LICENSE-DOCS)).
