# How AI was used to make Last Spur

Some people in the Atari 2600 scene would rather not play or support games made with AI. This page is here so they can decide with the facts in front of them. It will be updated as the game is built.

## Where the project is

*Last Spur* is complete across milestones **M0–M7**: a reviewed specification, a list of prior art, a coming-soon web page, a vendored copy of `atari-lab-kit` in [`kit/`](kit/), all three M0 colour-kernel test ROMs ([`m0/ride/`](m0/ride/), [`m0/street/`](m0/street/), [`m0/showdown/`](m0/showdown/)), the complete **M1 Python reference model** in [`model/`](model/), the **complete 64K 3E game cartridge** in [`rom/`](rom/) (all **10 rooms** playable start-to-finish, including the 80-bit / 25-digit Trail Log password save & restore and TIA Western music/SFX), the spoiler-free player manual ([`MANUAL.md`](MANUAL.md)), and the in-world companion lore book ([`COMPANION-BOOK.md`](COMPANION-BOOK.md)). Real-hardware playtesting on Harmony / UnoCart / Atari 2600 continues alongside browser play.

## What generative AI models did

- Drafted the specification ([`SPEC.md`](SPEC.md)), the prior-art list ([`PRIOR-ART.md`](PRIOR-ART.md)) and the README.
- Proposed many of the spec's details, among them the travel speeds, the length of a day, how the dead wire is made to talk, and the 80-bit trail log.
- Reviewed the spec for holes and contradictions, and wrote the fixes.
- Built the web page in [`site/`](site/), including the moving horizon at the top. That horizon is a drawing made in the browser. It is not captured from a ROM. Also the template that turns the manual, the gazetteer, the comics, the hint book and the other documents here into pages of the site, each with a PDF where it is worth keeping, using the studio's [landing kit](https://github.com/retroverse-studios/landing-kit).
- Wrote the 6507 assembly, lookup tables, pixel art, TIA sound effects (M0-3 wind, heartbeat, draw snap, gunshot), headless cycle-exact tests, TIA frame capture scripts, and documentation for all three M0 test ROMs ([`m0/ride/`](m0/ride/), [`m0/street/`](m0/street/), [`m0/showdown/`](m0/showdown/)).
- Wrote the M1 Python reference model, 80-bit / 25-digit trail log codec, automated Story and Free-Roam riders, and 500-seed test suite in [`model/`](model/).
- Wrote the M2–M7 64K 3E cartridge ROM ([`rom/`](rom/)): dual-mode 192-line colour + warm-parchment 96×80 fixed slice, table & woodcut artwork generators reading directly from `model/`, 6507 Galois LFSR and Cinder Basin engine (travel, alkali collapse, Trail Ride, cash/XP), full-colour 192-line Western Title screen, 96×80 Options & Seed screen (Scanlines/Flicker toggle, `RESUME GAME`, `LOAD TRAIL LOG`), 192-line Colour Playfield Territory Map (4 regional bands, Terrain/Wire/Water overlays with live cut spans & witness pips, blinking player marker, dual 48-pixel banners, animated Trail Ride & `F:CAMP`), full-192-line Horizon Ride kernel (`S W N E` compass header), 192-line Colour Town Street kernel (dismount/hitch, lit doorways, live day/sunset/night sky, Depot Morse lamp, live/dead overhead copper wire), 96×80 Town Building Interiors (Livery upgrades, Depot `$15` Rail travel, Wire Spurs Cut/Mend & Ghost Dispatch trigger, Saloon Talk/Heist/Deliveries, Sheriff local town heat/witness HUD), pure-6507 Wire & Law engine (`SL_WIRE`), 192-line High Noon Showdown kernel with 2-channel TIA audio (`SL_SHOW`, `SL_SHOW_LOGIC`), 96×80 People/Faction/Outlaw Camp/Camp Menu/Trail Card engine (`SL_CARD`, `SL_CARD_TXT`), 96×80 Illustrated Cut Scene Theater with 10 bespoke 96×48 woodcut illustrations, living animated details, TIA Morse sounder clicks, all 8 *Ghost Dispatch* waypoints & both endings (`SL_STORY`, `SL_ART0..3`), Room 9 80-bit / 25-digit Trail Log password encoder/decoder matching `model/log.py` bit-for-bit (`SL_TRAIL`, `SL_TRAIL_TXT`), Port 2 SaveKey / AtariVox 24LC256 I²C EEPROM driver storing full 128-byte binary saves (`SL_SAVEKEY`), 2-channel TIA Western Title theme & frontier hoofbeat/campfire SFX (`SL_AUDIO`), cycle-exact parity tests (`test_m2..test_m7`, including a bit-accurate Python 24LC256 I²C responder), and TIA screenshot capture tool.
- Drafted the player Instruction Manual ([`MANUAL.md`](MANUAL.md)) and spoiler-free in-world Companion Lore Book ([`COMPANION-BOOK.md`](COMPANION-BOOK.md)).
- Drafted the account of how the game was made ([`MAKING-OF.md`](MAKING-OF.md)), from the commit history, the spec and my saved prompts.

More than one model was used.

## What I did

