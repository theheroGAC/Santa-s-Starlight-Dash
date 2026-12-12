# Santa's Starlight Dash (v1.01)

**Created by TheHeroGac**

A festive 2D pixel-art action-platformer and sleigh-flight homebrew game built for **PlayStation Vita** (`SDL2` + `VitaSDK`).

- **Title ID:** `SNTA00001`
- **Version:** `01.01`
- **Target Resolution:** `480x272` integer-scaled crisply to PS Vita native `960x544`
- **Save Data:** `ux0:data/SantaStarlightDash/save.dat`

---

## What's New in v1.01

- **24 Stages Across 6 Worlds (3 Pages in Stage Select, 72 Total Stars):**
  - Added **World 5: Starlight Mines (`5-1`..`5-4`)** and **World 6: Polar Citadel (`6-1`..`6-4`)** with new Midnight Obsidian Citadel tiles and Aurora Citadel backdrop.
  - Added 2 new Sleigh gauntlets (**5-3 Meteor Sleigh** `180 px/s`, **6-3 Warp Storm Sleigh** `198 px/s`) and 2 new Boss encounters (**5-4 Clockwork Krampus** & **6-4 Polar Overlord**).
- **Cuter Santa Claus Mascot:** High-craft animated Santa sprite sheet (`Idle`, `Run`, `Jump`, `Slide/Dash`, Dialogue Portrait, and HUD icon).
- **New Horror-Toy & Nightmare Enemies:**
  - **Frost Zombies (`FROST_ZOMBIE`):** Undead frostbitten shamblers that lunge fast when Santa gets near (`2-3 HP`).
  - **Naughty Kids (`NAUGHTY_KID`):** Mischievous coal-tossing rascals that hop and hurl burning embers.
  - **Crazy Dolls (`CRAZY_DOLL`):** Manic wind-up porcelain dolls that chase and leap unpredictably (`2 HP`).
  - **Spooky Ghosts & Frost Wraiths (`SPOOKY_GHOST`, `FROST_WRAITH`):** EerieBoo-style white ghosts that surge behind Santa's back when he looks away, plus homing icy phantoms.
  - **Ember Wheels, Ambush Imps & Elf Gunners (`EMBER_WHEEL`, `AMBUSH_IMP`, `ELF_GUNNER`):** Fast spinning ember orbs (hazard on stomp!), camouflaged pop-up ambush traps, and flat-bolt sharpshooter bots.
- **More Dynamic Traps & Rising Difficulty:**
  - **Spinning Frost Saws (`SPIN_SAW`):** Indestructible gliding sawblades (stun temporarily with **Bell Nova**).
  - **Timed Flame Jets (`FLAME_JET`) & Pop-Up Floor Spikes (`TILE_POP_SPIKE`):** Rhythmic alternating fire geysers and floor spikes across stages and boss arenas.
  - **Escalating Challenge:** Enemy patrol speeds, aggression, fire rates, active Blizzard Wind gusts (`World 4-6`), and enemy counts scale noticeably stage by stage (`invuln` & `Star` windows tightened), plus **12 Badges** in *Badges & Records*.

---

## Stage Progression

