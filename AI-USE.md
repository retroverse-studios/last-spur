# How AI was used to make Last Spur

Some people in the Atari 2600 scene would rather not play or support games made with AI. This page is here so they can decide with the facts in front of them. It will be updated as the game is built.

## Where the project is

*Last Spur* has a reviewed specification, a list of prior art, a coming-soon web page, a vendored copy of `atari-lab-kit` in [`kit/`](kit/), all three M0 colour-kernel test ROMs ([`m0/ride/`](m0/ride/), [`m0/street/`](m0/street/), [`m0/showdown/`](m0/showdown/) — including the first TIA audio), the complete **M1 Python reference model** in [`model/`](model/), and the **M2 3E game cartridge** in [`rom/`](rom/) (192-line full-colour Western Title, 96×80 warm-parchment Options & Seed, 192-line Colour Playfield Territory Map with 3 overlays, blinking player marker, and animated Trail Ride, and 192-line colour Horizon Ride with compass/gauges + solid 60fps 48-pixel gold banner matching the M1 model). M3+ (Town Street, Showdown, Economy, Telegraph gameplay, Story & Trail Log) are up next.

## What generative AI models did

- Drafted the specification ([`SPEC.md`](SPEC.md)), the prior-art list ([`PRIOR-ART.md`](PRIOR-ART.md)) and the README.
- Proposed many of the spec's details, among them the travel speeds, the length of a day, how the dead wire is made to talk, and the 80-bit trail log.
- Reviewed the spec for holes and contradictions, and wrote the fixes.
- Built the web page in [`site/`](site/), including the moving horizon at the top. That horizon is a drawing made in the browser. It is not captured from a ROM.
- Wrote the 6507 assembly, lookup tables, pixel art, TIA sound effects (M0-3 wind, heartbeat, draw snap, gunshot), headless cycle-exact tests, TIA frame capture scripts, and documentation for all three M0 test ROMs ([`m0/ride/`](m0/ride/), [`m0/street/`](m0/street/), [`m0/showdown/`](m0/showdown/)).
- Wrote the M1 Python reference model, 80-bit / 25-digit trail log codec, automated Story and Free-Roam riders, and 500-seed test suite in [`model/`](model/).
- Wrote the M2 32K 3E cartridge ROM ([`rom/`](rom/)): dual-mode 192-line colour + warm-parchment 96×80 fixed slice, table generator reading directly from `model/`, 6507 Galois LFSR and Cinder Basin engine (including Trail Ride routing), full-colour 192-line Western Title screen, 96×80 Options & Seed screen (with Scanlines/Flicker toggle), 192-line Colour Playfield Territory Map (4 regional bands, Terrain/Wire/Water overlays, blinking player marker, dual 48-pixel banners, and animated Trail Ride), full-192-line Horizon Ride kernel with compass/gauges and solid 60fps 48-pixel banner, cycle-exact parity tests, and TIA screenshot capture tool.

More than one model was used.

## What I did

I chose the game and its setting, directed the work, and decided what went in: the 256K cartridge with no ARM chip, the cut scenes, the companion book, and which of the models' proposals to keep. I review, edit and approve what the models produce. I am a long-time watcher of the scene, not a 2600 expert.

## What comes next

The code, the pictures, the sound and the manual will be made the same way: by generative AI models under my direction. I will check them by playing the game in Stella, in the browser, and from a Harmony cartridge on a real Atari 2600. I do not review code line by line; automated checks will do that job. Each will be listed here when it exists, with what the models did and what I did. The companion book will be listed here too.

## What AI did not make

The tools the game will be built and run with were written by people: the [dasm](https://dasm-assembler.github.io/) assembler and the [Stella](https://stella-emu.github.io/) emulator. So were the games this one learns from, which are credited with their authors in [`PRIOR-ART.md`](PRIOR-ART.md). No code, text, names, maps or artwork is taken from any of them.

## How the work is checked

- Michael Borck checks every game by playing it in Stella, in the browser, and from a Harmony cartridge on a real Atari 2600, early in the build (starting with M0-1, M0-2, and M0-3, played in Stella) and again when finished, with UnoCart and Wi-Fi cartridge testing planned next. I do not review the code line by line; the automated checks below do that job.
- All three M0 test ROMs ([`m0/ride/`](m0/ride/), [`m0/street/`](m0/street/), [`m0/showdown/`](m0/showdown/)) are checked by cycle-exact 6507 tests (`make test`, running `kit/tools/vcs.py`): 628 frames for M0-1, 629 frames for M0-2, and 1,083 frames for M0-3 — all locked to 262 scanlines with zero bad reads, zero bad writes, and zero timer overruns.
- The M1 Python reference model ([`model/`](model/)) is checked by automated tests (`python3 -m model.test_model` and `python3 -m model.sim`): 500/500 story seeds completed across both endings (`SPLICE` and `PULL`), 100 free-roam bounty & wire seeds, Salt Reach invariants across 500 seeds, telegraph circuit splitting and witness delivery, and 80-bit / 25-digit Trail Log round-trip and tamper rejection.
- The M2 3E cartridge ROM ([`rom/`](rom/)) is checked by cycle-exact 6507 tests (`make test`, running `kit/tools/vcs.py` against `model/`): 1,190/1,190 frames locked to 262 scanlines across the 192-line Western Title, 96×80 Options (Scanlines and 30Hz Flicker modes), 192-line Horizon Ride travel/camp + 48px solid banner, and the 192-line Colour Playfield Territory Map (Terrain, Wire, Water overlays, dual 48px banners, low-water Trail Ride guard, and multi-sector animated Trail Ride), with zero bad reads, zero bad writes, stack clear (`$F0` vs `$F0`), and bit-for-bit sector/travel/camp/Trail Ride parity with `model/`. M2 is being tested in Stella by Michael Borck.
- The authors, publishers and years in the prior-art list were checked in review. Mistakes may remain. If you find one, please [open an issue](https://github.com/retroverse-studios/last-spur/issues) or send a pull request.

## The project history

Most commits carry a co-author line that names the model which helped. The earliest do not. Treat the whole of *Last Spur* as made with AI help.