I chose the game and its setting, directed the work, and decided what went in: the 256K cartridge with no ARM chip, the cut scenes, the companion book, and which of the models' proposals to keep. I review, edit and approve what the models produce. I am a long-time watcher of the scene, not a 2600 expert.

## What comes next

The code, the pictures, the sound and the manual will be made the same way: by generative AI models under my direction. I will check them by playing the game in Stella, in the browser, and from a Harmony cartridge on a real Atari 2600. I do not review code line by line; automated checks will do that job. Each will be listed here when it exists, with what the models did and what I did. The companion book will be listed here too.

## The song

*Pole Ten*, the song on the game's page, is not in the cartridge. Generative AI models wrote its words, from the companion book, and made its music and singing. Michael Borck picked it by ear from three takes. [How the song was made](https://third-voice.retroverse.studio/making-of.html) is told in the Third Voice project, which keeps a song for each game.

## The trailer

The trailer at the top of the game's page was made with [Trailerwright](https://github.com/retroverse-studios/trailerwright). The gameplay and the game's sounds in it are recorded from the real cartridge, played by a script of button presses. Generative AI models wrote the narration and the shot list, painted the pictures, made the music and spoke the words. Michael Borck set its shape, watched it and approved it. None of it is in the cartridge.

## What AI did not make

The tools the game will be built and run with were written by people: the [dasm](https://dasm-assembler.github.io/) assembler and the [Stella](https://stella-emu.github.io/) emulator. The site's book pages are read from markdown by [pandoc](https://pandoc.org/) and printed to PDF by Chrome. So were the games this one learns from, which are credited with their authors in [`PRIOR-ART.md`](PRIOR-ART.md). No code, text, names, maps or artwork is taken from any of them.

## How the work is checked

- Michael Borck checks every game by playing it in Stella, in the browser, and from a Harmony cartridge on a real Atari 2600, early in the build (starting with M0-1, M0-2, and M0-3, played in Stella) and again when finished, with UnoCart and Wi-Fi cartridge testing planned next. I do not review the code line by line; the automated checks below do that job.
- All three M0 test ROMs ([`m0/ride/`](m0/ride/), [`m0/street/`](m0/street/), [`m0/showdown/`](m0/showdown/)) are checked by cycle-exact 6507 tests (`make test`, running `kit/tools/vcs.py`): 628 frames for M0-1, 629 frames for M0-2, and 1,083 frames for M0-3 — all locked to 262 scanlines with zero bad reads, zero bad writes, and zero timer overruns.
- The M1 Python reference model ([`model/`](model/)) is checked by automated tests (`python3 -m model.test_model` and `python3 -m model.sim`): 500/500 story seeds completed across both endings (`SPLICE` and `PULL`), 100 free-roam bounty & wire seeds, Salt Reach invariants across 500 seeds, telegraph circuit splitting and witness delivery, and 80-bit / 25-digit Trail Log round-trip and tamper rejection.
- The M2–M7 64K 3E cartridge ROM ([`rom/`](rom/)) is checked by cycle-exact 6507 tests (`make test`, running `kit/tools/vcs.py` against `model/`): **15,170/15,170 frames** locked to 262 scanlines (`test_m2.py`: 1,190 frames; `test_m3.py`: 1,283 frames; `test_m4.py`: 5,026 frames; `test_m5.py`: 3,536 frames; `test_m6.py`: 2,017 frames; `test_m7.py`: 2,118 frames) across all **10 rooms** — 192-line Western Title (with 2-channel TIA frontier theme), 96×80 Options (Scanlines and 30Hz Flicker modes, `RESUME GAME`, `LOAD: TRAIL LOG / SAVEKEY`), 192-line Horizon Ride travel/camp/compass/hoofbeats/campfire audio, 192-line Colour Playfield Territory Map (Terrain/Wire/Water, cut-span counts, witness pips, animated Trail Ride & `F:CAMP`), 192-line Colour Town Street (mount/hitch/doorways/overhead wire loss), 96×80 Building Interiors, 192-line High Noon Quick-Draw Showdown, 96×80 People/Faction/Outlaw Camp/Camp Menu/Trail Cards, 96×80 Illustrated Cut Scene Theater (all 8 *Ghost Dispatch* waypoints, WP4 tool gate, both WP5 faction branches, live WP6 Showdown ambush, WP7 Salt Reach crossing, all 10 woodcut artworks & living animation, and both `SPLICE THE WIRE` and `PULL THE POLES` endings), and Room 9 persistence (80-bit / 25-digit Trail Log round-trip & tamper rejection plus Port 2 SaveKey / AtariVox 24LC256 I²C full 128-byte binary save/cold-boot restore & corruption rejection) — with zero bad reads, zero bad writes, stack clear (`$F0`), and bit-for-bit parity with `model/`. Michael Borck tests each milestone in Stella and on real Atari 2600 hardware.
- The authors, publishers and years in the prior-art list were checked in review. Mistakes may remain. If you find one, please [open an issue](https://github.com/retroverse-studios/last-spur/issues) or send a pull request.

## The project history

Most commits carry a co-author line that names the model which helped. The earliest do not. Treat the whole of *Last Spur* as made with AI help.