### Page 1 — World 1 & World 2
- **World 1: Midnight Rooftops**
  - `1-1 Frosty Rooftops` *(Platform)* — Snowy rooftops introducing chimneys, naughty kids, ghosts, zombies & timed pop-spikes.
  - `1-2 Chimney Blitz` *(Platform)* — Springs, hanging stalactites (`ICICLE_DROP`), crazy dolls, saws & ambush imps.
  - `1-3 Sleigh Run` *(Sleigh #1 — `92 px/s`)* — Midnight sleigh delivery dodging birds, ghosts, flame vents & bomb presents.
- **World 2: Alpine Village**
  - `2-1 Snowy Pine Trail` *(Platform)* — Village cottages, zombies, ember wheels, elf gunners & haunted trails.
  - `2-2 Light Festival` *(Platform)* — Festival lights, crazy dolls, moving lifts, saws & flame jets.
  - `2-3 Glacier Run` *(Platform)* — Slippery glacier ice, frost wraiths, bomb presents & pop-spikes.
  - `2-4 Alpine Sleigh` *(Sleigh #2 — `112 px/s`)* — Arches with stalactites, rooftop gunners, ghosts & saws.
  - `2-5 Frostbot Titan` *(Mid-Boss)* — Battle against **Frostbot Titan** with pop-spike traps and minions.

### Page 2 — World 3 & World 4
- **World 3: Crystal Ice Palace**
  - `3-1 Aurora Caverns` *(Platform)* — Crumbling frost bridges, chasing wraiths, ghosts & ambush imps.
  - `3-2 Starlight Spire` *(Platform)* — Vertical spire climb past ghosts, crazy dolls, saws & flame vents.
  - `3-3 Crystal Sleigh` *(Sleigh #3 — `132 px/s`)* — Crystal pillar slalom with narrow icicle gates and spinning saws.
  - `3-4 Blizzard Wyvern` *(Aerial Sleigh Boss)* — High-altitude sleigh battle against **Blizzard Wyvern** and sky phantoms.
- **World 4: North Pole Workshop**
  - `4-1 Toy Workshop` *(Platform)* — Conveyor belts, crazy dolls, naughty kids, gunners & flame jets.
  - `4-2 Factory Sleigh` *(Sleigh #4 — `148 px/s`)* — Dual-lane factory beams, furnace vents & gunners.
  - `4-3 Blizzard Sleigh` *(Sleigh #5 — `166 px/s`)* — Storm winds, glacier spikes, saws & frost wraith waves.
  - `4-4 Frost Showdown` *(Boss)* — Arena duel against **Emperor Blizzard** with girder minions and floor spikes.

### Page 3 — World 5 & World 6 (`v1.01`)
- **World 5: Starlight Mines**
  - `5-1 Starlit Mines` *(Platform)* — Obsidian mines, crumbling paths, ghosts, zombies & ember wheels.
  - `5-2 Clockwork Gauntlet` *(Platform)* — Alternating triple flame jets, conveyors, saws & crazy dolls.
  - `5-3 Meteor Sleigh` *(Sleigh #6 — `180 px/s`)* — High-speed midnight mine canyon with dense hazards.
  - `5-4 Clockwork Krampus` *(Boss)* — Twin flame-jet arena against **Clockwork Krampus**.
- **World 6: Polar Citadel**
  - `6-1 Frozen Ruins` *(Platform)* — Active blizzard wind gusts, crumbling ruins & zombie/doll/ghost swarms.
  - `6-2 Skyward Spire II` *(Platform)* — Massive 5-tier citadel ascent under wind gusts & trap gauntlets.
  - `6-3 Warp Storm Sleigh` *(Sleigh #7 — `198 px/s`)* — Peak storm sleigh trial leading to the citadel throne room.
  - `6-4 Crown of Winter` *(True Final Boss)* — Ultimate battle against **Polar Overlord**, followed by the **Merry Christmas** finale.

---

## Enemies & Traps Overview

- **Zombies (`FROST_ZOMBIE`):** Slow shamblers that lunge fast when close (`2-3 HP`).
- **Naughty Kids (`NAUGHTY_KID`):** Hopping rascals hurling glowing coal arcs (`1-2 HP`).
- **Crazy Dolls (`CRAZY_DOLL`):** Wind-up porcelain dolls that pounce unpredictably (`2 HP`).
- **Ghosts & Frost Wraiths (`SPOOKY_GHOST`, `FROST_WRAITH`):** Eerie spectral hunters (`SPOOKY_GHOST` rushes faster when Santa looks away!).
- **Ember Wheels, Ambush Imps & Elf Gunners:** Stomp-immune flame orbs, hidden snow-mound ambushes, and horizontal plasma bots.
- **Spring Toys & Explosive Presents (`JACK_TOY`, `BOMB_PRESENT`):** High-bounce spring traps and proximity bombs.
- **Stalactites, Buzzsaws, Flame Jets & Pop-Up Spikes:** Falling icicles, indestructible gliding sawblades (stunnable via **Bell Nova**), timed flame geysers, and rhythmic floor spikes.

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
- **L / R (Stage Select):** Switch between World Pages (`1/3`, `2/3`, `3/3`)
- **SELECT (Stage Select):** Toggle *Unlock All Stages* (Practice Mode)

---

## Installation (PS Vita)

1. Copy `SantaStarlightDash.vpk` to your PS Vita memory card (for example `ux0:vpk/SantaStarlightDash.vpk`).
2. Open **VitaShell**, select `SantaStarlightDash.vpk`, and press **Cross (`X`)** to install (upgrades existing `01.00` save files seamlessly to `01.01`).
3. Launch **Santa's Starlight Dash** from the LiveArea bubble.

---

## Building from Source

Requires **VitaSDK** (with `SDL2`, `SDL2_image`, `SDL2_mixer`, `SDL2_ttf` installed for `arm-vita-eabi`) and CMake `>= 3.16`.

```bash
mkdir -p build && cd build
cmake -G "MinGW Makefiles" -DCMAKE_TOOLCHAIN_FILE="$VITASDK/share/vita.toolchain.cmake" ..
cmake --build . -j4
```

Output package: `build/SantaStarlightDash.vpk` (`TITLE_ID`: `SNTA00001`, `VERSION`: `01.01`).

---

## Credits & CC0 Assets

- **Game Design & Code:** **TheHeroGac**
- **Toolchain & Libraries:** **SDL2** & **VitaSDK** — Special thanks to all **VitaSDK** developers and contributors!
- **Art & Spritesheets (CC0 / OpenGameArt):**
  - *Holiday Expansion Set* (ZomBCool / jhanson9012)
  - *Santa Claus Free Sprites* (pzUH, CC0)
  - *Christmas Village*, *Winter Pixel Pack*, *16x16 Holiday Sprites*, *Winter Tileset*
  - Penguin, Snowman, Crystal Snowflake, and Extra Creature/Ghost/Bot sprite packs
- **Music & Audio (CC0 / OpenGameArt):**
  - *Jingle Bells*, *Christmas Synths*, *Merry X-Mas* (OGG Vorbis)
  - *512 Retro SFX Collection* (Juhani Junkala)
- **Font:** *Public Pixel* (GGBotNet, CC0)
