# Last Spur: spec, first draft

Written 2026-12-04. Applies the RetroVerse 2600 Open-World Pattern ([`../atari-game-design/PATTERN.md`](../atari-game-design/PATTERN.md)) to a frontier Western that plays fundamentally differently from *Long Haul*. Figures are targets until M0 kernel spikes and the M1 Python model measure them. Undecided points are marked **Open**.

## The game in a paragraph

An open-world Western for the Atari 2600, set in the **Cinder Basin**—a 16 by 16 territory where the transcontinental rail spur stalled at the town of Redwater and left the northern mesas unstrung. You ride across open country toward landmarks on a colour-banded horizon under a live day-and-night sky, camp at dusk, walk rail-town streets, take bounties or outlaw work, and settle disputes in tense quick-draw duels. Across the basin, news and law travel only as fast as a rider or an unbroken copper telegraph wire—until a wire that was cut three years ago begins tapping out dispatches from north of the break. A 256K 3E cartridge with 32K of RAM, pure 6507, and a numeric trail log to keep your game on a real console.

## What makes it this game

Horizon riding, day-night skies, gun duels, and open-world exploration each have honoured precedents on the 2600 (*Enduro*, *Outlaw*, *Stampede*, *Adventure*, *Dragonstomper*) and in modern studios (*Red Dead Redemption 2*, *The Legend of Zelda: Breath of the Wild*, *The Witcher 3: Wild Hunt*). [`PRIOR-ART.md`](PRIOR-ART.md) credits them all. What sets *Last Spur* apart, in order of weight:

1. **The wire and the trail.** Law, bounties, and market rumour are not global. Along the settled **Iron Line**, an unbroken telegraph carries word to the next depot by sundown. Out in the **Open Range**, witnesses have to ride. Cutting a wire buys time; mending a downed pole restores a town's circuit—and shifts faction standing.
2. **Horizon-led frontier riding.** Instead of jumping from node to node on a chart, you ride forward across a 60fps colour horizon where mesas, water towers, buzzards, and columns of camp smoke grow in the distance. Seeing smoke off-trail and veering toward it turns navigation itself into exploration.
3. **The ghost dispatch.** In a territory governed by the rule that *a cut wire is silent*, the central mystery is a dead northern spur that keeps clicking out messages from past its break.
4. **Hybrid colour + high-res 2600 presentation (no ARM).** 60fps zero-flicker NTSC colour kernels for *being in the world* (riding, town streets, duels, campfires) paired with `atari-lab-kit`'s 96×80 monochrome screens for *examining the world* (territory map, wanted posters, telegraph ribbons, saloon cards).

## Screens

Every screen fits inside a 2K ROM slice of the 3E cartridge. Kinetic screens run dedicated 60fps colour TIA kernels; reading and inspection screens use `atari-lab-kit`'s 96×80 picture and 24-column text.

| Screen | Rendering | What |
| --- | --- | --- |
| **Title** | Colour / 96×80 | Set out, resume from trail log, territory seed |
| **The Ride** | 60fps Colour Horizon | Forward frontier ride (*Enduro*-lineage): compass bearing, shifting NTSC day/night sky, ground scroll, approaching landmarks (mesa, smoke, town, rider), horse stamina & water |
| **Town Street** | 60fps Colour Side-View | Walk or ride along a single-screen main street (saloon, sheriff, telegraph depot, livery, general store); hitch horse and step through any door |
| **Interior / Depot** | 96×80 Still + 1 live detail | Saloon, telegraph office, sheriff, general store: still picture with one living detail (a blinking lamp, ticking sounder, swaying sign) + 24-column menu/card |
| **Territory Map** | 96×80 Monochrome (RAM) | 16 by 16 basin sketched as you explore; shows known towns, telegraph wires (live vs. cut), active bounty zones, and the dotted northern dead spur |
| **Camp** | Colour Dusk / Night | Firelight under stars: tend horse, refill/check water, clean gun, check wanted posters, wait for dawn, listen for approaching riders |
| **Showdown** | 60fps Colour Kernel | Quick-draw duel or horseback chase: zero-flicker silhouettes, wind and heartbeat TIA audio, watch the opponent's twitch before drawing |
| **Card / Dispatch** | 96×80 Card Screen | Encounters on the trail, saloon contracts, wanted posters, Morse dispatches, moral choices (reusing the verified deck compiler pattern) |
| **Trail Log** | 96×80 Keypad | Digit-only password (or SaveKey) for real consoles |

### Controls

