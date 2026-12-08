# Santa's Starlight Dash

**Created by TheHeroGac**

A festive 2D pixel-art action-platformer and sleigh-flight homebrew game built for **PlayStation Vita** (`SDL2` + `VitaSDK`).

- **Title ID:** `SNTA00001`
- **Version:** `01.00`
- **Target Resolution:** `480x272` integer-scaled crisply to PS Vita native `960x544`
- **Save Data:** `ux0:data/SantaStarlightDash/save.dat`

---

## Features

- **16 Varied Stages Across 4 Worlds:**
  - **8 Platformer Stages** with rooftops, pine trails, icy caverns, crumbling blocks, conveyor belts, moving platforms, candy springs, and vertical towers.
  - **5 Progressively Harder Sleigh Flight Stages**, scaling from relaxed rooftop deliveries (`88 px/s`) to high-speed glacier/factory slaloms and the peak blizzard storm gauntlet (`158 px/s`).
  - **3 Boss Battles** with cutscene dialogues: Mid-Boss **Frostbot Titan (`2-5`)**, Aerial Sleigh Boss **Blizzard Wyvern (`3-4`)**, and Final Boss **Emperor Blizzard (`4-4`)**, followed by the **Merry Christmas** finale.
- **Endless Sleigh Arcade Mode:** Infinite accelerating procedural sleigh flight (`96 -> 205 px/s`) tracking best distance and score.
- **Power-Ups & Bell Nova:** Collectible **Star** (invulnerability), **Hot Cocoa** (HP heal/reserve), **Magnet Bell** (attracts presents), **Triple Snowball** (3-way spread), plus rechargeable **Starlight Bell Nova** (`L` / `R` / Touchscreen tap at `100%`) clearing enemies on screen.
- **Badges, Skins & Combo System:** 10 internal achievements (*Badges & Records*), live HUD **Combo Multiplier**, dynamic blizzard gusts, and unlockable Santa Skins (`Golden Sleigh` at 18 stars, `Starlight Frost` at 32 stars).
- **Lives, Health & Score System:** 3 lives per stage attempt (4 hearts HP), wreath checkpoints, chimney gift deliveries, star ratings (up to **48 Stars** total), and Game Over / Retry flow.
- **Paginated Stage Select & Practice Mode:** 2-page stage selector (`L / R` to switch pages; `SELECT` toggles Unlock All Practice Mode) saving best scores and stars per stage.
- **Custom LiveArea:** Indexed 8-bit `icon0.png`, `bg.png`, `startup.png`, and `template.xml`.
- **Zero Copyright Risks:** All sprites, tilesets, fonts, OGG Vorbis music tracks, and WAV sound effects use CC0 public-domain assets.

---

## Stage Progression

