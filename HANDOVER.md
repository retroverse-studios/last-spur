# Handover, 2026-12-06 (updated 2026-12-08)

Where *Last Spur* stands, for whoever (or whichever tool) picks it up next.

## State in one line

Design only. The spec is reviewed; no code, no ROM, no `kit/`, no `m0/` yet. Next job: **M0-1, the Horizon Ride test ROM.**

`origin` is `git@github.com:retroverse-studios/last-spur.git`. The audit fixes of 2026-12-08 (below) are in the working tree, not yet committed or pushed. The site in `site/` deploys to GitHub Pages on push; the last deploy passed.

## Read first

| File | Why |
| --- | --- |
| [`SPEC.md`](SPEC.md) | The game. Read **Travel**, **Steering** (under Time and riding), **How the dead wire talks**, **M0**, **Settled** and **Open questions** |
| [`PRIOR-ART.md`](PRIOR-ART.md) | Credits; corrected this session |
| [`../atari-game-design/PATTERN.md`](../atari-game-design/PATTERN.md) | The RetroVerse open-world pattern the spec applies (moved here from the old `../open-world`) |
| [`../long-haul/`](../long-haul/) | The sibling cartridge to copy structure from, especially `m0/galaxy/` |

## Decided this session (2026-12-06)

- **Pattern location:** references now point at `../atari-game-design/PATTERN.md`.
- **Wire routes and the Salt Reach are hand-placed, not seeded.** Wires follow fixed town positions; the Salt Reach is a band of northern rows, always alkali, never water.
- **How the ghost dispatch works:** valley riders splice Pole Ten with a battery overnight, send, and pull the splice before dawn. While bridged they overhear Syndicate traffic, which is where their foresight comes from.
- **Save only at camp;** witness riders on the road settle first.
- **Steering:** 8 compass headings with a **panning horizon** (a landmark's place across the screen is its bearing). **Fallback** if M0-1 shows panning won't fit: snap turning between the same 8 headings. *Enduro*-style trail steering rejected.
- **Travel:** free ride (~20 s a sector), gallop (2×, costs stamina and water), trail ride (fast travel to known places; time passes in full; encounters or new sightings interrupt), and rail between southern depots (the wire beats the train). No magic. Speeds are M1 targets.
- **Prior art:** Gunfight is by Manuel Polik; Stampede re-described; Desperado dropped (could not confirm it exists).

## Decided in the audit of 2026-12-08

These were made to close holes the audit found. They are proposals written into the spec as targets; the owner has not yet read them one by one.

- **Scale:** a day and night is about 4 minutes of play (6 sectors of daylight); alkali is half pace with no gallop; the Salt Reach is the 4 northern rows, which makes it a two-day crossing.
- **How the dispatch is sent:** Mercer's wire is whole from Pole Ten to the valley. A splicer camped near the pole bridges the break every third night. Nobody crosses the Reach to send.
- **Camp** is the Ride kernel standing still, not a fourth kernel. M0-1 proves it as its last step.
- **Trail log:** an 80-bit, 25-digit password of coarse values; the SaveKey keeps the full save. Heat is two values, wire and range. The password drops the sketched map.
- **Cartridge stays 256K;** the aim is depth, and 512K only if the build overflows.
- **Cut scenes:** 12 to 16 short scenes of 96×80 stills and cards at the story's turning points (owner's decision).
- **Companion book:** a printed in-world lore book, drafted before the card text; it never explains the ghost dispatch and the game never needs it (owner's decision). Its form is Open question 16.
- **Docs and site:** pattern links unlinked (the `atari-game-design` notebook is not published), spoiler warnings added, a How this was made note in the README, site accessibility and wording fixes.

## Still open (SPEC.md, Open questions)

Items 1–4 are from the first draft; 5–15 came from the 12-06 review, each with a proposal. The ones that matter soonest:

- **5. Trail log.** Budgeted; still to judge whether losing the map on a password restore is acceptable.
- **7. Scale.** How far away a landmark first shows.
- **8. Failure.** What losing a duel or running dry does.
- **9. Bounty heat.** What happens to shared heat when a cut span splits the Iron Line.
- **11–12. Story motive.** Why the dispatches start now, and why the Syndicate wants the Salt Reach (proposal: Mercer's spring is the only water stop).

None of these block M0-1.

## Next: M0-1, the Horizon Ride

Planned steps:

1. **Scaffold like Long Haul.** `python3 ../atari-lab-kit/tools/vendor.py .` copies the kit into `kit/` (check later with `python3 kit/tools/vendor.py --check`). Create `m0/ride/` with `src/`, `tools/`, a `Makefile` and a README, modelled on `../long-haul/m0/galaxy/`.
2. **The sky.** Scanline colour bands moving through noon, dusk, night, dawn. Confirm a steady 262 lines headless before going on.
3. **Ground and trail** scrolling as you ride.
4. **Landmarks:** a mesa, smoke plume and water tower that pan across the screen as you turn through 8 headings and grow as you ride toward a centred one. This is the real test: does smooth panning fit at 60 fps, zero flicker? If not, switch to snap turning and write down why.
5. **Horse and rider** in the foreground.
6. **Camp:** stop at night in the same kernel, with a fire and a seated rider, to prove camp needs no kernel of its own.
7. Judge by eye in Stella, record a GIF, note cycle counts per part in the README.

Then M0-2 (Redwater street) and M0-3 (showdown).

## Tools and machine notes

- **Installed:** `dasm` and `stella` (Homebrew), `python3`.
- **Headless checker:** Long Haul's `make check` runs `node ~/.claude/skills/atari-2600/scripts/check.mjs` (frames, joystick taps, register watches, screenshots). It is a plain Node script on disk, usable from any tool. The same skill folder has 2600 reference notes; the kit also has its own Python harness in `kit/tools/` (`run_rom.py`, `vcs.py`, `check_page.py`).
- **dasm include path:** Long Haul's Makefile finds `machines/atari2600` (vcs.h, macro.h) relative to the `dasm` binary. Copy that line.
- **External exFAT drive:** macOS writes `._*` AppleDouble files next to everything. They are gitignored; ignore them in listings.
- **`sed` here is GNU sed** (`sed -i`, not `sed -i ''`).
- **Commits:** the owner asks for each commit and push explicitly. Commit messages so far explain the why in a short body.