- **Joystick and fire:** Everything in the game works with one standard 2600 joystick.
- **SELECT:** Opens or steps overlays on the map (wire status, wanted heat, landmarks) or cycles saddlebag tabs at camp.
- **RESET:** Returns to the title screen.
- **Colour/B&W switch:** Tactile field tool (**Open**: wire-tap / lantern toggle at night or camp, following *Wake Diver*'s console-switch physicality).
- **Left difficulty switch:** Toggles the 96×80 mode between scanlines and flicker at any time.
- **12-key keypad (optional):** Supported in port 2 for entering trail logs and telegraph coordinates, with an on-screen stick keypad always available.

## The territory: the Cinder Basin

Following the two-layer open-world pattern ([`../atari-game-design/PATTERN.md`](../atari-game-design/PATTERN.md)):

### The sea (seeded)
A **16 by 16 grid of sectors** (A-1 to P-16), generated from a 16-bit shift register stepped from the territory seed and mixed with sector coordinates so sectors rarely repeat.
- **Two bytes per sector** define biome (alkali flat, red rock canyon, sagebrush prairie, pine ridge), terrain hazard, water source (dry wash, creek, spring), wire presence, and encounter weight.
- Untouched sectors take zero RAM. Cartridge RAM stores only **what changed**: cut/mended poles, bounty heat, witness riders in motion, discovered landmarks, campfires, and altered town states.

### The islands (hand-written)
**24 fixed landmarks** placed across the Cinder Basin in three tiers:

| Tier | Count | What they are |
| --- | --- | --- |
| **Rail & Stage Towns** | 6–8 | Named settlements (starting at **Redwater**, the last working rail spur) with depots, saloons, sheriffs, liveries, and local politics |
| **Open Range** | 10–12 | Ranchsteads, dry wells, outlaw canyons, abandoned mines, burnt relay shacks, stage wrecks—where unguided discovery lives |
| **The Dead Line** | 2–4 | Mercer's broken northern telegraph poles leading into the **Salt Reach**—each a clue rather than a destination |

**One-thing rule:** Every written place has at least one person, event, trade, or secret that exists nowhere else.

## The powers

Two powers and the independents caught between them—making the telegraph network itself political:

- **The Iron Line (Rail Syndicate & Territorial Marshals):** Controls the southern rail depots, paid deputies, and working telegraph wires. High standing opens Marshal warrants, depot pay, and legal passage—and puts the wire on your side.
- **The Open Range (Free Ranchers & Outlaw Camps):** Holdouts, drovers, and ridge gangs who see the railroad and barbed wire as the end of free country. High standing opens hidden water holes, horse swaps, fence buyers, and safe camps off the wire.
- **The Independents:** Station clerks, homesteaders, prospectors, circuit preachers, and drifters—people who remember what you did even when neither faction cares.

Reputation is tracked separately for each power (2 bits each), distinct from **Rank** (your frontier standing: Drifter up through Marshal / Legend). **Rank is what you can handle; reputation is who will open the door.**

## Time, riding, campcraft, and the wire

- **Day and night:** Riding advances the clock continuously across dawn, noon, dusk, and night. The horizon kernel shifts the NTSC sky palette smoothly across the day. Night riding drains horse stamina faster and hides terrain hazards—making **camp** a real decision, not filler.
- **Horizon landmarks:** As you ride a compass bearing, nearby sectors' features project onto the horizon band: a distant red mesa, telegraph poles marching along the ridge, a town's water tower, or a thin vertical plume of smoke. Steer toward any landmark to enter it.
- **Water and horse:** Your mount has stamina and speed; your canteen limits how far you can cross dry alkali flats before needing a creek, town trough, or upgraded saddle/canteen.
- **Witnesses and telegraph propagation:**
  - Every town on an unbroken circuit shares news within half a day.
  - Off the wire, a witness spawns a physical **dispatch rider** moving sector-by-sector in 32K RAM toward the nearest working depot.
  - You can **outride** the witness, **cut the telegraph wire** outside town (leaving a broken pole that Syndicate linemen may later repair), or **change horse/coat** at an outlaw camp to cool your bounty.
  - Bounty hunters track your last wired sighting and your nighttime camp smoke.

## Showdowns

Unlike *Long Haul* (where fights are cards), a Western needs the crack of a showdown:

- **Quick-Draw Duels (60fps Colour Kernel):** Face off across a dusty street or canyon floor. Wind noise and a slow TIA heartbeat build tension. Draw before the opponent twitches and you lose honour (or draw early against a bluff); wait too long and you take lead.
- **Escape or Talk First:** Most encounters open as a **card**—parley, pay, bluff (weighted by Rank and Reputation), ride away (weighted by horse), or step into the street for the showdown. Fighting is sharp, fast, and never mandatory for a clever rider.

## Goals and progression

Applying all six pillars of the open-world pattern—none forced:

1. **The main story (*The Ghost Dispatch*):** Waits on the map from minute one. Follow it now, later, or ignore it and roam.
2. **Exploration & mapping:** The 96×80 territory map starts with only Redwater and the southern Iron Line. Riding charts sectors; climbing ridges or repairing telegraph relays reveals surrounding country.
3. **Rank:** Earned from bounties, deliveries, rescues, duels survived, and discoveries. Unlocks tougher warrants and higher-stakes encounters.
4. **Reputation:** Independent standing with the Iron Line and the Open Range.
5. **Mount & gear as reach:** Better horses, larger canteens, wire-cutters/splicers, field glasses, and heavier irons let you cross the Salt Reach alkali flats and survive the northern badlands.
6. **Side work & player's own goals:** Procedural bounty/escort/ranch jobs alongside 4–6 hand-written regional story lines whose outcomes permanently reshape towns. The ending tallies self-directed goals (territory mapped, wires cut/mended, honour, top rank).

## The main story: *The Ghost Dispatch*

**Premise:** Three years ago, territorial surveyor **Silas Mercer** drove a private telegraph line north from Redwater into the **Salt Reach**, a waterless basin the Syndicate wanted to cross. Mercer's crew never came back, the rail spur halted at Redwater, and the northern poles were left snapped ten miles out of town.

Last week, the brass sounder in Redwater depot clicked awake on the dead northern circuit—tapping out coordinates and warnings about Syndicate land seizures days before they happen.

### Why this story fits the game
- **The mystery is on the map from minute one:** A broken dotted line of dead poles running straight off the top of your map into blank country.
- **It turns the game's own rule inside out:** Everywhere else in the Cinder Basin, a cut wire is silent. Here is a cut wire that talks.
- **The open world is the trail:** Reaching the northern poles requires frontier gear (canteen, horse, wire-tap), faction access or outlaw trails, and clues gathered from witnesses across the basin.
- **It ends in a real Western choice:** North of the alkali flats lies a hidden spring-fed valley where Mercer—alive, having faked the survey failure—leads a quiet settlement of homesteaders, runaway rail hands, and deserters who have been tapping the southern line to stay ahead of the Syndicate's land grab.
  - **Splice the wire:** Bring the railroad, the Marshal, and the boom into the Salt Reach—collecting the Syndicate's fortune and ending the last piece of open range.
  - **Pull the poles:** Burn the survey plates, silence the wire forever, and keep the valley off every map.

### The spine (8 waypoints, non-linear where possible)

1. **Redwater Depot:** The station clerk hands you the strip of paper from the dead northern sounder.
2. **Pole Ten (The Break):** Ten miles north—the copper wire is cleanly severed, yet warm wax and fresh hoofprints mark the pole.
3. **The Retired Lineman:** Living off-grid in a canyon town; remembers Mercer's private Morse cipher and who paid for the wire.
4. **The Downed Relay:** A desert relay shack half-buried in drift sand; restoring or tapping it reveals the hidden route across the alkali flat.
5. **The Marshal's Archive (or Outlaw Ledger):** Needs Iron Line rank *or* Open Range trust to learn why the Syndicate sealed Mercer's survey.
6. **The Second Dispatch:** A live ambush warning arrives from the dead line—ride to save or confront the runner carrying the battery pack.
7. **The Alkali Crossing:** Needs upgraded horse and canteen to survive the two-day dry stretch into the Salt Reach.
8. **The Hidden Valley:** Mercer's camp, the truth of the dead spur, and the choice: **splice the wire, or pull the poles**.

## The cast

Compact and memorable, fitting 24-column prose:

- **You:** A rider arriving at Redwater with a tired horse, a canteen, and a brass compass.
- **Clara Vance (The Redwater Telegrapher):** Keeps the depot key, reads the ghost dispatches, and acts as your quiet anchor to the southern circuit.
- **Silas Mercer:** Known first only through torn survey notes, notched poles, and tapped Morse—until the final valley.
- **Deputy Cole & Red Jack:** Recurring voices of the Iron Line and the Open Range, turning up at depots and canyon camps to test where you stand.

## The trail log (save system)

Emulators save state automatically; real consoles use a digit-only password (or optional SaveKey in port 2). Because the Cinder Basin regenerates from its 16-bit seed, the log stores only:

| What | Bits |
| --- | --- |
| Territory seed | 16 |
| Sector position (x, y) & time of day | 12 |
| Day count | 10 |
| Cash | 12 |
| Horse, canteen, gear, wire tools | 12 |
| Story & wire flags (including cut/mended poles) | 32 |
| Rank & experience | 8 |
| Reputation (Iron Line, Open Range) + bounty heat | 8 |
| Regions mapped (16 regions of 4×4) | 16 |
| Checksum | 8 |

Total: ~134 bits — fits inside 11 four-digit groups (143 bits), enterable with joystick or 12-key keypad.

## The machine

- **Cartridge:** 3E bankswitching, up to **256K ROM** (128 slices of 2K) and up to **32K RAM** (32 banks of 1K). Pure 6507, no ARM coprocessor.
- **Shared foundation:** Vendored `atari-lab-kit` (96×80 monochrome picture, 24-column text, card engine, deck compiler, cycle-exact Python 6507 harness).
- **New bespoke 60fps colour kernels:**
  1. **The Ride:** Scanline-banded NTSC day/night sky + horizon landmark silhouette + scrolling ground/trail + horse/rider foreground.
  2. **Town Street:** Colour playfield false-front buildings + hitched horse + walking rider + door triggers.
  3. **Showdown:** Two-gunslinger zero-flicker duel screen with dust horizon, wind/heartbeat audio, and twitch animation.

## M0: three test ROMs first

Before writing game logic, build three tiny 262-line test ROMs and judge them by eye in Stella and on a television:

1. **M0-1 — The Horizon Ride:** Ride left/right on a desert trail while the NTSC sky shifts smoothly from noon through sunset to starry night, and a distant mesa + smoke plume grows toward the camera.
2. **M0-2 — Redwater Main Street:** A zero-flicker colour side-view town street (saloon, depot, sheriff, livery) with a rider who can dismount and step to a door.
3. **M0-3 — High Noon Showdown:** Two gunslingers, dust-banded horizon, TIA wind and heartbeat sound, a random twitch tell, and reaction-timed draw.

## Milestones

| Milestone | What | Done when |
| --- | --- | --- |
| **M0** | Three colour kernel test ROMs (Ride, Street, Showdown) | Judged by eye in Stella and on hardware; locked 262 lines |
| **M1** | Python reference model (`model/`) | Automated riders complete both the main story and free-roam bounties across 500+ seeds; wire & witness math verified |
| **M2** | Territory & Ride | Seeded 16×16 basin, 96×80 map, and Horizon Ride running in ROM matching the model |
| **M3** | Towns & Camp | Redwater + rail towns, interiors, livery/gear, day-night camp loop |
| **M4** | The Wire & The Law | Telegraph propagation, witness riders, cutting/mending poles, bounty hunters |
| **M5** | People & Showdowns | Saloon cards, faction contracts, Quick-Draw kernel, Rank & Reputation |
| **M6** | *The Ghost Dispatch* | All 8 mainline waypoints, the Salt Reach, and both endings |
| **M7** | Finish | Trail log password, full TIA sound/music, manual, playable web site, real console test |

## Settled (2026-12-04)

- **Name:** *Last Spur* (rail spur, telegraph spur, rider's spur, mountain spur).
- **Setting:** Frontier Western in the Cinder Basin—deliberately distinct from *Long Haul*'s space trader loop.
- **Hardware:** 3E cartridge, 256K ROM max, up to 32K RAM, pure 6507 (no ARM).
- **Visual strategy:** Hybrid 60fps colour TIA kernels (riding, towns, showdowns, camp) + 96×80 monochrome `atari-lab-kit` (map, wanted posters, telegraph tape, dialogue cards).
- **Signature rule:** News and law travel only as fast as a rider or an unbroken telegraph wire.
- **Mainline story:** *The Ghost Dispatch* (Silas Mercer's cut northern spur that still taps out messages), ending in a choice to splice the wire or pull the poles.

## Open questions

1. **Console Colour/B&W switch role:** Should it toggle a camp/night lantern, or act as a physical **telegraph wire-tap** (listening to Morse clicks when near a pole)?
2. **Horseback chases:** Keep action strictly to on-foot quick-draw showdowns, or add a short horseback pursuit variant of the Horizon Ride kernel?
3. **SaveKey vs. keypad priority:** Support both (as *Long Haul* explores), or make the numeric trail log the primary real-console save?
4. **Town names:** Names for the remaining 5–7 rail towns and 10–12 open-range landmarks beyond Redwater and the Salt Reach.
