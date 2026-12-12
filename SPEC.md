# Last Spur: spec, first draft

Written 2026-12-04. Reviewed 2026-12-06 and 2026-12-08. Applies the RetroVerse 2600 Open-World Pattern (`PATTERN.md` in the studio's `atari-game-design` notebook, not yet published) to a frontier Western that plays fundamentally differently from *Long Haul*. Figures are targets until M0 kernel spikes and the M1 Python model measure them. Undecided points are marked **Open**.

**Spoilers.** This file gives away the main story, including how the dead wire talks and how the game ends.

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
| **Title** | Colour / 96×80 | Set out, resume from trail log, territory seed, options (96×80 scanlines vs. flicker) |
| **The Ride** | 60fps Colour Horizon | Forward frontier ride (*Enduro*-lineage): compass bearing, shifting NTSC day/night sky, ground scroll, approaching landmarks (mesa, smoke, town, rider), horse stamina & water |
| **Town Street** | 60fps Colour Side-View | Walk or ride along a single-screen main street (saloon, sheriff, telegraph depot, livery, general store); hitch horse and step through any door |
| **Interior / Depot** | 96×80 Still + 1 live detail | Saloon, telegraph office, sheriff, general store: still picture with one living detail (a blinking lamp, ticking sounder, swaying sign) + 24-column menu/card |
| **Territory Map** | 96×80 Monochrome (RAM) | 16 by 16 basin sketched as you explore; shows known towns, telegraph wires (live vs. cut), active bounty zones, and the dotted northern dead spur |
| **Rail Journey** | 96×80 Still + 1 live detail | The train between Iron Line depots: one picture, the engine's smoke moving, and what waits on the platform |
| **Camp** | The Ride kernel, standing still | The same sky and ground with the horse stopped and a fire lit, so camp costs no kernel of its own. Firelight under stars: tend horse, refill/check water, clean gun, check wanted posters, wait for dawn, listen for approaching riders |
| **Showdown** | 60fps Colour Kernel | Quick-draw duel (a horseback chase is **Open**, question 2): zero-flicker silhouettes, wind and heartbeat TIA audio, watch the opponent's twitch before drawing |
| **Card / Dispatch** | 96×80 Card Screen | Encounters on the trail, saloon contracts, wanted posters, Morse dispatches, moral choices (reusing the verified deck compiler pattern) |
| **Cut Scene** | 96×80 Still + 1 live detail | A story moment told as one to three pictures with a few cards of text (see Cut scenes) |
| **Trail Log** | 96×80 Keypad | Digit-only password (or SaveKey) for real consoles |

### Controls

- **Joystick and fire:** Everything in the game works with one standard 2600 joystick.
- **SELECT:** Opens or steps overlays on the map (wire status, wanted heat, landmarks) or cycles saddlebag tabs at camp.
- **RESET:** Returns to the title screen.
- **Colour/B&W switch:** Tactile field tool (**Open**: wire-tap / lantern toggle at night or camp, following *Wake Diver*'s console-switch physicality).
- **Left difficulty switch (and Options menu):** Toggles the 96×80 mode between scanlines and flicker at any time, also reachable by joystick from an in-game Options screen (so players on emulators, handhelds, or consoles without convenient switches can choose too).
- **12-key keypad (optional):** Supported in port 2 for entering trail logs, with an on-screen stick keypad always available.

## The territory: the Cinder Basin

Following the two-layer open-world pattern:

### The sea (seeded)
A **16 by 16 grid of sectors** (A-1 to P-16), generated from a 16-bit shift register stepped from the territory seed and mixed with sector coordinates so sectors rarely repeat.
- **Two bytes per sector** define biome (alkali flat, red rock canyon, sagebrush prairie, pine ridge), terrain hazard, water source (dry wash, creek, spring), and encounter weight.
- **Not seeded:** the rail line and every telegraph route. A wire has to run unbroken from depot to depot, so routes follow the fixed positions of the towns and are written by hand; the seed never places wire. The same goes for the **Salt Reach**: a band of northern rows inside the 16 by 16 grid where the generator always gives alkali flat and never gives water, so the two-day dry crossing holds on every seed. Target: the 4 northernmost rows, tuned by the M1 model (see Scale under Time and riding).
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
- **Scale (targets):** A full day and night lasts about 4 minutes of play: 2 of daylight, 2 of dusk and dark. At free-ride pace that is 6 sectors of daylight. Edge to edge, the basin is a little over a day if you ride through the night, or nearly three days if you camp. Alkali flat is ridden at half pace with no gallop, so 3 sectors of daylight. That is what makes the Salt Reach a two-day crossing: three rows the first day, a dry camp, and the fourth row the next morning.
- **Horizon landmarks:** As you ride a compass bearing, nearby sectors' features project onto the horizon band: a distant red mesa, telegraph poles marching along the ridge, a town's water tower, or a thin vertical plume of smoke. Steer toward any landmark to enter it.
- **Steering:** You face one of 8 compass headings. A landmark's place across the screen is its bearing from you. Holding left or right turns your horse, and the horizon pans the other way until the next heading is reached. Line a landmark up with the centre and ride forward, and it grows until you arrive. If the panning will not fit the kernel, turning snaps the horizon straight to the next heading instead (see M0-1).
- **Water and horse:** Your mount has stamina and speed; your canteen limits how far you can cross dry alkali flats before needing a creek, town trough, or upgraded saddle/canteen.
- **Witnesses and telegraph propagation:**
  - Every town on an unbroken circuit shares news within half a day.
  - Off the wire, a witness spawns a physical **dispatch rider** moving sector-by-sector in 32K RAM toward the nearest working depot.
  - You can **outride** the witness, **cut the telegraph wire** outside town (leaving a broken pole that Syndicate linemen may later repair), or **change horse/coat** at an outlaw camp to cool your bounty.
  - Bounty hunters track your last wired sighting and your nighttime camp smoke.

## Travel

No magic and no teleporting, but never a long, slow slog either. Four ways to move, each with its own cost. Numbers are targets for the M1 model to tune.

| Way | How | Speed (target) | Cost |
| --- | --- | --- | --- |
| **Free ride** | Steer on the Ride screen and watch the horizon | About 20 seconds a sector; about 5 minutes to cross the basin | Time |
| **Gallop** | Push forward while riding | About twice free-ride speed | Horse stamina and water, faster |
| **Trail ride** | Choose a known place on the map, or centre a landmark on the horizon and press fire | A 10-sector trip in seconds of play | Time still passes in full: water, stamina, the day |
| **Rail** | Buy a ticket at a depot on the Iron Line | Next rail town almost at once | Fare; and the wire gets there first |

- **Free riding is exploring.** It is where you spot smoke, buzzards, or a mesa you have never seen, so sectors are kept short enough that it never drags.
- **Trail riding is fast travel that stays honest.** The Ride screen runs in fast-forward: the sky races through the day and the ground streams past. Three rules hold:
  - *The world keeps moving.* Water drops, the horse tires, and witness riders and telegraph news travel as normal. A 10-sector trip still costs most of a day and night.
  - *The trail can stop you.* An encounter card (riders, a downed pole, a stranger at a dry well) or something new on the horizon drops you back to normal speed. Turn toward it or ride on. Fast travel leads to discovery instead of skipping it.
  - *Only to places you have found.* Uncharted country still has to be ridden.
- **The rail is fast, and it is the law's ground.** It runs only between the southern depots on the Iron Line, and nothing runs north, which is the point of the story. The train beats a witness rider, but the wire beats the train: if you are wanted and the depot at the other end is on a live circuit, a deputy meets you on the platform. Clean riders take the train; outlaws ride.
- **Side work uses all four.** A job taken in a saloon or at the sheriff's goes on your map. Take the train, trail ride, or ride free the long way and see what turns up, such as smoke from a camp you did not know about, which becomes a new place and perhaps a new job.
- **ROM cost is small.** Gallop and trail riding are the Ride kernel running faster. The rail journey is one 96×80 still with one live detail (the engine's smoke).

## Showdowns

Unlike *Long Haul* (where fights are cards), a Western needs the crack of a showdown:

- **Quick-Draw Duels (60fps Colour Kernel):** Face off across a dusty street or canyon floor. Wind noise and a slow TIA heartbeat build tension. Wait for the opponent's twitch, then draw. Draw before it and you shot first: you may still win, but everyone watching saw you start it. Some opponents bluff with a false twitch to tempt you into drawing early. Wait too long after the real twitch and you take lead. (What shooting first costs you: **Open**.)
- **Escape or Talk First:** Most encounters open as a **card**—parley, pay, bluff (weighted by Rank and Reputation), ride away (weighted by horse), or step into the street for the showdown. Fighting is sharp, fast, and never mandatory for a clever rider.

## Goals and progression

Applying all six pillars of the open-world pattern—none forced:

1. **The main story (*The Ghost Dispatch*):** Waits on the map from minute one. Follow it now, later, or ignore it and roam.
2. **Exploration & mapping:** The 96×80 territory map starts with only Redwater and the southern Iron Line. Riding charts sectors; climbing ridges or repairing telegraph relays reveals surrounding country.
3. **Rank:** Earned from bounties, deliveries, rescues, duels survived, and discoveries. Unlocks tougher warrants and higher-stakes encounters.
4. **Reputation:** Independent standing with the Iron Line and the Open Range.
5. **Mount & gear as reach:** Better horses, larger canteens, wire-cutters/splicers, field glasses, and heavier irons let you cross the Salt Reach alkali flats and survive the northern badlands.
6. **Side work & player's own goals:** Procedural bounty/escort/ranch jobs alongside 4–5 hand-written regional story lines whose outcomes permanently reshape towns. The ending tallies self-directed goals (territory mapped, wires cut/mended, honour, top rank).

## The main story: *The Ghost Dispatch*

**Premise:** Three years ago, territorial surveyor **Silas Mercer** drove a private telegraph line north from Redwater into the **Salt Reach**, a waterless basin the Syndicate wanted to cross. Mercer's crew never came back, the rail spur halted at Redwater, and the northern wire was left cut ten miles out of town.

Last week, the brass sounder in Redwater depot clicked awake on the dead northern circuit—tapping out warnings about Syndicate land seizures days before they happen. Each names a sector on the survey grid (A-1 to P-16), which goes on your map.

### How the dead wire talks (the designer's truth)

The game never states this outright; the player pieces it together.

- **The wire is whole north of the break.** Mercer finished his line. It runs from Pole Ten all the way to the valley, where his own key, sounder and battery sit. The poles stand for the first few miles (the Dead Line landmarks); after that the wire comes down off them and lies along the ground under drift sand, so nobody can follow it by eye. The Downed Relay is where it can be picked up again.
- **The splicer:** Nobody crosses the Reach to send. One valley hand keeps a cold camp within a night's ride of Pole Ten. Every third night the splicer bridges the break with a short length of wire sealed in wax, the valley sends, and the splice comes out before dawn. Warm wax and fresh hoofprints are what is left behind, and a lineman checking the break by day finds it cut clean, with no battery on the southern side.
- **The foresight:** While the splice is up, the valley's sounder hears every Syndicate message on the Redwater circuit. That is how its dispatches know about land seizures days before they happen, and why they can only know what passed over the wire on the nights they were bridged.
- **The rule still holds:** For news and law, the dead line counts as cut. It carries word only on the nights the splice is up. A player who works out the third-night pattern can wait at the pole.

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
6. **The Second Dispatch:** A live ambush warning arrives from the dead line—ride to save or confront the splicer on the way to Pole Ten.
7. **The Alkali Crossing:** Needs upgraded horse and canteen to survive the two-day dry stretch into the Salt Reach.
8. **The Hidden Valley:** Mercer's camp, the truth of the dead spur, and the choice: **splice the wire, or pull the poles**.

## The cast

Compact and memorable, fitting 24-column prose:

- **You:** A rider arriving at Redwater with a tired horse, a canteen, and a brass compass.
- **Clara Vance (The Redwater Telegrapher):** Keeps the depot key, reads the ghost dispatches, and acts as your quiet anchor to the southern circuit.
- **Silas Mercer:** Known first only through torn survey notes, notched poles, and tapped Morse—until the final valley.
- **Deputy Cole & Red Jack:** Recurring voices of the Iron Line and the Open Range, turning up at depots and canyon camps to test where you stand.

## Cut scenes

The main story's turning points are shown, not only told. A cut scene is one to three 96×80 stills, each with one living detail (the sounder's arm ticking, wax dripping from a splice, smoke over the valley), and a few 24-column cards of text beneath.

- **Where they go:** One at each of the 8 spine waypoints, one for each ending, and one for the climax of each hand-written side story. Target: 12 to 16 scenes in all.
- **What they cost:** A picture is 960 bytes, so a scene is 1 to 3K of ROM plus its text. Sixteen scenes fit in about 40K. They reuse the Interior screen's code, so they need no new kernel.
- **Rules:** Short, 20 seconds or less. Fire skips to the next card. A scene never takes a choice away from the player; where the story turns on a choice, the scene stops and a card asks.
- **Seen once.** A scene plays the first time its waypoint is reached. The main story stage in the trail log already records which ones have played.

## The companion book

A printed book of the Cinder Basin's lore sits beside the cartridge: its history, its historic figures, its places, and its legends and myths. The cartridge can only hint in 24 columns; the book is where a one-line mention gets its ten pages.

- **Written first.** The lore is drafted before the card text, so every landmark's one thing (see the one-thing rule) and every side story can draw on a real piece of the basin's past.
- **In-world and set before the game.** The book reads as a document someone in the territory wrote before you rode into Redwater. Its form is **Open** (question 16).
- **It keeps the secret.** In the book Mercer is lost and presumed dead, the northern line is a failed survey, and the hidden valley is at most a drovers' tale. Nothing in it explains the ghost dispatch.
- **The game stands without it.** The book adds depth. No clue needed to finish the main story lives only in the book.
- **It answers back.** A reader who knows a legend from the book should find its trace in the basin: a name on a grave marker, a burnt relay shack, a line in a saloon card.

## The trail log (save system)

Emulators save state automatically; real consoles use a digit-only password (or optional SaveKey in port 2).

**You save at camp.** The trail log is offered only at a camp, and making camp first settles the world: every witness rider on the road either reaches a depot or gives up, so nothing in motion has to fit in the log. You wake from a restored log at that camp at dawn, rested.

The pattern asks for a password of 80 bits or fewer, with the full save on the SaveKey. The first draft's table came to about 134 bits (44 digits), too long to enter by joystick. Because the Cinder Basin regenerates from its 16-bit seed, the password stores only coarse values. This budget is a target for the M1 model to confirm:

| What | Bits |
| --- | --- |
| Territory seed | 16 |
| Camp sector (x, y); you always wake at dawn, so no time of day | 8 |
| Day count, in steps of 2 (up to 126) | 6 |
| Cash, in steps of $10 (up to $630) | 6 |
| Horse (2), canteen (2), four tools: cutters, splicer, field glasses, heavy iron (4) | 8 |
| Main story stage (0 to 8, plus the two endings) | 4 |
| Wire spans between towns, cut or whole, one bit each | 8 |
| Rank tier | 3 |
| Reputation: Iron Line (2), Open Range (2) | 4 |
| Bounty heat: on the wire (2), on the range (2) | 4 |
| Side stories finished, one bit each | 5 |
| Checksum | 8 |

Total: 80 bits, which is 25 digits, entered as five groups of five by joystick or 12-key keypad.

**What the password leaves out.** The sketched map (you come back knowing the Iron Line towns and the places your story stage implies; the rest has to be ridden again), which open-range landmarks you have found, exact cash and day, how each side story ended, and single poles (only whole spans are kept). The SaveKey keeps all of it at full resolution: 24 landmark bits, 16 map regions, side-story outcomes and every pole.

**Heat is two values, not one.** Towns on a live circuit share what they know, so the Iron Line holds one heat level between them. The Open Range holds another, carried by riders.

## The machine

- **Cartridge:** 3E bankswitching, up to **256K ROM** (128 slices of 2K) and up to **32K RAM** (32 banks of 1K). Pure 6507, no ARM coprocessor.
- **Shared foundation:** Vendored `atari-lab-kit` (96×80 monochrome picture, 24-column text, card engine, deck compiler, cycle-exact Python 6507 harness).
- **New bespoke 60fps colour kernels:**
  1. **The Ride:** Scanline-banded NTSC day/night sky + horizon landmark silhouette + scrolling ground/trail + horse/rider foreground. **Camp** is this kernel standing still: ground scroll stopped, a fire and a seated rider in place of the moving horse.
  2. **Town Street:** Colour playfield false-front buildings + hitched horse + walking rider + door triggers.
  3. **Showdown:** Two-gunslinger zero-flicker duel screen with dust horizon, wind/heartbeat audio, and twitch animation.

## M0: three test ROMs first

Before writing game logic, build three tiny 262-line test ROMs and judge them by eye in Stella and on a television:

1. **M0-1 — The Horizon Ride:** Turn through 8 compass headings while the NTSC sky shifts smoothly from noon through sunset to starry night. Holding left or right pans the horizon (a mesa, a smoke plume, a water tower) across the screen; riding forward with a landmark centred makes it grow toward the camera. The question it answers: does smooth panning fit at 60fps with zero flicker? If not, fall back to snap turning, where the horizon redraws at each new heading, and record why. Last step: stop and make camp at night in the same kernel (fire, seated rider, stars), to prove camp needs no kernel of its own.
2. **M0-2 — Redwater Main Street:** A zero-flicker colour side-view town street (saloon, depot, sheriff, livery) with a rider who can dismount and step to a door.
3. **M0-3 — High Noon Showdown:** Two gunslingers, dust-banded horizon, TIA wind and heartbeat sound, a random twitch tell, and reaction-timed draw.

## Milestones

| Milestone | What | Done when |
| --- | --- | --- |
| **M0** | Three colour kernel test ROMs (Ride, Street, Showdown) | Judged by eye in Stella and on hardware; locked 262 lines |
| **Lore** | First draft of the companion book's history, figures and places (alongside M0 and M1) | Every hand-written landmark and side story has a source in the lore |
| **M1** | Python reference model (`model/`) | Automated riders complete both the main story and free-roam bounties across 500+ seeds; wire & witness math verified |
| **M2** | Territory & Ride | Seeded 16×16 basin, 96×80 map, and Horizon Ride running in ROM matching the model |
| **M3** | Towns & Camp | Redwater + rail towns, interiors, livery/gear, day-night camp loop |
| **M4** | The Wire & The Law | Telegraph propagation, witness riders, cutting/mending poles, bounty hunters |
| **M5** | People & Showdowns | Saloon cards, faction contracts, Quick-Draw kernel, Rank & Reputation |
| **M6** | *The Ghost Dispatch* | All 8 mainline waypoints with their cut scenes, the Salt Reach, and both endings |
| **M7** | Finish | Trail log password, full TIA sound/music, manual, companion book, playable web site, real console test |

## Settled (2026-12-04)

- **Name:** *Last Spur* (rail spur, telegraph spur, rider's spur, mountain spur).
- **Setting:** Frontier Western in the Cinder Basin—deliberately distinct from *Long Haul*'s space trader loop.
- **Hardware:** 3E cartridge, 256K ROM max, up to 32K RAM, pure 6507 (no ARM).
- **Visual strategy:** Hybrid 60fps colour TIA kernels (riding, towns, showdowns, camp) + 96×80 monochrome `atari-lab-kit` (map, wanted posters, telegraph tape, dialogue cards).
- **Signature rule:** News and law travel only as fast as a rider or an unbroken telegraph wire.
- **Mainline story:** *The Ghost Dispatch* (Silas Mercer's cut northern spur that still taps out messages), ending in a choice to splice the wire or pull the poles.
- **Steering (2026-12-06):** 8 compass headings with a panning horizon, where a landmark's place across the screen is its bearing. Fallback if M0-1 shows panning will not fit: snap turning between the same 8 headings. Rejected: *Enduro*-style trail steering, which would turn the open territory into a road network.
- **Travel (2026-12-06):** Four ways to move: free ride, gallop, trail ride (fast travel to known places, with time passing in full and the trail able to stop you), and the rail between southern depots, where the wire beats the train. No magic.

- **Scale (2026-12-08):** A day and night is about 4 minutes of play; alkali is half pace with no gallop; the Salt Reach is the 4 northern rows. All targets for M1.
- **How the dispatch is sent (2026-12-08):** Mercer's wire is whole from Pole Ten to the valley. A splicer camped near the pole bridges the break every third night; nobody crosses the Reach to send.
- **Camp (2026-12-08):** A standing-still mode of the Ride kernel, not a fourth kernel. Proven as the last step of M0-1.
- **Trail log (2026-12-08):** An 80-bit, 25-digit password holding coarse values; the SaveKey holds the full save. Heat is kept as two values, wire and range.
- **Cartridge size (2026-12-08):** Stays at 256K. The aim is depth: more written content, a deeper story, cut scenes. Move to 512K only if the build shows the content overflowing; a 3E image uses only the slices it needs, so that is a build setting, not a redesign.
- **Cut scenes (2026-12-08):** 12 to 16 short scenes of 96×80 stills and cards, at the story's turning points.
- **Companion book (2026-12-08):** A printed, in-world lore book, written before the card text, that never gives away the ghost dispatch and is never needed to finish the game.
- **Display options (2026-12-12):** The 96×80 scanlines-vs.-flicker choice is exposed both on the Left difficulty switch and on an in-game Options screen reachable by joystick. 48-pixel banners on colour kernels render solid at 60 fps with zero flicker.
- **Navigation & manual note (2026-12-12):** Document clearly in the printed/PDF manual how Horizon Ride and the Territory Map work together: panning Left/Right on Horizon Ride displays live `HEAD: NORTH / EAST / SOUTH / WEST` in the 48-pixel banner, and pointing the Map cursor at any uncharted square and pressing Fire (`F:BACK`) automatically turns your horse to face that cardinal direction when returning to Horizon Ride. Also document `F:RIDE` (Trail Ride), `F:TOWN` (enter current town), and `F:CAMP` (camp in place when supplies are low).

## Open questions

1. **Console Colour/B&W switch role:** Should it toggle a camp/night lantern, or act as a physical **telegraph wire-tap** (listening to Morse clicks when near a pole)?
2. **Horseback chases:** Keep action strictly to on-foot quick-draw showdowns, or add a short horseback pursuit variant of the Horizon Ride kernel?
3. **SaveKey vs. keypad priority:** Support both (as *Long Haul* explores), or make the numeric trail log the primary real-console save?
4. **Town names:** Names for the remaining 5–7 rail towns and 10–12 open-range landmarks beyond Redwater and the Salt Reach. The site's map already uses two working names, **Dry Well Canyon** (open range) and **East Spur Depot** (Iron Line); keep or replace them.

Raised in the review of 2026-12-06:

5. ~~**The 80-bit trail log**~~ Budgeted 2026-12-08: see The trail log. Still to judge: whether losing the sketched map on a password restore is acceptable, and whether 5 side stories is enough.
6. ~~**What steering means on the horizon**~~ Settled 2026-12-06: see Settled.
7. **Scale:** Riding speeds and day length now have targets (see Travel, and Scale under Time and riding). Still open: how many sectors away a landmark shows on the horizon.
8. **Failure:** What happens when you lose a duel, run dry, or your horse gives out. Proposal: wake at the nearest town doctor or camp, poorer, with the day gone.
9. ~~**Bounty heat is local**~~ Settled 2026-12-08 as two values, wire and range: see The trail log. Still open: what happens to the wire's shared heat when a cut span splits the Iron Line into two circuits.
10. **Honour:** Duels and the ending tally mention honour, but no honour value exists. Make it standing with the Independents, or drop it.
11. **Why the ghost dispatch starts now:** After three silent years, the valley risks discovery by sending. Needs a trigger (for example, the Syndicate funding a new northern survey) and an intended reader (Clara Vance is the natural one, which would give her an arc).
12. **Why the Syndicate wants the Salt Reach:** Proposal: steam engines need water stops, the Reach has none, and Mercer's hidden spring is the only water that makes the crossing possible. Splicing the wire hands the railroad its water stop. Also needs an answer to who paid for Mercer's "private" line (waypoint 3's clue).
13. **Rank names:** "Marshal" is an Iron Line title, odd for an outlaw player. Proposal: Drifter, Hand, Gun, Name, Legend.
14. **The Atari 7800 has no Colour/B&W switch** (it has Pause there). Whatever the switch does, the main story must not need it; a wire-tap needs a joystick way in too.
15. **Ideas to weigh:** the Iron Line strings new wire north every few days unless resisted, a clock that fits a closing frontier; a cold camp with no fire, so hunters see no smoke but you and the horse rest less; a name less close to *Red Dead*'s Blackwater than Redwater.
16. **The book's form:** A territorial gazetteer, Clara Vance's depot ledger, a surveyor's field book, or a travelling newspaperman's account. Whoever wrote it fixes what it can know and its date.
