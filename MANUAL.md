# LAST SPUR — Instruction Manual

**For the Atari 2600 Video Computer System (64K 3E Bankswitched Cartridge)**  
*Pure 6507 · NTSC 262 Scanlines · 1 Player · Joystick Controller*

> *The Cinder Basin is sixteen miles wide in every direction and too wide to see at once. Ride by mesa and camp smoke, buy your water and horseflesh along the Iron Line, and remember the one law that holds from Redwater to the Salt Flats: word of what you do travels only as fast as a rider or an unbroken copper wire.*

---

## 1. Setting Up Your Cartridge

### On Real Hardware (Atari 2600 / 7800 with Harmony, UnoCart, or 3E Cartridge)
1. Plug one Atari Joystick into the **Left Controller Port**.
2. Insert the cartridge (or load `lastspur.bin` with **3E bankswitching** enabled).
3. Set the **Left Difficulty Switch**:
   - **B (Default):** **Scanlines mode** for 96×80 parchment screens (sharp, steady, zero flicker on any TV or modern LCD).
   - **A:** **30 Hz Flicker mode** for 96×80 parchment screens (higher perceived vertical density on CRT televisions).
   - You can also switch between Scanlines and Flicker at any time from the in-game **Options** screen — no console switch required.

### In Your Browser
Play the exact 64K 3E cartridge directly in your browser on the [Last Spur landing page](https://retroverse-studios.github.io/last-spur/) (click the TV screen, use Arrow keys + Space, and `SELECT`/`RESET` switches below the screen).

### In Stella (Emulator)
```bash
stella -type 3E -rc savekey build/lastspur.bin
```
Pass `-type 3E` so Stella enables the cartridge's 3E RAM banks, and optionally `-rc savekey` to plug an emulated **SaveKey** into Port 2 for one-press full saves.

### Console Switches
| Switch | Function |
| --- | --- |
| **Game Reset** | Return to the Western Title Screen from any room |
| **Game Select** | Open **Options** (from Title), open the **Territory Map** (from Horizon Ride or Town Street), cycle **Map Overlays** (`TERRAIN` → `WIRE` → `WATER`), or step back from menus & cards |
| **Left Difficulty** | Live toggle between **Scanlines (B)** and **30 Hz Flicker (A)** on all 96×80 screens |

---

## 2. Starting Out: Title & Options

### Western Title Screen
- **Up / Down:** Choose **`> SET OUT`** or **`> OPTIONS`**.
- **Fire:** Begin your ride in Redwater (`SET OUT`), or open the **Options & Seed** screen (`OPTIONS`).
- **Select:** Jump straight to **Options**.

### Options & Seed Screen
You can open Options from the Title Screen *or* mid-journey via the **Camp & Trail Log** menu (press **Down** twice while camping).

| Menu Item | Controls & What It Does |
| --- | --- |
| **`SEED: XXXX`** | **Left / Right** steps the 16-bit territory seed (`1879` default); **Fire** rolls a fresh random seed. Each seed reshapes the prairie, canyons, pine ridges, creeks, springs, and hazards across the 16×16 Cinder Basin while keeping the seven Iron Line towns and twenty-four hand-written landmarks in their true positions. |
| **`DISP: SCANLINES / FLICKER`** | **Left / Right** or **Fire** switches the 96×80 parchment display mode live right in front of you. |
| **`NEW GAME`** | **Fire** starts a fresh frontier journey at Redwater (`H-13`) with the chosen seed. |
| **`BACK TO TITLE` / `RESUME GAME`** | Returns to the Title Screen before a game starts, or **`RESUME GAME`** jumps straight back into your saddle when a journey is already underway. |
| **`LOAD: TRAIL LOG <L/R>`** | **Left / Right** toggles between **`TRAIL LOG`** (25-digit numeric password) and **`SAVEKEY`** (Port 2 SaveKey / AtariVox EEPROM); **Fire** opens the loader. |

### Your First Ten Minutes in Redwater
1. From the Horizon Ride at `H-13 REDWATR`, press **Fire** to ride into **Redwater Town Street**.
2. Ride to the **Telegraph Depot**, press **Fire** to hitch your horse, then press **Up** to step inside — Clara Vance's brass sounder has something odd tapping in from the dead northern spur.
3. Visit the **Saloon** for a paying Courier Delivery or a frontier rumor, and stop by the **Livery** whenever you have cash for a larger **Canteen**, stronger **Horse**, or **Tools**.
4. Whenever you head into uncharted country, press **Select** to open the **Territory Map**, point the cursor in the direction you want to go, press **Fire** (`F:BACK`) to auto-face that way, and hold **Up** on the Horizon Ride.

---

## 3. Riding the Frontier: Horizon Ride & Territory Map

*Last Spur* pairs two complementary views of the Cinder Basin: the **Horizon Ride** (looking out over your horse's ears) and the **Territory Map** (an overhead survey chart where **North is always at the top**).

### Horizon Ride Controls
| Input | Action |
| --- | --- |
| **Left / Right** | Smoothly pan your view 360° around the horizon. As you turn, the 48-pixel gold banner flashes your active cardinal heading: **`HEAD: NORTH`**, **`HEAD: EAST`**, **`HEAD: SOUTH`**, or **`HEAD: WEST`**. |
| **Up** | Ride forward into the next sector along the direction you are facing (breaks camp automatically if you are camped). |
| **Down** | **Make Camp** until dawn anywhere in the basin. Press **Down** a second time while camped to open the **Camp & Trail Log** menu (Save Trail Log, Options, or Break Camp). |
| **Fire** | When standing in a town, rides into **Town Street** (the banner alternates between the town name and **`FIRE: TOWN!`**). At a landmark or outlaw camp, investigates the site. On open trail, makes or breaks camp. |
| **Select** | Open the **Colour Territory Map**. |

### Reading the Horizon Ride Instruments
Just below your horse sit three live frontier gauges:
1. **Top Compass Strip (`S  W  N  E`):** A bright sliding needle shows the exact bearing you are facing against the four cardinal letters. Keep the needle centred under **`N`** to ride due North toward the Salt Reach, **`E`** for East, **`S`** for South, or **`W`** for West.
2. **Left Cyan Bar (Water):** Your canteen level. Drops by 1 on normal ground and by 2 on scorching alkali flats. Refills automatically whenever you cross a creek, spring, or town well.
3. **Right Gold Bar (Stamina):** Your horse's stamina. Drops faster at night and on alkali flats. Make Camp (`Down`) or rest at a Saloon/Livery to recover full stamina at dawn.
4. **Bottom Gold Banner:** Displays your grid coordinate (`A-1` through `P-16`) and landmark or biome name, switching briefly to heading (`HEAD: WEST`), town entry prompts (`FIRE: TOWN!`), or camp/water alerts (`CAMPED DAWN`, `CANTEEN FULL`).

### Navigating With the Territory Map (North Is Always Up)
Press **Select** from Horizon Ride or Town Street to unroll the **16×16 Colour Territory Map** (`A-1` in the northwest corner to `P-16` in the southeast). Four regional colour bands run top to bottom:
- **Bone-White (Rows 1–4):** The **Salt Reach** — waterless alkali desert.
- **Terracotta (Rows 5–7):** The **Northern Badlands**.
- **Sandstone (Rows 8–12):** The **Open Range**.
- **Deep Earth (Rows 13–16):** The settled **Iron Line**.

A blinking **crimson/white pip** marks your current sector. Move the **white hollow cursor frame** with the joystick; the top banner names the sector under the cursor, and **Select** cycles through three map overlays:
- **`TERR` (Terrain):** Gold known landmarks, sage-tan charted trails, and the northern Dead Line.
- **`WIRE` (Telegraph):** Ivory rail/stage towns, all **8 copper telegraph spans** (`8/8 OK` updates live as spans are cut or mended), and active off-wire **Witness Riders**.
- **`WATR` (Water):** Town wells, charted creeks, and sweet-water springs in bright cyan.

### What the Map's Fire Prompt Means
The bottom banner always tells you exactly what **Fire** will do for the square under your cursor:

| Prompt | When It Appears | What Pressing Fire Does |
| --- | --- | --- |
| **`F:RIDE`** | Cursor is on a known town or charted sector and you have enough water (> 2) and stamina (> 3). | Starts an animated **Trail Ride** across the map to that square! Time, water, and stamina pass in full; if supplies run low or trouble intercepts you, your horse halts safely along the way. |
| **`F:TOWN`** | Cursor is on the Iron Line town where you are currently standing. | Rides directly onto that town's **Town Street**. |
| **`F:CAMP`** | Cursor is on a reachable town/charted sector, *but* your water or stamina is too low to make the ride. | Makes camp right where you are until dawn so you wake rested and ready to ride. |
| **`F:BACK`** | Cursor is on uncharted ground (or your own open-trail square). | Returns to **Horizon Ride** — and **automatically turns your horse to face the cardinal direction of the cursor!** To ride two zones West into unexplored country, simply point the map cursor West of your blinking marker, press Fire (`F:BACK`), and hold **Up** on the Horizon Ride. |

---

## 4. Supplies, Alkali, and Collapse

- **Normal Ground (Prairie, Canyon, Pine):** Costs **2 ticks** of time (24 ticks = 1 full day/night), **1 Water**, and **1 Stamina** (2 at night).
- **Alkali Flats & The Salt Reach:** Halves your riding speed and costs **4 ticks**, **2 Water**, and **3 Stamina** (4 at night). Never ride deep into the northern Salt Reach without an upgraded **Horse** and **Canteen**!
- **Dehydration or Exhaustion Collapse:** If you run out of water or stamina on alkali ground, you collapse in the dust and wake the next morning at the nearest Iron Line town doctor — **-$25 poorer** with the day lost, but rested and watered.

---

## 5. Towns, Gear, Economy, and Rank

Ride into any of the seven Iron Line towns (`Redwater`, `East Spur Depot`, `Ironbridge`, `Cinder Flat`, `Copper Creek`, `Brimstone`, `Bitter Springs`) and explore **Town Street**:
- **Left / Right:** Ride your horse or walk along the boardwalk. Ride off either edge of town to return to the Horizon Ride.
- **Fire:** Dismount and hitch your horse, or remount when standing beside your horse.
- **Up (on foot in front of a lit doorway):** Step inside the **Saloon**, **Telegraph Depot**, **Sheriff's Office**, or **Livery & Store**.

### What Each Building Offers
- **Saloon:** Take paying **Courier Deliveries** between towns (`+$30 + distance × $4`, `+16 XP`, `+1 Iron Rep`), **Rest until Dawn** for free, pull a risky **Outlaw Heist** (`+$45`, `+12 XP`, `+1 Range Rep` — but the local telegraph wire immediately heats up!), or **Talk** (`Left/Right` cycles **`MARSHAL`**, **`RUMOR`**, and **`OUTLAW`** cards for contracts, chart reveals, and purse duels).
- **Telegraph Depot:** Buy a **`$15` Rail Ticket** between the four railhead towns (`Redwater`, `East Spur`, `Ironbridge`, `Cinder Flat`), inspect and **Cut / Mend** any telegraph wire span touching this town, or check the telegraph sounder when a strange dispatch clicks through.
- **Sheriff's Office:** Read your local town heat (`TWN`), wider wire heat (`WIRE`), range heat (`R`), faction standing (`REP I/R`), and active Witness Riders (`WIT`), or pay a **`$30` Bounty Fine** to clear your name along the Iron Line.
- **Livery & Store:** Upgrade your outfit:
  - **Horses:** Tier 1 (`$60`, 12 Stamina), Tier 2 (`$140`, 16 Stamina — can outrun trail ambushes!), Tier 3 (`$260`, 20 Stamina — requires **Rank 2: Gun**).
  - **Canteens:** Tier 1 (`$35`, 7 Water), Tier 2 (`$85`, 11 Water), Tier 3 (`$160`, 16 Water).
  - **Tools** (cycle with **Left / Right**):
    - **Wire Cutters (`$40`):** Cut any live telegraph span at a Depot (`5-day` Syndicate repair window).
    - **Splicer Kit (`$55`):** Mend downed telegraph spans for **`+$25` & `+10 XP`**, and tap dead wires in the field.
    - **Field Glasses (`$65`):** Spot distant trails and read buried survey relays.
    - **Heavy Iron (`$110`):** Grants a **+6 frame** draw-window advantage in every Quick-Draw Showdown.

### Frontier Ranks
Earning XP from deliveries, rumors, showdowns, wire work, and discoveries raises your Rank (and adds **+2 frames per Rank** to your Showdown reaction window):

| Rank | Title | XP Required |
| --- | --- | --- |
| 0 | **Drifter** | 0 |
| 1 | **Hand** | 20 |
| 2 | **Gun** | 55 *(unlocks Tier 3 Horse & free Ambush Parley)* |
| 3 | **Name** | 110 |
| 4 | **Legend** | 180 |

---

## 6. The Wire Rule & The Law

News in the Cinder Basin never travels by magic:
- **On the Wire:** Commit a crime in a town with live telegraph lines and the wire carries your wanted notice to **every town connected to that live circuit**. Notice the overhead copper wire running across the sky on Town Street — if you sever all spans touching a town, that wire literally disappears from the sky!
- **Cutting & Mending Spans:** With **Wire Cutters**, you can snip a bridge span (like `Redwater – East Spur`) to split the basin into two separate circuits before pulling a job. Syndicate linemen automatically repair cut spans **5 days** later. With a **Splicer Kit**, you can mend any cut span for `$25` and Iron Line standing.
- **The Wire Beats the Train:** Boarding a rail train while wanted in the destination town triggers a platform deputy check on arrival: pay the **`$30` fine** on the spot, or face a live **Bounty Showdown** if you come up short.
- **Off the Wire (Witness Riders):** Trouble out in the Open Range spawns a physical **Witness Rider** (visible as a moving pip on the `WIRE` map overlay) galloping toward the nearest town depot. Once a witness reaches town (or settles while you sleep at camp), the depot taps your heat onto the live wire.
- **Cooling Heat Off the Wire:** Visit an **Outlaw Camp** (such as Dry Well Canyon at `K-8` or Red Jack's Roost at `N-6`) and pay **`$35` (`COOL BOUNTY`)** to swap coats and mounts, wiping both wire and range heat clean.

---

## 7. High Noon Showdowns

When iron is drawn — in a Saloon contract, trail ambush, bounty intercept, or outlaw duel — the screen shifts to a 192-line **High Noon Showdown**:
1. Press **Fire** to step into the standoff (`HOLD STEADY`).
2. **Listen and watch closely:** The desert wind blows and the heartbeat quickens. Your opponent may **bluff** (a brief shoulder shift with a faint rustle — do **NOT** shoot!).
3. Wait for the **true draw tell**: your opponent drops into a deep crouch, eyes gleaming bright, with a **metallic steel glint** at the holster and a sharp hammer-click.
4. Pull **Fire** the instant you see the real draw!
   - **`LIGHTNING!`:** Blistering draw — awards full purse plus a speed bonus and extra XP.
   - **`CLEAN DRAW!`:** Solid win — awards standard purse and XP.
   - **`SHOT FIRST!`:** You drew before the opponent went for iron — dishonourable win that reports a wire crime across the Iron Line!
   - **`TOO SLOW...`:** You took lead — you collapse to the nearest town doctor (`-$25`, next dawn).

---

## 8. Camping, SaveKey, and The 25-Digit Trail Log

*Last Spur* supports **two** real-console save systems — both triggered while camped at dawn:

### Option A: SaveKey / AtariVox (Full 128-Byte Binary Save, Port 2)
If you have a physical **SaveKey** or **AtariVox+** plugged into Controller Port 2 (or run Stella with `-rc savekey`):
- **Save:** In Horizon Ride, press **Down** twice to open **Camp & Trail Log**, select **`> SAVE TO SAVEKEY (P2)`**, and press **Fire**. Saves your **entire** 128-byte state (`$3000`–`$307F` scratchpad with `"LSP1"` signature + checksum) — preserving your **full charted Territory Map**, all 24 discovered landmarks, exact cash, exact day, exact XP, repair timers, per-town heats, and active delivery job!
- **Load:** Open **Options**, highlight **`LOAD: TRAIL LOG <L/R>`**, push **Right** to switch to **`LOAD: SAVEKEY   <L/R>`**, and press **Fire**.
- If no SaveKey is plugged into Port 2, the game safely reports **`NO SAVEKEY FOUND!`** and leaves your session untouched.

### Option B: 25-Digit Trail Log Password (Works on Every Console)
The Atari 2600 has no built-in battery save, so when playing without a SaveKey, *Last Spur* provides an **80-bit, 25-digit numeric Trail Log** (`5 groups of 5 digits`) that works on every bare console and emulator.

### Saving Your Trail Log
1. Anywhere on the Horizon Ride, press **Down** to **Make Camp** until dawn.
2. Press **Down** a second time while camped to open the **Camp & Trail Log** menu.
3. Choose **`> SAVE TRAIL LOG (CODE)`** and press **Fire**.
4. Write down the **five groups of five digits** (e.g., `03149 13166 19122 84168 98452`) in your Trail Log Sheet below. Press **Fire** or **Select** to return to camp.

### Loading a Saved Trail Log
1. Open **Options** from the Title Screen (or from Camp) and select **`> LOAD: TRAIL LOG <L/R>`**.
2. Use **Left / Right** to move the `^` caret across positions `01/25` through `25/25`, and **Up / Down** to dial each digit `0`–`9`.
3. Press **Fire** to verify the built-in checksum and restore your expedition. If a single digit was miscopied, **`INVALID LOG CODE!`** warns you so you can fix the typo without losing your entries.
4. When accepted, you wake **rested and watered at dawn** at your saved camp with your seed, position, day, cash (to the nearest `$10`), horse, canteen, tools, story stage, intact telegraph spans, rank, faction reputations, wire/range heat, and side-story progress intact.

### Printable Trail Log Sheet

| Date | Camp / Notes | Group 1 | Group 2 | Group 3 | Group 4 | Group 5 |
| --- | --- | --- | --- | --- | --- | --- |
| | | `_____` | `_____` | `_____` | `_____` | `_____` |
| | | `_____` | `_____` | `_____` | `_____` | `_____` |
| | | `_____` | `_____` | `_____` | `_____` | `_____` |
| | | `_____` | `_____` | `_____` | `_____` | `_____` |
| | | `_____` | `_____` | `_____` | `_____` | `_____` |
| | | `_____` | `_____` | `_____` | `_____` | `_____` |

---

## 9. Further Reading in the Box

- **[The Cinder Basin Gazetteer & Depot Ledger (`COMPANION-BOOK.md`)](COMPANION-BOOK.md)** — Clara Vance's spoiler-free in-world lore book covering all seven towns, eight copper spans, and Open Range landmarks.
- **[Tales of the Cinder Basin (`COMICS.md`)](COMICS.md)** — Vintage pack-in mini-comic series outline & Issue #1 script (*"The Tenth Pole"*), packed with subtle frontier clues and zero story spoilers.
- **[The Frontier Hint Book (`HINT-BOOK.md`)](HINT-BOOK.md)** — Progressive click-to-reveal hints and full walkthrough (**spoilers ahead!** — guarded by three stern frontier warnings).

---

*Licensed under CC BY-NC-SA 4.0 (see `LICENSE-DOCS`).*