### Page 1 — World 1 & World 2
- **World 1: Midnight Rooftops**
  - `1-1 Frosty Rooftops` *(Platform)* — Warm-up rooftop run with chimneys and early enemies.
  - `1-2 Chimney Blitz` *(Platform)* — Introduces hanging falling stalactites (`ICICLE_DROP`), leaping Frost Hoppers, and swooping Night Birds.
  - `1-3 Sleigh Run` *(Sleigh #1 — `88 px/s`)* — Classic midnight sleigh flight dropping presents into rooftop chimneys.
- **World 2: Alpine Village**
  - `2-1 Snowy Pine Trail` *(Platform)* — Village trail with cottages, fences, and bouncing enemies.
  - `2-2 Light Festival` *(Platform)* — Vertical/horizontal village routes featuring Toy Bots.
  - `2-3 Glacier Run` *(Platform)* — Slippery ice blocks, springs, and tighter platforming.
  - `2-4 Alpine Sleigh` *(Sleigh #2 — `108 px/s`)* — Raised snow hills, overhead archways with falling icicles, floor spikes, and rooftop snowmen tossing snowballs.
  - `2-5 Frostbot Titan` *(Mid-Boss)* — Ground fortress battle against the workshop sentinel **Frostbot Titan** with intro/outro dialogue.

### Page 2 — World 3 & World 4
- **World 3: Crystal Ice Palace**
  - `3-1 Aurora Caverns` *(Platform)* — Crumbling frost bridges, spikes, and cave stalactites.
  - `3-2 Starlight Spire` *(Platform)* — Tall vertical tower ascent to the summit sleigh pad.
  - `3-3 Crystal Sleigh` *(Sleigh #3 — `126 px/s`)* — Alternating cavern ceiling ridges and crystal pillars with narrow weaving gates, faster birds, and hanging icicles.
  - `3-4 Blizzard Wyvern` *(Aerial Sleigh Boss)* — High-altitude sleigh duel against the swooping **Blizzard Wyvern**!
- **World 4: North Pole Workshop**
  - `4-1 Toy Workshop` *(Platform)* — Conveyor belts, girders, and factory Toy Bots.
  - `4-2 Factory Sleigh` *(Sleigh #4 — `142 px/s`)* — Dual upper/lower girder routes, furnace fire vents, overhead chillers dropping icicles, and rooftop gunners.
  - `4-3 Blizzard Sleigh` *(Sleigh #5 — `158 px/s`)* — Peak storm slalom combining glacier pillars, furnace vents, falling stalactites, and dense aerial enemy waves.
  - `4-4 Frost Showdown` *(Boss)* — Arena battle against **Emperor Blizzard** with springs, girders, and icicle hazards.

---

## Enemies & Hazards

- **Falling Stalactites (from Stage `1-2` onward):** Hang from ceilings, tremble briefly as a warning (`0.38s`) when Santa approaches, then drop downward; can also be shattered early with snowballs or star/dash boosts.
- **Night Birds & Crystal Snowflakes:** Aerial patrol foes; Night Birds fly twice as fast (`64–84 px/s`) and can be stomped in platformer levels.
- **Frost Hoppers:** Hopping critters that patrol flat ledges in rhythmic arcs.
- **Toy Bots (Red & Blue):** Tough (`2 HP`) workshop patrols that speed up and pursue Santa on sight.
- **Spring-Loaded Toys (`JACK_TOY`):** Bouncing Jack-in-the-Box toys that compress and spring into the air; stomp from above for a high boost (`BOING!`) or dodge their rapid leaps.
- **Explosive Presents (`BOMB_PRESENT`):** Disguised purple-crimson presents with sparkling fuses; they arm and detonate shortly after Santa gets close—blast them safely from range with Snowballs (`[]`)!
- **Walk & Slide Penguins / Snowball-Tossing Snowmen:** Classic Arctic foes patrolling and lobbing snowballs.
- **Environmental Hazards:** Ice spikes, furnace fire vents, crumbling ice blocks, slippery ice surfaces, and factory conveyor belts.

---

## Controls (PS Vita)

### Platformer Stages
| Button | Action |
| :--- | :--- |
| **D-Pad / Left Stick** | Move left / right (`Down + X` to drop through one-way platforms) |
| **Cross (`X`)** | Jump (hold slightly for higher jump) |
| **Square (`[]`)** | Throw Snowball |
| **Circle (`O`)** | Dash Burst |
| **Triangle (`/\`)** | Drink Hot Cocoa (heal HP when in reserve) |
| **L / R / Touchscreen** | Activate **Starlight Bell Nova** (`100%` Bell Charge) |
| **START** | Pause Menu |

### Sleigh Stages & Endless Mode
| Button | Action |
| :--- | :--- |
| **D-Pad / Left Stick** | Steer Sleigh (Up / Down / Forward / Back) |
| **Cross (`X`)** | Drop Present down into chimneys |
| **Square (`[]`)** | Drop Present + Fire Forward Snowball |
| **Circle (`O`)** | Turbo Sleigh Dash (brief invulnerability) |
| **Triangle (`/\`)** | Drink Hot Cocoa (heal HP when in reserve) |
| **L / R / Touchscreen** | Activate **Starlight Bell Nova** (`100%` Bell Charge) |
| **START** | Pause Menu |

### Menus & Stage Select
- **D-Pad / Left Stick:** Navigate options / stages
- **Cross (`X`) / START:** Confirm / Play
- **Circle (`O`):** Back / Cancel
- **L / R (Stage Select):** Switch between World Pages (`1/2` and `2/2`)
- **SELECT (Stage Select):** Toggle *Unlock All Stages* (Practice Mode)

---

## Installation (PS Vita)

1. Copy `SantaStarlightDash.vpk` to your PS Vita memory card (for example `ux0:vpk/SantaStarlightDash.vpk`).
2. Open **VitaShell**, select `SantaStarlightDash.vpk`, and press **Cross (`X`)** to install.
3. Launch **Santa's Starlight Dash** from the LiveArea bubble.

---

## Building from Source

Requires **VitaSDK** (with `SDL2`, `SDL2_image`, `SDL2_mixer`, `SDL2_ttf` installed for `arm-vita-eabi`) and CMake `>= 3.16`.

```bash
mkdir -p build && cd build
cmake -G "MinGW Makefiles" -DCMAKE_TOOLCHAIN_FILE="$VITASDK/share/vita.toolchain.cmake" ..
cmake --build . -j4
```

Output package: `build/SantaStarlightDash.vpk` (`TITLE_ID`: `SNTA00001`).

---

## Credits & CC0 Assets

- **Game Design & Code:** **TheHeroGac**
- **Toolchain & Libraries:** **SDL2** & **VitaSDK** — Special thanks to all **VitaSDK** developers and contributors!
- **Art & Spritesheets (CC0 / OpenGameArt):**
  - *Holiday Expansion Set* (ZomBCool / jhanson9012)
  - *Christmas Village*, *Winter Pixel Pack*, *16x16 Holiday Sprites*, *Winter Tileset*
  - Penguin, Snowman, Crystal Snowflake, and Extra Creature/Bot sprite packs
- **Music & Audio (CC0 / OpenGameArt):**
  - *Jingle Bells*, *Christmas Synths*, *Merry X-Mas* (OGG Vorbis)
  - *512 Retro SFX Collection* (Juhani Junkala)
- **Font:** *Public Pixel* (GGBotNet, CC0)
