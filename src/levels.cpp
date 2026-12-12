#include "levels.hpp"
#include <algorithm>

namespace {

void setTile(LevelDef& lvl, int x, int y, uint8_t solid, uint8_t vis) {
    if (x < 0 || y < 0 || x >= lvl.width || y >= lvl.height) return;
    int idx = y * lvl.width + x;
    lvl.solid[idx] = solid;
    lvl.visual[idx] = vis;
}

void addSnowBlock(LevelDef& lvl, int x, int y, int w, int h) {
    for (int j = 0; j < h; ++j) {
        for (int i = 0; i < w; ++i) {
            uint8_t v = VIS_SNOW_MID_M;
            if (j == 0) {
                if (i == 0) v = VIS_SNOW_TOP_L;
                else if (i == w - 1) v = VIS_SNOW_TOP_R;
                else v = VIS_SNOW_TOP_M;
            } else if (j == h - 1) {
                if (i == 0) v = VIS_SNOW_BOT_L;
                else if (i == w - 1) v = VIS_SNOW_BOT_R;
                else v = VIS_SNOW_BOT_M;
            } else {
                if (i == 0) v = VIS_SNOW_MID_L;
                else if (i == w - 1) v = VIS_SNOW_MID_R;
                else v = VIS_SNOW_MID_M;
            }
            setTile(lvl, x + i, y + j, TILE_SOLID, v);
        }
    }
}

void addIceBlock(LevelDef& lvl, int x, int y, int w, int h, bool slippery = true) {
    uint8_t sol = slippery ? TILE_ICE_SLIP : TILE_SOLID;
    for (int j = 0; j < h; ++j) {
        for (int i = 0; i < w; ++i) {
            uint8_t v = VIS_ICE_MID_M;
            if (j == 0) {
                if (i == 0) v = VIS_ICE_TOP_L;
                else if (i == w - 1) v = VIS_ICE_TOP_R;
                else v = VIS_ICE_TOP_M;
            } else {
                if (i == 0) v = VIS_ICE_MID_L;
                else if (i == w - 1) v = VIS_ICE_MID_R;
                else v = VIS_ICE_MID_M;
            }
            setTile(lvl, x + i, y + j, sol, v);
        }
    }
}

void addCitadelBlock(LevelDef& lvl, int x, int y, int w, int h, bool slippery = false) {
    uint8_t sol = slippery ? TILE_ICE_SLIP : TILE_SOLID;
    for (int j = 0; j < h; ++j) {
        for (int i = 0; i < w; ++i) {
            uint8_t v = VIS_CITADEL_MID_M;
            if (j == 0) {
                if (i == 0) v = VIS_CITADEL_TOP_L;
                else if (i == w - 1) v = VIS_CITADEL_TOP_R;
                else v = VIS_CITADEL_TOP_M;
            } else {
                if (i == 0) v = VIS_CITADEL_MID_L;
                else if (i == w - 1) v = VIS_CITADEL_MID_R;
                else v = VIS_CITADEL_MID_M;
            }
            setTile(lvl, x + i, y + j, sol, v);
        }
    }
}

void addBrickRoof(LevelDef& lvl, int x, int y, int w, int h) {
    for (int j = 0; j < h; ++j) {
        for (int i = 0; i < w; ++i) {
            setTile(lvl, x + i, y + j, TILE_SOLID, j == 0 ? VIS_BRICK_TOP : VIS_BRICK_MID);
        }
    }
}

void addSnowBridge(LevelDef& lvl, int x, int y, int w) {
    for (int i = 0; i < w; ++i) {
        uint8_t v = VIS_SNOW_BRIDGE_M;
        if (i == 0) v = VIS_SNOW_BRIDGE_L;
        else if (i == w - 1) v = VIS_SNOW_BRIDGE_R;
        setTile(lvl, x + i, y, TILE_ONEWAY, v);
    }
}

void addGirderBridge(LevelDef& lvl, int x, int y, int w) {
    for (int i = 0; i < w; ++i) {
        uint8_t v = VIS_FACTORY_GIRDER_M;
        if (i == 0) v = VIS_FACTORY_GIRDER_L;
        else if (i == w - 1) v = VIS_FACTORY_GIRDER_R;
        setTile(lvl, x + i, y, TILE_ONEWAY, v);
    }
}

void addCitadelBridge(LevelDef& lvl, int x, int y, int w) {
    for (int i = 0; i < w; ++i) {
        uint8_t v = VIS_CITADEL_GIRDER_M;
        if (i == 0) v = VIS_CITADEL_GIRDER_L;
        else if (i == w - 1) v = VIS_CITADEL_GIRDER_R;
        setTile(lvl, x + i, y, TILE_ONEWAY, v);
    }
}

void addWorkshopBlock(LevelDef& lvl, int x, int y, int w, int h, uint8_t topVis, uint8_t bodyVis) {
    for (int j = 0; j < h; ++j) {
        for (int i = 0; i < w; ++i) {
            setTile(lvl, x + i, y + j, TILE_SOLID, j == 0 ? topVis : bodyVis);
        }
    }
}

void addChimney(LevelDef& lvl, int x, int topY, int baseH) {
    for (int j = 0; j < baseH; ++j) {
        uint8_t v = (j == 0) ? VIS_CHIMNEY_TOP : VIS_CHIMNEY_DARK;
        setTile(lvl, x, topY + j, TILE_SOLID, v);
        setTile(lvl, x + 1, topY + j, TILE_SOLID, v);
    }
    ChimneyObj c;
    c.x = static_cast<float>(x * TILE_SIZE);
    c.y = static_cast<float>(topY * TILE_SIZE);
    c.width = 32;
    c.delivered = false;
    c.animTimer = 0.0f;
    lvl.chimneys.push_back(c);
}

void addSpikes(LevelDef& lvl, int x, int y, int w) {
    for (int i = 0; i < w; ++i) {
        setTile(lvl, x + i, y, TILE_SPIKE, VIS_SPIKE_ICE);
    }
}

void addPopSpikes(LevelDef& lvl, int x, int y, int w) {
    for (int i = 0; i < w; ++i) {
        setTile(lvl, x + i, y, TILE_POP_SPIKE, VIS_POP_SPIKE);
    }
}

void addFireHazard(LevelDef& lvl, int x, int y, int w) {
    for (int i = 0; i < w; ++i) {
        setTile(lvl, x + i, y, TILE_FIRE, VIS_FIRE_ANIM);
    }
}

void addSpring(LevelDef& lvl, int x, int y) {
    setTile(lvl, x, y, TILE_SPRING, VIS_SPRING_CANDY);
}

void addConveyor(LevelDef& lvl, int x, int y, int w, bool rightDir) {
    for (int i = 0; i < w; ++i) {
        setTile(lvl, x + i, y, rightDir ? TILE_CONVEYOR_R : TILE_CONVEYOR_L,
                rightDir ? VIS_FACTORY_RED : VIS_FACTORY_BLUE);
    }
}

void addCrumble(LevelDef& lvl, int x, int y, int w) {
    for (int i = 0; i < w; ++i) {
        setTile(lvl, x + i, y, TILE_CRUMBLE, VIS_FACTORY_ICE_BOX);
        CrumbleTile ct;
        ct.tx = x + i;
        ct.ty = y;
        ct.state = 0;
        ct.timer = 0.0f;
        lvl.crumbles.push_back(ct);
    }
}

void addDecor(LevelDef& lvl, DecorKind kind, int tx, int ty) {
    DecorObj d;
    d.kind = kind;
    d.x = static_cast<float>(tx * TILE_SIZE);
    d.y = static_cast<float>(ty * TILE_SIZE);
    lvl.decors.push_back(d);
}

void addLightsRow(LevelDef& lvl, int tx, int ty, int count) {
    for (int i = 0; i < count; ++i) {
        addDecor(lvl, DecorKind::STRING_LIGHTS, tx + i, ty);
    }
}

void addFenceRow(LevelDef& lvl, DecorKind kind, int tx, int ty, int count) {
    int step = (kind == DecorKind::FENCE_ICE) ? 3 : 2;
    for (int i = 0; i < count; ++i) {
        addDecor(lvl, kind, tx + i * step, ty);
    }
}

void addPresent(LevelDef& lvl, int tx, int ty, int colorIdx) {
    PickupObj p;
    p.kind = PickupKind::PRESENT;
    p.colorVariant = colorIdx % 7;
    p.x = static_cast<float>(tx * TILE_SIZE);
    p.y = static_cast<float>(ty * TILE_SIZE);
    p.baseY = p.y;
    p.phase = static_cast<float>((tx + ty) * 0.45f);
    p.collected = false;
    lvl.pickups.push_back(p);
}

void addPresentLine(LevelDef& lvl, int tx, int ty, int count, int stepX = 2, int startColor = 0) {
    for (int i = 0; i < count; ++i) {
        addPresent(lvl, tx + i * stepX, ty, startColor + i);
    }
}

void addPresentArc(LevelDef& lvl, int tx, int ty, int count, int heightTiles) {
    for (int i = 0; i < count; ++i) {
        int dy = (i == 0 || i == count - 1) ? 0 : -heightTiles;
        addPresent(lvl, tx + i * 2, ty + dy, i);
    }
}

void addPickup(LevelDef& lvl, PickupKind kind, int tx, int ty) {
    PickupObj p;
    p.kind = kind;
    p.colorVariant = 0;
    p.x = static_cast<float>(tx * TILE_SIZE);
    p.y = static_cast<float>(ty * TILE_SIZE);
    p.baseY = p.y;
    p.phase = static_cast<float>(tx * 0.3f);
    p.collected = false;
    lvl.pickups.push_back(p);
}

void addEnemy(LevelDef& lvl, EnemyKind kind, int tx, int ty, int minTx, int maxTx) {
    EnemyObj e;
    e.kind = kind;
    e.x = static_cast<float>(tx * TILE_SIZE);
    e.y = static_cast<float>(ty * TILE_SIZE);
    e.startX = e.x;
    e.startY = e.y;
    e.patrolMinX = static_cast<float>(minTx * TILE_SIZE);
    e.patrolMaxX = static_cast<float>(maxTx * TILE_SIZE);
    e.vx = (kind == EnemyKind::SNOWFLAKE_FLY || kind == EnemyKind::FROST_WRAITH || kind == EnemyKind::SPOOKY_GHOST) ? -34.0f : -38.0f;
    e.vy = 0.0f;
    int hpVal = 1;
    if (kind == EnemyKind::BOSS_BLIZZARD) hpVal = 24;
    else if (kind == EnemyKind::BOSS_MECH) hpVal = (lvl.id >= 16) ? 28 : 22;
    else if (kind == EnemyKind::BOSS_SKY_WYVERN) hpVal = 24;
    else if (kind == EnemyKind::BOSS_OVERLORD) hpVal = 32;
    else if (kind == EnemyKind::SPIN_SAW || kind == EnemyKind::FLAME_JET) hpVal = 99;
    else if (kind == EnemyKind::TOY_BOT_RED || kind == EnemyKind::TOY_BOT_BLUE ||
             kind == EnemyKind::ELF_GUNNER || kind == EnemyKind::FROST_ZOMBIE) hpVal = (lvl.id >= 14) ? 3 : 2;
    else if (kind == EnemyKind::SNOWMAN_THROW || kind == EnemyKind::SNOWFLAKE_FLY ||
             kind == EnemyKind::EMBER_WHEEL || kind == EnemyKind::AMBUSH_IMP ||
             kind == EnemyKind::FROST_WRAITH || kind == EnemyKind::CRAZY_DOLL ||
             kind == EnemyKind::SPOOKY_GHOST) hpVal = 2;
    else if (kind == EnemyKind::NAUGHTY_KID) hpVal = (lvl.id >= 10) ? 2 : 1;
    e.hp = hpVal;
    e.maxHp = e.hp;
    e.facing = -1;
    e.state = 0;
    e.timer = 0.0f;
    e.shootTimer = 1.15f;
    e.animTime = (kind == EnemyKind::FLAME_JET) ? static_cast<float>((tx % 2) * 1.5f) : (static_cast<float>(tx % 5) * 0.15f);
    e.hurtFlash = 0.0f;
    e.alive = true;
    lvl.enemies.push_back(e);
}

void addMovingPlatform(LevelDef& lvl, int sx, int sy, int ex, int ey, int widthTiles, float speed) {
    MovingPlatform mp;
    mp.startX = static_cast<float>(sx * TILE_SIZE);
    mp.startY = static_cast<float>(sy * TILE_SIZE);
    mp.endX = static_cast<float>(ex * TILE_SIZE);
    mp.endY = static_cast<float>(ey * TILE_SIZE);
    mp.x = mp.startX;
    mp.y = mp.startY;
    mp.widthTiles = widthTiles;
    mp.speed = speed;
    mp.t = 0.0f;
    mp.dir = 1;
    mp.dx = 0.0f;
    mp.dy = 0.0f;
    lvl.platforms.push_back(mp);
}

void initEmpty(LevelDef& lvl, int w, int h) {
    lvl.width = w;
    lvl.height = h;
    lvl.solid.assign(w * h, TILE_EMPTY);
    lvl.visual.assign(w * h, VIS_NONE);
}

LevelDef makeLevel1() {
    LevelDef lvl;
    lvl.id = 0;
    lvl.worldName = "WORLD 1: MIDNIGHT ROOFTOPS";
    lvl.levelName = "1-1 FROSTY ROOFTOPS";
    lvl.subtitle = "Leap across snowy roofs & watch for naughty foes!";
    lvl.biome = BiomeId::ROOFTOP;
    lvl.mode = LevelMode::PLATFORM;
    lvl.bgm = BgmId::ROOFTOPS;
    initEmpty(lvl, 140, 20);

    addBrickRoof(lvl, 0, 15, 28, 5);
    addDecor(lvl, DecorKind::TREE_XMAS_SMALL, 4, 14);
    addDecor(lvl, DecorKind::LAMP_POST, 9, 13);
    addPresentLine(lvl, 8, 13, 3, 2, 0);
    addEnemy(lvl, EnemyKind::PENGUIN_WALK, 12, 14, 7, 16);
    addChimney(lvl, 18, 12, 3);
    addEnemy(lvl, EnemyKind::NAUGHTY_KID, 23, 14, 21, 26);
    addDecor(lvl, DecorKind::TREE_XMAS_SMALL, 24, 14);

    addBrickRoof(lvl, 31, 14, 22, 6);
    addPresentArc(lvl, 28, 12, 3, 2);
    addEnemy(lvl, EnemyKind::FROST_ZOMBIE, 36, 13, 32, 41);
    addPopSpikes(lvl, 42, 13, 2);
    addEnemy(lvl, EnemyKind::SPOOKY_GHOST, 41, 8, 34, 49);
    addEnemy(lvl, EnemyKind::NIGHT_BIRD, 49, 8, 43, 52);
    addPresentLine(lvl, 36, 11, 3, 2, 3);
    addChimney(lvl, 46, 11, 3);

    addSnowBridge(lvl, 56, 12, 6);
    addEnemy(lvl, EnemyKind::SNOWFLAKE_FLY, 59, 8, 53, 64);
    addPresent(lvl, 58, 10, 5);
    addPresent(lvl, 60, 10, 6);

    addBrickRoof(lvl, 65, 14, 26, 6);
    addPickup(lvl, PickupKind::WREATH_CHECKPOINT, 67, 13);
    addDecor(lvl, DecorKind::COTTAGE, 70, 11);
    addEnemy(lvl, EnemyKind::AMBUSH_IMP, 73, 13, 70, 76);
    addEnemy(lvl, EnemyKind::SNOWMAN_THROW, 80, 13, 76, 84);
    addChimney(lvl, 86, 11, 3);
    addPickup(lvl, PickupKind::COCOA, 74, 13);

    addBrickRoof(lvl, 94, 12, 18, 8);
    addPresentArc(lvl, 91, 10, 3, 2);
    addEnemy(lvl, EnemyKind::CRAZY_DOLL, 101, 11, 95, 109);
    addEnemy(lvl, EnemyKind::SPOOKY_GHOST, 104, 6, 95, 111);
    addPresentLine(lvl, 98, 9, 4, 2, 1);

    addBrickRoof(lvl, 115, 14, 25, 6);
    addEnemy(lvl, EnemyKind::FROST_HOPPER, 117, 13, 115, 119);
    addChimney(lvl, 120, 11, 3);
    addEnemy(lvl, EnemyKind::FROST_ZOMBIE, 125, 13, 123, 129);
    addEnemy(lvl, EnemyKind::PENGUIN_SLIDE, 131, 13, 129, 134);
    addDecor(lvl, DecorKind::TREE_MAIN_VILLAGE, 127, 10);
    addPresentLine(lvl, 124, 12, 3, 2, 4);

    lvl.startX = 3 * TILE_SIZE;
    lvl.startY = 14 * TILE_SIZE;
    lvl.exitX = 134 * TILE_SIZE;
    lvl.exitY = 13 * TILE_SIZE;
    return lvl;
}

LevelDef makeLevel2() {
    LevelDef lvl;
    lvl.id = 1;
    lvl.worldName = "WORLD 1: MIDNIGHT ROOFTOPS";
    lvl.levelName = "1-2 CHIMNEY BLITZ";
    lvl.subtitle = "Dodge ghosts, zombies & timed floor spikes!";
    lvl.biome = BiomeId::ROOFTOP;
    lvl.mode = LevelMode::PLATFORM;
    lvl.bgm = BgmId::ROOFTOPS;
    initEmpty(lvl, 165, 24);

    addBrickRoof(lvl, 0, 18, 26, 6);
    addDecor(lvl, DecorKind::TREE_XMAS_SMALL, 3, 17);
    addEnemy(lvl, EnemyKind::FROST_ZOMBIE, 9, 17, 5, 13);
    addPresentLine(lvl, 7, 16, 3, 2, 0);
    addSpring(lvl, 14, 17);
    addSnowBridge(lvl, 13, 12, 8);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 16, 13, 16, 16);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 19, 13, 19, 19);
    addEnemy(lvl, EnemyKind::NAUGHTY_KID, 17, 11, 14, 20);
    addPresentLine(lvl, 14, 10, 3, 2, 2);
    addChimney(lvl, 22, 15, 3);

    addBrickRoof(lvl, 29, 17, 27, 7);
    addEnemy(lvl, EnemyKind::FROST_HOPPER, 32, 16, 29, 34);
    addFireHazard(lvl, 36, 16, 2);
    addEnemy(lvl, EnemyKind::CRAZY_DOLL, 44, 16, 39, 49);
    addPopSpikes(lvl, 50, 16, 2);
    addEnemy(lvl, EnemyKind::SPOOKY_GHOST, 46, 11, 38, 53);
    addPresentArc(lvl, 35, 14, 3, 2);
    addPickup(lvl, PickupKind::TRIPLE_SHOT, 39, 13);
    addSpring(lvl, 53, 16);

    addBrickRoof(lvl, 56, 12, 18, 12);
    addChimney(lvl, 60, 9, 3);
    addEnemy(lvl, EnemyKind::SNOWMAN_THROW, 67, 11, 63, 72);
    addEnemy(lvl, EnemyKind::NIGHT_BIRD, 62, 6, 56, 72);
    addEnemy(lvl, EnemyKind::SPIN_SAW, 68, 9, 63, 72);
    addPickup(lvl, PickupKind::STAR, 64, 8);
    addPresentLine(lvl, 58, 7, 4, 2, 4);

    addBrickRoof(lvl, 77, 17, 28, 7);
    addPickup(lvl, PickupKind::WREATH_CHECKPOINT, 79, 16);
    addDecor(lvl, DecorKind::LAMP_POST, 82, 15);
    addEnemy(lvl, EnemyKind::TOY_BOT_RED, 83, 16, 80, 86);
    addFireHazard(lvl, 88, 16, 2);
    addEnemy(lvl, EnemyKind::EMBER_WHEEL, 95, 16, 91, 99);
    addEnemy(lvl, EnemyKind::NIGHT_BIRD, 94, 10, 86, 104);
    addEnemy(lvl, EnemyKind::SPOOKY_GHOST, 84, 11, 78, 92);
    addChimney(lvl, 101, 14, 3);

    addBrickRoof(lvl, 108, 15, 22, 9);
    addSpring(lvl, 110, 14);
    addSnowBridge(lvl, 113, 10, 10);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 116, 11, 116, 116);
    addEnemy(lvl, EnemyKind::JACK_TOY, 125, 14, 120, 129);
    addEnemy(lvl, EnemyKind::AMBUSH_IMP, 115, 14, 112, 119);
    addPresentLine(lvl, 114, 8, 4, 2, 1);
    addPickup(lvl, PickupKind::COCOA, 122, 14);
    addEnemy(lvl, EnemyKind::SNOWFLAKE_FLY, 121, 11, 112, 129);

    addBrickRoof(lvl, 133, 16, 32, 8);
    addChimney(lvl, 139, 13, 3);
    addEnemy(lvl, EnemyKind::FROST_ZOMBIE, 147, 15, 142, 152);
    addEnemy(lvl, EnemyKind::SPOOKY_GHOST, 148, 9, 137, 157);
    addEnemy(lvl, EnemyKind::NAUGHTY_KID, 156, 15, 153, 161);
    addDecor(lvl, DecorKind::TREE_XMAS_SMALL, 155, 15);
    addPresentLine(lvl, 144, 13, 3, 2, 3);

    lvl.startX = 2 * TILE_SIZE;
    lvl.startY = 17 * TILE_SIZE;
    lvl.exitX = 159 * TILE_SIZE;
    lvl.exitY = 15 * TILE_SIZE;
    return lvl;
}

LevelDef makeLevel3() {
    LevelDef lvl;
    lvl.id = 2;
    lvl.worldName = "WORLD 1: MIDNIGHT ROOFTOPS";
    lvl.levelName = "1-3 SLEIGH RUN";
    lvl.subtitle = "Press [] or X to drop gifts & shoot ghosts!";
    lvl.biome = BiomeId::ROOFTOP;
    lvl.mode = LevelMode::SLEIGH;
    lvl.bgm = BgmId::MENU;
    lvl.scrollSpeed = 92.0f;
    initEmpty(lvl, 220, 17);
    lvl.sleighLengthPx = 212 * TILE_SIZE;

    addBrickRoof(lvl, 0, 14, 220, 3);
    int chimXs[] = {28, 58, 92, 126, 160, 192};
    for (int cx : chimXs) {
        addChimney(lvl, cx, 11, 3);
        addDecor(lvl, DecorKind::TREE_XMAS_SMALL, cx + 4, 13);
    }

    for (int x = 14; x < 205; x += 18) {
        int py = 4 + ((x / 18) % 3) * 2;
        addPresentLine(lvl, x, py, 3, 2, x);
    }
    addPickup(lvl, PickupKind::STAR, 75, 5);
    addPickup(lvl, PickupKind::COCOA, 112, 6);
    addPickup(lvl, PickupKind::STAR, 148, 4);

    int flakeXs[] = {26, 36, 46, 55, 68, 78, 86, 98, 108, 118, 132, 142, 154, 166, 176, 188, 198, 206};
    for (int i = 0; i < 18; ++i) {
        int fy = 3 + (i % 4) * 2;
        EnemyKind k = (i % 4 == 0) ? EnemyKind::SPOOKY_GHOST : ((i % 2 == 1) ? EnemyKind::NIGHT_BIRD : EnemyKind::SNOWFLAKE_FLY);
        addEnemy(lvl, k, flakeXs[i], fy, flakeXs[i] - 5, flakeXs[i] + 5);
    }
    addEnemy(lvl, EnemyKind::SNOWMAN_THROW, 42, 13, 38, 46);
    addEnemy(lvl, EnemyKind::NAUGHTY_KID, 74, 13, 70, 79);
    addEnemy(lvl, EnemyKind::SNOWMAN_THROW, 110, 13, 106, 115);
    addEnemy(lvl, EnemyKind::NAUGHTY_KID, 176, 13, 172, 181);
    addEnemy(lvl, EnemyKind::FLAME_JET, 84, 13, 84, 84);
    addEnemy(lvl, EnemyKind::FLAME_JET, 144, 13, 144, 144);
    addEnemy(lvl, EnemyKind::SPIN_SAW, 120, 7, 114, 126);
    addEnemy(lvl, EnemyKind::BOMB_PRESENT, 92, 6, 87, 97);
    addEnemy(lvl, EnemyKind::BOMB_PRESENT, 150, 5, 145, 155);
    addEnemy(lvl, EnemyKind::BOMB_PRESENT, 190, 7, 185, 195);

    lvl.startX = 5 * TILE_SIZE;
    lvl.startY = 6 * TILE_SIZE;
    lvl.exitX = 212 * TILE_SIZE;
    lvl.exitY = 6 * TILE_SIZE;
    return lvl;
}

LevelDef makeLevel4() {
    LevelDef lvl;
    lvl.id = 3;
    lvl.worldName = "WORLD 2: ALPINE VILLAGE";
    lvl.levelName = "2-1 SNOWY PINE TRAIL";
    lvl.subtitle = "Watch out for frost zombies & crazy dolls!";
    lvl.biome = BiomeId::VILLAGE;
    lvl.mode = LevelMode::PLATFORM;
    lvl.bgm = BgmId::VILLAGE;
    initEmpty(lvl, 175, 22);

    addSnowBlock(lvl, 0, 16, 28, 6);
    addDecor(lvl, DecorKind::TREE_SNOW_PINE, 4, 13);
    addDecor(lvl, DecorKind::SIGN_POST, 8, 15);
    addFenceRow(lvl, DecorKind::FENCE_SNOW, 10, 15, 2);
    addPresentLine(lvl, 11, 14, 3, 2, 0);
    addEnemy(lvl, EnemyKind::FROST_ZOMBIE, 12, 15, 6, 16);
    addPopSpikes(lvl, 17, 15, 2);
    addEnemy(lvl, EnemyKind::NAUGHTY_KID, 22, 15, 19, 26);

    addSnowBlock(lvl, 31, 15, 24, 7);
    addDecor(lvl, DecorKind::COTTAGE, 33, 12);
    addEnemy(lvl, EnemyKind::CRAZY_DOLL, 36, 14, 32, 39);
    addChimney(lvl, 41, 12, 3);
    addSnowBridge(lvl, 35, 10, 6);
    addPresentLine(lvl, 36, 8, 3, 2, 3);
    addEnemy(lvl, EnemyKind::SPOOKY_GHOST, 44, 7, 36, 52);
    addEnemy(lvl, EnemyKind::SNOWMAN_THROW, 48, 14, 44, 53);

    addSnowBridge(lvl, 58, 13, 6);
    addPresent(lvl, 60, 11, 5);
    addSnowBridge(lvl, 66, 11, 6);
    addPresent(lvl, 68, 9, 6);
    addEnemy(lvl, EnemyKind::NIGHT_BIRD, 64, 8, 56, 74);

    addSnowBlock(lvl, 75, 16, 30, 6);
    addPickup(lvl, PickupKind::WREATH_CHECKPOINT, 77, 15);
    addDecor(lvl, DecorKind::TREE_DARK_PINE, 80, 13);
    addEnemy(lvl, EnemyKind::EMBER_WHEEL, 82, 15, 78, 86);
    addSpikes(lvl, 87, 15, 2);
    addEnemy(lvl, EnemyKind::SPOOKY_GHOST, 92, 10, 82, 100);
    addEnemy(lvl, EnemyKind::JACK_TOY, 94, 15, 90, 99);
    addChimney(lvl, 101, 13, 3);
    addPickup(lvl, PickupKind::COCOA, 84, 15);

    addSnowBlock(lvl, 108, 14, 26, 8);
    addDecor(lvl, DecorKind::SNOW_BUSH, 112, 13);
    addEnemy(lvl, EnemyKind::ELF_GUNNER, 111, 13, 108, 114);
    addEnemy(lvl, EnemyKind::SNOWMAN_THROW, 118, 13, 115, 124);
    addEnemy(lvl, EnemyKind::FLAME_JET, 125, 13, 125, 125);
    addChimney(lvl, 128, 11, 3);
    addSnowBridge(lvl, 115, 9, 8);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 117, 10, 117, 117);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 121, 10, 121, 121);
    addPresentLine(lvl, 116, 7, 4, 2, 1);

    addSnowBlock(lvl, 137, 15, 38, 7);
    addEnemy(lvl, EnemyKind::AMBUSH_IMP, 141, 14, 138, 144);
    addDecor(lvl, DecorKind::TREE_SNOW_PINE, 142, 12);
    addEnemy(lvl, EnemyKind::FROST_ZOMBIE, 150, 14, 145, 156);
    addEnemy(lvl, EnemyKind::SPIN_SAW, 155, 11, 147, 162);
    addChimney(lvl, 160, 12, 3);
    addEnemy(lvl, EnemyKind::CRAZY_DOLL, 166, 14, 163, 171);
    addDecor(lvl, DecorKind::LAMP_POST, 166, 13);
    addPresentLine(lvl, 146, 13, 3, 2, 4);

    lvl.startX = 3 * TILE_SIZE;
    lvl.startY = 15 * TILE_SIZE;
    lvl.exitX = 170 * TILE_SIZE;
    lvl.exitY = 14 * TILE_SIZE;
    return lvl;
}

LevelDef makeLevel5() {
    LevelDef lvl;
    lvl.id = 4;
    lvl.worldName = "WORLD 2: ALPINE VILLAGE";
    lvl.levelName = "2-2 LIGHT FESTIVAL";
    lvl.subtitle = "Naughty kids, haunted dolls & spinning saws!";
    lvl.biome = BiomeId::VILLAGE;
    lvl.mode = LevelMode::PLATFORM;
    lvl.bgm = BgmId::VILLAGE;
    initEmpty(lvl, 185, 24);

    addSnowBlock(lvl, 0, 17, 26, 7);
    addDecor(lvl, DecorKind::TREE_MAIN_VILLAGE, 5, 13);
    addDecor(lvl, DecorKind::LAMP_POST, 11, 15);
    addLightsRow(lvl, 10, 14, 8);
    addChimney(lvl, 19, 14, 3);
    addEnemy(lvl, EnemyKind::NAUGHTY_KID, 12, 16, 7, 17);
    addEnemy(lvl, EnemyKind::FROST_HOPPER, 23, 16, 21, 25);
    addPresentLine(lvl, 12, 15, 3, 2, 0);

    addSnowBlock(lvl, 29, 16, 16, 8);
    addSpring(lvl, 32, 15);
    addSnowBridge(lvl, 34, 10, 10);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 37, 11, 37, 37);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 41, 11, 41, 41);
    addEnemy(lvl, EnemyKind::SPIN_SAW, 39, 9, 34, 43);
    addPresentLine(lvl, 35, 8, 4, 2, 2);
    addPickup(lvl, PickupKind::STAR, 42, 9);
    addEnemy(lvl, EnemyKind::CRAZY_DOLL, 39, 15, 34, 43);

    addSpikes(lvl, 46, 22, 18);
    addMovingPlatform(lvl, 48, 15, 58, 15, 4, 46.0f);
    addEnemy(lvl, EnemyKind::SPOOKY_GHOST, 54, 9, 46, 62);
    addEnemy(lvl, EnemyKind::NIGHT_BIRD, 51, 12, 46, 61);
    addPresentArc(lvl, 50, 12, 4, 2);

    addSnowBlock(lvl, 64, 16, 30, 8);
    addPickup(lvl, PickupKind::WREATH_CHECKPOINT, 66, 15);
    addDecor(lvl, DecorKind::COTTAGE, 70, 13);
    addLightsRow(lvl, 69, 12, 7);
    addEnemy(lvl, EnemyKind::BOMB_PRESENT, 73, 15, 68, 77);
    addEnemy(lvl, EnemyKind::FLAME_JET, 82, 15, 82, 82);
    addChimney(lvl, 79, 13, 3);
    addEnemy(lvl, EnemyKind::ELF_GUNNER, 88, 15, 84, 92);

    addSnowBlock(lvl, 97, 14, 24, 10);
    addDecor(lvl, DecorKind::SNOWMAN_PROP, 100, 13);
    addPickup(lvl, PickupKind::MAGNET_BELL, 102, 13);
    addChimney(lvl, 105, 11, 3);
    addEnemy(lvl, EnemyKind::FROST_ZOMBIE, 112, 13, 108, 116);
    addPopSpikes(lvl, 117, 13, 2);
    addEnemy(lvl, EnemyKind::SPOOKY_GHOST, 112, 9, 102, 119);
    addPickup(lvl, PickupKind::COCOA, 119, 13);

    addMovingPlatform(lvl, 124, 14, 132, 11, 4, 48.0f);
    addEnemy(lvl, EnemyKind::FROST_WRAITH, 127, 8, 120, 135);
    addPresent(lvl, 128, 10, 5);

    addSnowBlock(lvl, 136, 13, 20, 11);
    addEnemy(lvl, EnemyKind::TOY_BOT_BLUE, 138, 12, 136, 141);
    addChimney(lvl, 142, 10, 3);
    addEnemy(lvl, EnemyKind::EMBER_WHEEL, 150, 12, 145, 154);
    addEnemy(lvl, EnemyKind::NIGHT_BIRD, 147, 7, 138, 155);

    addSnowBlock(lvl, 159, 16, 26, 8);
    addDecor(lvl, DecorKind::TREE_MAIN_VILLAGE, 163, 12);
    addEnemy(lvl, EnemyKind::AMBUSH_IMP, 165, 15, 161, 168);
    addChimney(lvl, 170, 13, 3);
    addEnemy(lvl, EnemyKind::CRAZY_DOLL, 176, 15, 173, 182);
    addEnemy(lvl, EnemyKind::NAUGHTY_KID, 167, 15, 160, 169);
    addPresentLine(lvl, 162, 14, 3, 2, 1);

    lvl.startX = 2 * TILE_SIZE;
    lvl.startY = 16 * TILE_SIZE;
    lvl.exitX = 180 * TILE_SIZE;
    lvl.exitY = 15 * TILE_SIZE;
    return lvl;
}

LevelDef makeLevel6() {
    LevelDef lvl;
    lvl.id = 5;
    lvl.worldName = "WORLD 2: ALPINE VILLAGE";
    lvl.levelName = "2-3 GLACIER RUN";
    lvl.subtitle = "Slippery ice, frost wraiths & flame vents!";
    lvl.biome = BiomeId::VILLAGE;
    lvl.mode = LevelMode::PLATFORM;
    lvl.bgm = BgmId::ROOFTOPS;
    initEmpty(lvl, 185, 24);

    addSnowBlock(lvl, 0, 17, 22, 7);
    addEnemy(lvl, EnemyKind::FROST_ZOMBIE, 12, 16, 7, 16);
    addEnemy(lvl, EnemyKind::JACK_TOY, 18, 16, 14, 21);
    addDecor(lvl, DecorKind::TREE_SNOW_PINE, 4, 14);
    addIceBlock(lvl, 22, 17, 16, 7, true);
    addPresentLine(lvl, 24, 15, 4, 2, 0);
    addEnemy(lvl, EnemyKind::ELF_GUNNER, 29, 16, 23, 35);
    addEnemy(lvl, EnemyKind::FLAME_JET, 36, 16, 36, 36);

    addMovingPlatform(lvl, 41, 16, 51, 13, 4, 50.0f);
    addEnemy(lvl, EnemyKind::SPOOKY_GHOST, 46, 9, 39, 53);
    addPresent(lvl, 46, 12, 3);

    addIceBlock(lvl, 54, 14, 24, 10, true);
    addChimney(lvl, 58, 11, 3);
    addSnowBridge(lvl, 62, 8, 6);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 63, 9, 63, 63);
    addSpikes(lvl, 64, 13, 2);
    addPopSpikes(lvl, 66, 13, 2);
    addEnemy(lvl, EnemyKind::EMBER_WHEEL, 70, 13, 68, 74);
    addEnemy(lvl, EnemyKind::FROST_WRAITH, 70, 10, 62, 76);
    addSpring(lvl, 75, 13);

    addSnowBlock(lvl, 81, 10, 22, 14);
    addPickup(lvl, PickupKind::WREATH_CHECKPOINT, 83, 9);
    addEnemy(lvl, EnemyKind::NAUGHTY_KID, 85, 9, 82, 88);
    addChimney(lvl, 90, 7, 3);
    addEnemy(lvl, EnemyKind::SPIN_SAW, 92, 6, 84, 100);
    addEnemy(lvl, EnemyKind::CRAZY_DOLL, 97, 9, 93, 101);
    addPickup(lvl, PickupKind::COCOA, 86, 9);

    addMovingPlatform(lvl, 106, 11, 116, 14, 4, 54.0f);
    addEnemy(lvl, EnemyKind::SNOWFLAKE_FLY, 111, 8, 104, 118);
    addIceBlock(lvl, 120, 15, 22, 9, true);
    addEnemy(lvl, EnemyKind::TOY_BOT_BLUE, 123, 14, 120, 125);
    addSpikes(lvl, 126, 14, 2);
    addChimney(lvl, 134, 12, 3);
    addEnemy(lvl, EnemyKind::FROST_ZOMBIE, 130, 14, 128, 133);
    addEnemy(lvl, EnemyKind::SPOOKY_GHOST, 131, 9, 123, 139);
    addPickup(lvl, PickupKind::STAR, 122, 13);

    addSnowBlock(lvl, 145, 16, 40, 8);
    addEnemy(lvl, EnemyKind::AMBUSH_IMP, 148, 15, 145, 151);
    addDecor(lvl, DecorKind::TREE_DARK_PINE, 150, 13);
    addEnemy(lvl, EnemyKind::FLAME_JET, 153, 15, 153, 153);
    addEnemy(lvl, EnemyKind::ELF_GUNNER, 160, 15, 155, 166);
    addEnemy(lvl, EnemyKind::NAUGHTY_KID, 168, 15, 166, 170);
    addChimney(lvl, 171, 13, 3);
    addEnemy(lvl, EnemyKind::CRAZY_DOLL, 176, 15, 174, 182);
    addPresentLine(lvl, 155, 13, 5, 2, 2);

    lvl.startX = 2 * TILE_SIZE;
    lvl.startY = 16 * TILE_SIZE;
    lvl.exitX = 180 * TILE_SIZE;
    lvl.exitY = 15 * TILE_SIZE;
    return lvl;
}

LevelDef makeSleighAlpine() {
    LevelDef lvl;
    lvl.id = 6;
    lvl.worldName = "WORLD 2: ALPINE VILLAGE";
    lvl.levelName = "2-4 ALPINE SLEIGH";
    lvl.subtitle = "Dodge saws, ghosts & arch icicles! [] Shoot";
    lvl.biome = BiomeId::VILLAGE;
    lvl.mode = LevelMode::SLEIGH;
    lvl.bgm = BgmId::VILLAGE;
    lvl.scrollSpeed = 112.0f;
    initEmpty(lvl, 240, 17);
    lvl.sleighLengthPx = 232 * TILE_SIZE;

    addSnowBlock(lvl, 0, 14, 240, 3);
    addSnowBlock(lvl, 68, 12, 16, 2);
    addSnowBlock(lvl, 138, 12, 18, 2);
    addSnowBlock(lvl, 194, 12, 16, 2);

    addSnowBlock(lvl, 34, 2, 10, 2);
    addSnowBlock(lvl, 90, 2, 11, 2);
    addSnowBlock(lvl, 160, 2, 10, 2);

    addEnemy(lvl, EnemyKind::ICICLE_DROP, 36, 4, 36, 36);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 41, 4, 41, 41);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 93, 4, 93, 93);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 98, 4, 98, 98);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 162, 4, 162, 162);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 167, 4, 167, 167);

    addChimney(lvl, 26, 11, 3);
    addChimney(lvl, 50, 11, 3);
    addChimney(lvl, 76, 9, 3);
    addChimney(lvl, 106, 11, 3);
    addChimney(lvl, 148, 9, 3);
    addChimney(lvl, 172, 11, 3);
    addChimney(lvl, 204, 9, 3);
    addChimney(lvl, 220, 11, 3);

    addDecor(lvl, DecorKind::TREE_SNOW_PINE, 18, 12);
    addDecor(lvl, DecorKind::COTTAGE, 56, 11);
    addDecor(lvl, DecorKind::LAMP_POST, 116, 12);
    addDecor(lvl, DecorKind::COTTAGE, 180, 11);
    addDecor(lvl, DecorKind::TREE_MAIN_VILLAGE, 212, 10);

    addSpikes(lvl, 38, 13, 3);
    addSpikes(lvl, 122, 13, 3);
    addSpikes(lvl, 182, 13, 3);
    addSpikes(lvl, 198, 11, 3);

    addEnemy(lvl, EnemyKind::SNOWMAN_THROW, 60, 13, 55, 65);
    addEnemy(lvl, EnemyKind::NAUGHTY_KID, 72, 11, 69, 74);
    addEnemy(lvl, EnemyKind::FLAME_JET, 88, 13, 88, 88);
    addEnemy(lvl, EnemyKind::FLAME_JET, 154, 11, 154, 154);
    addEnemy(lvl, EnemyKind::SPIN_SAW, 110, 6, 104, 118);
    addEnemy(lvl, EnemyKind::SPIN_SAW, 186, 6, 178, 192);
    addEnemy(lvl, EnemyKind::FROST_HOPPER, 132, 13, 127, 136);
    addEnemy(lvl, EnemyKind::ELF_GUNNER, 142, 11, 139, 145);
    addEnemy(lvl, EnemyKind::JACK_TOY, 144, 11, 139, 146);
    addEnemy(lvl, EnemyKind::BOMB_PRESENT, 64, 6, 59, 69);
    addEnemy(lvl, EnemyKind::BOMB_PRESENT, 150, 5, 145, 155);
    addEnemy(lvl, EnemyKind::BOMB_PRESENT, 214, 6, 209, 218);

    int flyXs[] = {22, 30, 46, 56, 70, 82, 95, 104, 116, 130, 144, 158, 170, 178, 192, 208, 218, 226};
    int flyYs[] = {5, 7, 5, 5, 6, 6, 7, 8, 7, 5, 6, 8, 5, 5, 6, 5, 7, 6};
    for (int i = 0; i < 18; ++i) {
        EnemyKind k = (i % 5 == 1) ? EnemyKind::SPOOKY_GHOST :
                      ((i % 3 == 0) ? EnemyKind::FROST_WRAITH : ((i % 2 == 0) ? EnemyKind::NIGHT_BIRD : EnemyKind::SNOWFLAKE_FLY));
        addEnemy(lvl, k, flyXs[i], flyYs[i], flyXs[i] - 5, flyXs[i] + 5);
    }

    for (int x = 16; x < 224; x += 20) {
        int py = (x == 36 || x == 96 || x == 156) ? 7 : 5;
        addPresentLine(lvl, x, py, 3, 2, x);
    }
    addPickup(lvl, PickupKind::STAR, 84, 6);
    addPickup(lvl, PickupKind::MAGNET_BELL, 100, 7);
    addPickup(lvl, PickupKind::COCOA, 126, 7);
    addPickup(lvl, PickupKind::TRIPLE_SHOT, 152, 6);
    addPickup(lvl, PickupKind::STAR, 165, 7);

    lvl.startX = 5 * TILE_SIZE;
    lvl.startY = 6 * TILE_SIZE;
    lvl.exitX = 232 * TILE_SIZE;
    lvl.exitY = 6 * TILE_SIZE;
    return lvl;
}

LevelDef makeBossMech() {
    LevelDef lvl;
    lvl.id = 7;
    lvl.worldName = "WORLD 2: ALPINE VILLAGE";
    lvl.levelName = "2-5 FROSTBOT TITAN";
    lvl.subtitle = "Mid-Boss! Watch the pop-up spikes & Titan laser!";
    lvl.biome = BiomeId::VILLAGE;
    lvl.mode = LevelMode::BOSS;
    lvl.bgm = BgmId::VILLAGE;
    initEmpty(lvl, 30, 17);

    addSnowBlock(lvl, 0, 14, 30, 3);
    addSnowBlock(lvl, 0, 0, 1, 14);
    addSnowBlock(lvl, 29, 0, 1, 14);
    addPopSpikes(lvl, 13, 13, 4);

    addSnowBridge(lvl, 4, 10, 6);
    addSnowBridge(lvl, 20, 10, 6);
    addSnowBridge(lvl, 12, 7, 6);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 6, 11, 6, 6);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 23, 11, 23, 23);
    addEnemy(lvl, EnemyKind::ELF_GUNNER, 6, 9, 4, 9);
    addEnemy(lvl, EnemyKind::CRAZY_DOLL, 23, 9, 20, 25);

    addSpring(lvl, 2, 13);
    addSpring(lvl, 27, 13);

    addDecor(lvl, DecorKind::TREE_SNOW_PINE, 9, 12);
    addDecor(lvl, DecorKind::LAMP_POST, 19, 12);
    addPickup(lvl, PickupKind::TRIPLE_SHOT, 15, 6);

    addEnemy(lvl, EnemyKind::BOSS_MECH, 22, 12, 3, 25);

    lvl.startX = 4 * TILE_SIZE;
    lvl.startY = 13 * TILE_SIZE;
    lvl.exitX = 26 * TILE_SIZE;
    lvl.exitY = 13 * TILE_SIZE;
    return lvl;
}

LevelDef makeLevel7() {
    LevelDef lvl;
    lvl.id = 8;
    lvl.worldName = "WORLD 3: CRYSTAL ICE PALACE";
    lvl.levelName = "3-1 AURORA CAVERNS";
    lvl.subtitle = "Haunted caves, chasing wraiths & crumbling ice!";
    lvl.biome = BiomeId::ICE;
    lvl.mode = LevelMode::PLATFORM;
    lvl.bgm = BgmId::WORKSHOP;
    initEmpty(lvl, 185, 24);

    addIceBlock(lvl, 0, 17, 24, 7, true);
    addDecor(lvl, DecorKind::TREE_FROST_PINE, 4, 15);
    addFenceRow(lvl, DecorKind::FENCE_ICE, 8, 16, 2);
    addPresentLine(lvl, 9, 15, 3, 2, 0);
    addEnemy(lvl, EnemyKind::FROST_ZOMBIE, 11, 16, 7, 15);
    addPopSpikes(lvl, 16, 16, 2);
    addChimney(lvl, 19, 14, 3);

    addCrumble(lvl, 27, 16, 4);
    addPresent(lvl, 28, 14, 2);
    addCrumble(lvl, 34, 15, 4);
    addPresent(lvl, 35, 13, 3);
    addEnemy(lvl, EnemyKind::FROST_WRAITH, 32, 10, 26, 40);

    addIceBlock(lvl, 41, 15, 26, 9, true);
    addEnemy(lvl, EnemyKind::EMBER_WHEEL, 48, 14, 42, 53);
    addEnemy(lvl, EnemyKind::SPOOKY_GHOST, 52, 8, 43, 62);
    addSpikes(lvl, 55, 14, 2);
    addEnemy(lvl, EnemyKind::CRAZY_DOLL, 59, 14, 57, 61);
    addChimney(lvl, 62, 12, 3);

    addIceBlock(lvl, 70, 14, 22, 10, true);
    addPickup(lvl, PickupKind::WREATH_CHECKPOINT, 72, 13);
    addDecor(lvl, DecorKind::TREE_FROST_PINE, 75, 12);
    addEnemy(lvl, EnemyKind::ELF_GUNNER, 76, 13, 73, 79);
    addSpring(lvl, 80, 13);
    addSnowBridge(lvl, 79, 8, 10);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 82, 9, 82, 82);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 86, 9, 86, 86);
    addEnemy(lvl, EnemyKind::NIGHT_BIRD, 84, 5, 76, 92);
    addPresentLine(lvl, 80, 6, 4, 2, 4);
    addPickup(lvl, PickupKind::COCOA, 88, 13);
    addPickup(lvl, PickupKind::TRIPLE_SHOT, 84, 7);

    addMovingPlatform(lvl, 95, 14, 106, 12, 4, 56.0f);
    addEnemy(lvl, EnemyKind::SPOOKY_GHOST, 101, 9, 94, 109);
    addEnemy(lvl, EnemyKind::SPIN_SAW, 100, 12, 95, 106);

    addIceBlock(lvl, 110, 13, 26, 11, true);
    addEnemy(lvl, EnemyKind::AMBUSH_IMP, 112, 12, 110, 114);
    addChimney(lvl, 115, 10, 3);
    addEnemy(lvl, EnemyKind::NAUGHTY_KID, 121, 12, 118, 123);
    addEnemy(lvl, EnemyKind::BOMB_PRESENT, 125, 12, 122, 127);
    addSpikes(lvl, 129, 12, 2);
    addChimney(lvl, 133, 10, 3);

    addCrumble(lvl, 139, 13, 4);
    addEnemy(lvl, EnemyKind::FROST_WRAITH, 143, 9, 137, 151);
    addCrumble(lvl, 146, 15, 4);
    addPickup(lvl, PickupKind::STAR, 147, 13);

    addIceBlock(lvl, 153, 16, 32, 8, true);
    addEnemy(lvl, EnemyKind::SNOWMAN_THROW, 156, 15, 153, 160);
    addDecor(lvl, DecorKind::TREE_FROST_PINE, 158, 14);
    addEnemy(lvl, EnemyKind::FLAME_JET, 161, 15, 161, 161);
    addEnemy(lvl, EnemyKind::FROST_ZOMBIE, 166, 15, 163, 173);
    addChimney(lvl, 175, 13, 3);
    addEnemy(lvl, EnemyKind::CRAZY_DOLL, 180, 15, 177, 183);

    lvl.startX = 2 * TILE_SIZE;
    lvl.startY = 16 * TILE_SIZE;
    lvl.exitX = 180 * TILE_SIZE;
    lvl.exitY = 15 * TILE_SIZE;
    return lvl;
}

LevelDef makeLevel8() {
    LevelDef lvl;
    lvl.id = 9;
    lvl.worldName = "WORLD 3: CRYSTAL ICE PALACE";
    lvl.levelName = "3-2 STARLIGHT SPIRE";
    lvl.subtitle = "Climb past ghosts, crazy dolls & saw traps!";
    lvl.biome = BiomeId::ICE;
    lvl.mode = LevelMode::PLATFORM;
    lvl.bgm = BgmId::VILLAGE;
    initEmpty(lvl, 110, 42);

    addIceBlock(lvl, 0, 38, 36, 4, false);
    addDecor(lvl, DecorKind::TREE_FROST_PINE, 4, 36);
    addEnemy(lvl, EnemyKind::FROST_ZOMBIE, 15, 37, 8, 20);
    addPresentLine(lvl, 10, 36, 3, 2, 0);
    addChimney(lvl, 22, 35, 3);
    addEnemy(lvl, EnemyKind::NAUGHTY_KID, 27, 37, 25, 30);
    addSpring(lvl, 32, 37);

    addIceBlock(lvl, 34, 31, 28, 3, false);
    addEnemy(lvl, EnemyKind::CRAZY_DOLL, 46, 30, 36, 53);
    addPopSpikes(lvl, 54, 30, 2);
    addEnemy(lvl, EnemyKind::SPOOKY_GHOST, 50, 27, 38, 60);
    addPresentLine(lvl, 40, 29, 3, 2, 3);
    addSpring(lvl, 58, 30);

    addIceBlock(lvl, 62, 25, 32, 3, true);
    addPickup(lvl, PickupKind::WREATH_CHECKPOINT, 64, 24);
    addEnemy(lvl, EnemyKind::EMBER_WHEEL, 69, 24, 65, 72);
    addChimney(lvl, 91, 22, 3);
    addEnemy(lvl, EnemyKind::ELF_GUNNER, 80, 24, 73, 87);
    addEnemy(lvl, EnemyKind::SPIN_SAW, 81, 22, 74, 88);
    addSpring(lvl, 89, 24);

    addIceBlock(lvl, 60, 19, 28, 3, false);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 68, 22, 68, 68);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 76, 22, 76, 76);
    addEnemy(lvl, EnemyKind::AMBUSH_IMP, 74, 18, 63, 84);
    addCrumble(lvl, 50, 19, 5);
    addIceBlock(lvl, 24, 19, 23, 3, true);
    addEnemy(lvl, EnemyKind::NAUGHTY_KID, 36, 18, 30, 42);
    addPickup(lvl, PickupKind::COCOA, 44, 18);
    addChimney(lvl, 27, 16, 3);
    addEnemy(lvl, EnemyKind::FROST_WRAITH, 52, 16, 46, 62);
    addSpring(lvl, 25, 18);

    addIceBlock(lvl, 30, 13, 27, 3, false);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 34, 16, 34, 34);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 41, 16, 41, 41);
    addPickup(lvl, PickupKind::WREATH_CHECKPOINT, 32, 12);
    addPresentLine(lvl, 36, 11, 4, 2, 1);
    addEnemy(lvl, EnemyKind::FLAME_JET, 38, 12, 38, 38);
    addEnemy(lvl, EnemyKind::TOY_BOT_BLUE, 46, 12, 40, 55);
    addEnemy(lvl, EnemyKind::SPOOKY_GHOST, 48, 8, 34, 58);
    addMovingPlatform(lvl, 59, 13, 66, 9, 4, 48.0f);

    addIceBlock(lvl, 70, 9, 36, 4, false);
    addDecor(lvl, DecorKind::TREE_FROST_PINE, 76, 7);
    addEnemy(lvl, EnemyKind::FROST_ZOMBIE, 81, 8, 72, 84);
    addChimney(lvl, 86, 6, 3);
    addEnemy(lvl, EnemyKind::JACK_TOY, 97, 8, 93, 102);
    addEnemy(lvl, EnemyKind::ELF_GUNNER, 91, 8, 89, 95);
    addEnemy(lvl, EnemyKind::SPIN_SAW, 92, 5, 84, 100);
    addPickup(lvl, PickupKind::STAR, 80, 7);
    addPresentLine(lvl, 90, 7, 3, 2, 4);

    lvl.startX = 3 * TILE_SIZE;
    lvl.startY = 37 * TILE_SIZE;
    lvl.exitX = 100 * TILE_SIZE;
    lvl.exitY = 8 * TILE_SIZE;
    return lvl;
}

LevelDef makeSleighCrystal() {
    LevelDef lvl;
    lvl.id = 10;
    lvl.worldName = "WORLD 3: CRYSTAL ICE PALACE";
    lvl.levelName = "3-3 CRYSTAL SLEIGH";
    lvl.subtitle = "Slalom past glacier saws, wraiths & icicles!";
    lvl.biome = BiomeId::ICE;
    lvl.mode = LevelMode::SLEIGH;
    lvl.bgm = BgmId::ROOFTOPS;
    lvl.scrollSpeed = 132.0f;
    initEmpty(lvl, 260, 17);
    lvl.sleighLengthPx = 252 * TILE_SIZE;

    addIceBlock(lvl, 0, 14, 260, 3, true);
    addDecor(lvl, DecorKind::TREE_FROST_PINE, 14, 12);
    addFenceRow(lvl, DecorKind::FENCE_ICE, 18, 13, 3);

    addIceBlock(lvl, 24, 0, 14, 5, false);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 28, 5, 28, 28);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 35, 5, 35, 35);
    addChimney(lvl, 42, 11, 3);

    addIceBlock(lvl, 52, 9, 9, 5, false);
    addSpikes(lvl, 54, 8, 5);
    addChimney(lvl, 66, 11, 3);

    addIceBlock(lvl, 76, 0, 16, 6, false);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 80, 6, 80, 80);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 88, 6, 88, 88);
    addSpikes(lvl, 82, 13, 4);
    addChimney(lvl, 96, 11, 3);

    addIceBlock(lvl, 106, 10, 12, 4, false);
    addEnemy(lvl, EnemyKind::ELF_GUNNER, 111, 9, 107, 116);
    addChimney(lvl, 124, 11, 3);

    addIceBlock(lvl, 132, 0, 16, 6, false);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 136, 6, 136, 136);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 144, 6, 144, 144);
    addPickup(lvl, PickupKind::STAR, 140, 9);
    addPickup(lvl, PickupKind::MAGNET_BELL, 118, 6);
    addChimney(lvl, 154, 11, 3);

    addIceBlock(lvl, 164, 8, 10, 6, false);
    addSpikes(lvl, 166, 7, 6);
    addPickup(lvl, PickupKind::COCOA, 168, 4);
    addChimney(lvl, 180, 11, 3);

    addIceBlock(lvl, 190, 0, 18, 6, false);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 195, 6, 195, 195);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 203, 6, 203, 203);
    addSpikes(lvl, 194, 13, 5);
    addChimney(lvl, 214, 11, 3);

    addIceBlock(lvl, 224, 9, 10, 5, false);
    addEnemy(lvl, EnemyKind::SNOWMAN_THROW, 229, 8, 225, 232);
    addPickup(lvl, PickupKind::STAR, 229, 5);
    addChimney(lvl, 240, 11, 3);

    addEnemy(lvl, EnemyKind::SNOWMAN_THROW, 63, 13, 61, 65);
    addEnemy(lvl, EnemyKind::FLAME_JET, 102, 13, 102, 102);
    addEnemy(lvl, EnemyKind::FLAME_JET, 186, 13, 186, 186);
    addEnemy(lvl, EnemyKind::SPIN_SAW, 72, 7, 67, 75);
    addEnemy(lvl, EnemyKind::SPIN_SAW, 150, 7, 149, 158);
    addEnemy(lvl, EnemyKind::SPIN_SAW, 218, 6, 211, 223);
    addEnemy(lvl, EnemyKind::NAUGHTY_KID, 159, 13, 157, 162);
    addEnemy(lvl, EnemyKind::FROST_HOPPER, 210, 13, 208, 212);
    addEnemy(lvl, EnemyKind::BOMB_PRESENT, 84, 9, 80, 88);
    addEnemy(lvl, EnemyKind::BOMB_PRESENT, 200, 9, 195, 205);
    addEnemy(lvl, EnemyKind::BOMB_PRESENT, 128, 6, 123, 131);

    int flyXs[] = {20, 32, 46, 56, 70, 86, 102, 120, 138, 150, 168, 176, 199, 220, 234, 246};
    int flyYs[] = {6, 9, 5, 4, 5, 9, 6, 5, 9, 7, 4, 5, 9, 7, 5, 5};
    for (int i = 0; i < 16; ++i) {
        EnemyKind k = (i % 4 == 0) ? EnemyKind::FROST_WRAITH :
                      ((i % 4 == 2) ? EnemyKind::SPOOKY_GHOST :
                      ((i % 2 == 1) ? EnemyKind::NIGHT_BIRD : EnemyKind::SNOWFLAKE_FLY));
        addEnemy(lvl, k, flyXs[i], flyYs[i], flyXs[i] - 4, flyXs[i] + 4);
    }

    int px[] = {16, 30, 54, 82, 110, 138, 166, 198, 228};
    int py[] = {6, 8, 5, 9, 5, 9, 4, 9, 5};
    for (int i = 0; i < 9; ++i) {
        addPresentLine(lvl, px[i], py[i], 3, 2, i);
    }

    lvl.startX = 5 * TILE_SIZE;
    lvl.startY = 6 * TILE_SIZE;
    lvl.exitX = 252 * TILE_SIZE;
    lvl.exitY = 6 * TILE_SIZE;
    return lvl;
}

LevelDef makeBossSkyWyvern() {
    LevelDef lvl;
    lvl.id = 11;
    lvl.worldName = "WORLD 3: CRYSTAL ICE PALACE";
    lvl.levelName = "3-4 BLIZZARD WYVERN";
    lvl.subtitle = "Aerial Boss! Watch out for saws & sky ghosts!";
    lvl.biome = BiomeId::ICE;
    lvl.mode = LevelMode::SLEIGH;
    lvl.bgm = BgmId::WORKSHOP;
    lvl.scrollSpeed = 116.0f;
    initEmpty(lvl, 30, 17);
    lvl.sleighLengthPx = 480;

    addIceBlock(lvl, 0, 15, 30, 2, true);
    addPickup(lvl, PickupKind::TRIPLE_SHOT, 12, 6);
    addEnemy(lvl, EnemyKind::FROST_WRAITH, 18, 4, 13, 24);
    addEnemy(lvl, EnemyKind::SPOOKY_GHOST, 19, 10, 14, 25);
    addEnemy(lvl, EnemyKind::SPIN_SAW, 15, 8, 9, 22);
    addEnemy(lvl, EnemyKind::BOSS_SKY_WYVERN, 23, 6, 18, 26);

    lvl.startX = 3 * TILE_SIZE;
    lvl.startY = 6 * TILE_SIZE;
    lvl.exitX = 28 * TILE_SIZE;
    lvl.exitY = 6 * TILE_SIZE;
    return lvl;
}

LevelDef makeLevel9() {
    LevelDef lvl;
    lvl.id = 12;
    lvl.worldName = "WORLD 4: NORTH POLE WORKSHOP";
    lvl.levelName = "4-1 TOY WORKSHOP";
    lvl.subtitle = "Manic dolls, gunners, flame jets & conveyors!";
    lvl.biome = BiomeId::WORKSHOP;
    lvl.mode = LevelMode::PLATFORM;
    lvl.bgm = BgmId::WORKSHOP;
    initEmpty(lvl, 195, 24);

    addWorkshopBlock(lvl, 0, 17, 28, 7, VIS_FACTORY_STONE, VIS_FACTORY_METAL);
    addDecor(lvl, DecorKind::CHAINLINK, 4, 15);
    addDecor(lvl, DecorKind::CHAINLINK, 10, 15);
    addConveyor(lvl, 12, 17, 8, true);
    addPresentLine(lvl, 13, 15, 4, 2, 0);
    addEnemy(lvl, EnemyKind::CRAZY_DOLL, 9, 16, 6, 13);
    addEnemy(lvl, EnemyKind::ELF_GUNNER, 18, 16, 13, 22);
    addChimney(lvl, 24, 14, 3);

    addWorkshopBlock(lvl, 31, 16, 26, 8, VIS_FACTORY_CRATE, VIS_FACTORY_RIVET);
    addEnemy(lvl, EnemyKind::NAUGHTY_KID, 42, 15, 32, 46);
    addEnemy(lvl, EnemyKind::JACK_TOY, 37, 15, 33, 45);
    addEnemy(lvl, EnemyKind::FLAME_JET, 48, 15, 48, 48);
    addEnemy(lvl, EnemyKind::TOY_BOT_RED, 51, 15, 49, 53);
    addGirderBridge(lvl, 36, 11, 10);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 39, 12, 39, 39);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 43, 12, 43, 43);
    addEnemy(lvl, EnemyKind::SPOOKY_GHOST, 44, 7, 34, 54);
    addPresentLine(lvl, 38, 9, 3, 2, 2);
    addSpring(lvl, 54, 15);

    addWorkshopBlock(lvl, 60, 12, 20, 12, VIS_FACTORY_GREEN, VIS_FACTORY_BLUE);
    addChimney(lvl, 65, 9, 3);
    addEnemy(lvl, EnemyKind::EMBER_WHEEL, 71, 11, 68, 77);
    addPickup(lvl, PickupKind::STAR, 74, 10);
    addPickup(lvl, PickupKind::TRIPLE_SHOT, 68, 11);
    addEnemy(lvl, EnemyKind::SPIN_SAW, 72, 8, 63, 79);

    addWorkshopBlock(lvl, 83, 16, 30, 8, VIS_FACTORY_STONE, VIS_FACTORY_METAL);
    addPickup(lvl, PickupKind::WREATH_CHECKPOINT, 85, 15);
    addEnemy(lvl, EnemyKind::FROST_ZOMBIE, 87, 15, 84, 92);
    addConveyor(lvl, 90, 16, 10, false);
    addSpikes(lvl, 94, 15, 2);
    addPopSpikes(lvl, 97, 15, 2);
    addEnemy(lvl, EnemyKind::FROST_WRAITH, 98, 10, 88, 108);
    addEnemy(lvl, EnemyKind::BOMB_PRESENT, 102, 15, 99, 106);
    addEnemy(lvl, EnemyKind::SNOWMAN_THROW, 104, 15, 101, 107);
    addChimney(lvl, 109, 13, 3);
    addPickup(lvl, PickupKind::COCOA, 88, 15);

    addMovingPlatform(lvl, 116, 15, 128, 12, 4, 58.0f);
    addEnemy(lvl, EnemyKind::SPOOKY_GHOST, 121, 9, 115, 130);
    addEnemy(lvl, EnemyKind::SPIN_SAW, 124, 12, 116, 129);
    addPresent(lvl, 122, 11, 5);

    addWorkshopBlock(lvl, 132, 14, 28, 10, VIS_FACTORY_CRATE, VIS_FACTORY_RIVET);
    addConveyor(lvl, 136, 14, 8, true);
    addGirderBridge(lvl, 138, 9, 8);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 141, 10, 141, 141);
    addChimney(lvl, 148, 11, 3);
    addEnemy(lvl, EnemyKind::ELF_GUNNER, 142, 13, 134, 146);
    addEnemy(lvl, EnemyKind::JACK_TOY, 138, 13, 134, 145);
    addEnemy(lvl, EnemyKind::FLAME_JET, 152, 13, 152, 152);
    addEnemy(lvl, EnemyKind::AMBUSH_IMP, 154, 13, 153, 155);
    addSpring(lvl, 156, 13);

    addWorkshopBlock(lvl, 163, 15, 32, 9, VIS_FACTORY_STONE, VIS_FACTORY_METAL);
    addDecor(lvl, DecorKind::TREE_MAIN_VILLAGE, 167, 11);
    addEnemy(lvl, EnemyKind::CRAZY_DOLL, 169, 14, 164, 175);
    addLightsRow(lvl, 165, 10, 10);
    addChimney(lvl, 177, 12, 3);
    addEnemy(lvl, EnemyKind::FROST_ZOMBIE, 183, 14, 180, 187);
    addPresentLine(lvl, 171, 13, 3, 2, 4);

    lvl.startX = 2 * TILE_SIZE;
    lvl.startY = 16 * TILE_SIZE;
    lvl.exitX = 189 * TILE_SIZE;
    lvl.exitY = 14 * TILE_SIZE;
    return lvl;
}

LevelDef makeSleighFactory() {
    LevelDef lvl;
    lvl.id = 13;
    lvl.worldName = "WORLD 4: NORTH POLE WORKSHOP";
    lvl.levelName = "4-2 FACTORY SLEIGH";
    lvl.subtitle = "Weave saws, flame jets & gunners across lanes!";
    lvl.biome = BiomeId::WORKSHOP;
    lvl.mode = LevelMode::SLEIGH;
    lvl.bgm = BgmId::WORKSHOP;
    lvl.scrollSpeed = 148.0f;
    initEmpty(lvl, 270, 17);
    lvl.sleighLengthPx = 262 * TILE_SIZE;

    addWorkshopBlock(lvl, 0, 14, 270, 3, VIS_FACTORY_STONE, VIS_FACTORY_METAL);
    addDecor(lvl, DecorKind::CHAINLINK, 14, 12);
    addLightsRow(lvl, 16, 10, 8);

    addWorkshopBlock(lvl, 32, 0, 12, 5, VIS_FACTORY_RIVET, VIS_FACTORY_METAL);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 35, 5, 35, 35);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 41, 5, 41, 41);
    addFireHazard(lvl, 32, 13, 6);

    addWorkshopBlock(lvl, 60, 7, 12, 1, VIS_FACTORY_GIRDER_M, VIS_FACTORY_GIRDER_M);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 63, 8, 63, 63);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 69, 8, 69, 69);
    addFireHazard(lvl, 76, 13, 6);

    addWorkshopBlock(lvl, 94, 9, 10, 5, VIS_FACTORY_CRATE, VIS_FACTORY_RIVET);
    addSpikes(lvl, 96, 8, 6);

    addWorkshopBlock(lvl, 120, 0, 12, 5, VIS_FACTORY_RIVET, VIS_FACTORY_METAL);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 123, 5, 123, 123);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 129, 5, 129, 129);
    addFireHazard(lvl, 120, 13, 6);

    addWorkshopBlock(lvl, 144, 7, 10, 1, VIS_FACTORY_GIRDER_M, VIS_FACTORY_GIRDER_M);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 148, 8, 148, 148);
    addPickup(lvl, PickupKind::STAR, 149, 4);
    addPickup(lvl, PickupKind::TRIPLE_SHOT, 102, 5);
    addPickup(lvl, PickupKind::MAGNET_BELL, 180, 6);

    addWorkshopBlock(lvl, 168, 9, 10, 5, VIS_FACTORY_CRATE, VIS_FACTORY_RIVET);
    addEnemy(lvl, EnemyKind::ELF_GUNNER, 173, 8, 169, 176);
    addFireHazard(lvl, 162, 13, 4);

    addWorkshopBlock(lvl, 190, 0, 10, 6, VIS_FACTORY_RIVET, VIS_FACTORY_METAL);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 193, 6, 193, 193);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 198, 6, 198, 198);
    addPickup(lvl, PickupKind::COCOA, 195, 9);

    addWorkshopBlock(lvl, 214, 7, 10, 1, VIS_FACTORY_GIRDER_M, VIS_FACTORY_GIRDER_M);
    addFireHazard(lvl, 212, 13, 6);
    addWorkshopBlock(lvl, 226, 11, 8, 3, VIS_FACTORY_STONE, VIS_FACTORY_METAL);
    addEnemy(lvl, EnemyKind::SNOWMAN_THROW, 229, 10, 227, 232);
    addPickup(lvl, PickupKind::STAR, 246, 5);

    int chimXs[] = {24, 52, 86, 112, 138, 158, 184, 204, 238};
    for (int cx : chimXs) {
        addChimney(lvl, cx, 11, 3);
    }

    addEnemy(lvl, EnemyKind::TOY_BOT_RED, 57, 13, 55, 59);
    addEnemy(lvl, EnemyKind::NAUGHTY_KID, 107, 13, 105, 110);
    addEnemy(lvl, EnemyKind::ELF_GUNNER, 153, 13, 150, 156);
    addEnemy(lvl, EnemyKind::FLAME_JET, 45, 13, 45, 45);
    addEnemy(lvl, EnemyKind::FLAME_JET, 135, 13, 135, 135);
    addEnemy(lvl, EnemyKind::FLAME_JET, 222, 13, 222, 222);
    addEnemy(lvl, EnemyKind::SPIN_SAW, 88, 5, 83, 93);
    addEnemy(lvl, EnemyKind::SPIN_SAW, 158, 6, 154, 165);
    addEnemy(lvl, EnemyKind::SPIN_SAW, 244, 7, 238, 250);
    addEnemy(lvl, EnemyKind::BOMB_PRESENT, 70, 4, 65, 74);
    addEnemy(lvl, EnemyKind::BOMB_PRESENT, 176, 5, 171, 181);
    addEnemy(lvl, EnemyKind::BOMB_PRESENT, 210, 9, 206, 213);

    int flyXs[] = {20, 29, 38, 48, 56, 66, 82, 99, 108, 126, 134, 148, 164, 182, 195, 208, 220, 250};
    int flyYs[] = {6, 7, 9, 5, 5, 4, 6, 4, 5, 9, 7, 10, 5, 6, 9, 5, 4, 6};
    for (int i = 0; i < 18; ++i) {
        EnemyKind k = (i % 4 == 0) ? EnemyKind::SPOOKY_GHOST :
                      ((i % 4 == 1) ? EnemyKind::FROST_WRAITH :
                      ((i % 4 == 2) ? EnemyKind::NIGHT_BIRD : EnemyKind::SNOWFLAKE_FLY));
        addEnemy(lvl, k, flyXs[i], flyYs[i], flyXs[i] - 4, flyXs[i] + 4);
    }

    int px[] = {16, 35, 62, 95, 123, 145, 170, 192, 215, 242};
    int py[] = {6, 8, 4, 5, 8, 10, 4, 9, 4, 6};
    for (int i = 0; i < 10; ++i) {
        addPresentLine(lvl, px[i], py[i], 3, 2, i);
    }

    lvl.startX = 5 * TILE_SIZE;
    lvl.startY = 6 * TILE_SIZE;
    lvl.exitX = 262 * TILE_SIZE;
    lvl.exitY = 6 * TILE_SIZE;
    return lvl;
}

LevelDef makeSleighBlizzard() {
    LevelDef lvl;
    lvl.id = 14;
    lvl.worldName = "WORLD 4: NORTH POLE WORKSHOP";
    lvl.levelName = "4-3 BLIZZARD SLEIGH";
    lvl.subtitle = "Strong wind gusts! Saws, wraiths & bomb mines!";
    lvl.biome = BiomeId::ICE;
    lvl.mode = LevelMode::SLEIGH;
    lvl.bgm = BgmId::WORKSHOP;
    lvl.scrollSpeed = 166.0f;
    initEmpty(lvl, 285, 17);
    lvl.sleighLengthPx = 276 * TILE_SIZE;

    addIceBlock(lvl, 0, 14, 285, 3, true);
    addDecor(lvl, DecorKind::TREE_FROST_PINE, 14, 12);

    addIceBlock(lvl, 28, 0, 12, 6, false);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 31, 6, 31, 31);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 37, 6, 37, 37);
    addSpikes(lvl, 32, 13, 5);

    addIceBlock(lvl, 54, 8, 10, 6, false);
    addSpikes(lvl, 56, 7, 6);

    addIceBlock(lvl, 80, 0, 14, 6, false);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 84, 6, 84, 84);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 90, 6, 90, 90);
    addFireHazard(lvl, 82, 13, 6);

    addIceBlock(lvl, 110, 10, 12, 4, false);
    addEnemy(lvl, EnemyKind::ELF_GUNNER, 116, 9, 111, 120);
    addPickup(lvl, PickupKind::COCOA, 116, 5);

    addIceBlock(lvl, 136, 7, 14, 1, false);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 140, 8, 140, 140);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 147, 8, 147, 147);
    addPickup(lvl, PickupKind::STAR, 143, 4);
    addPickup(lvl, PickupKind::TRIPLE_SHOT, 62, 5);
    addPickup(lvl, PickupKind::MAGNET_BELL, 178, 8);

    addIceBlock(lvl, 166, 0, 12, 6, false);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 170, 6, 170, 170);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 175, 6, 175, 175);
    addSpikes(lvl, 168, 13, 6);

    addIceBlock(lvl, 194, 8, 12, 6, false);
    addEnemy(lvl, EnemyKind::SNOWMAN_THROW, 200, 7, 195, 204);
    addPickup(lvl, PickupKind::COCOA, 200, 4);

    addIceBlock(lvl, 220, 0, 12, 6, false);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 224, 6, 224, 224);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 230, 6, 230, 230);
    addPickup(lvl, PickupKind::STAR, 227, 9);
    addFireHazard(lvl, 222, 13, 6);

    addIceBlock(lvl, 246, 9, 10, 5, false);
    addEnemy(lvl, EnemyKind::ELF_GUNNER, 250, 8, 247, 253);

    int chimXs[] = {22, 46, 74, 102, 130, 158, 186, 214, 240, 262};
    for (int cx : chimXs) {
        addChimney(lvl, cx, 11, 3);
    }

    addEnemy(lvl, EnemyKind::FROST_HOPPER, 70, 13, 66, 72);
    addEnemy(lvl, EnemyKind::NAUGHTY_KID, 107, 13, 105, 109);
    addEnemy(lvl, EnemyKind::TOY_BOT_BLUE, 162, 13, 161, 165);
    addEnemy(lvl, EnemyKind::FLAME_JET, 42, 13, 42, 42);
    addEnemy(lvl, EnemyKind::FLAME_JET, 133, 13, 133, 133);
    addEnemy(lvl, EnemyKind::FLAME_JET, 210, 13, 210, 210);
    addEnemy(lvl, EnemyKind::SPIN_SAW, 50, 5, 44, 53);
    addEnemy(lvl, EnemyKind::SPIN_SAW, 154, 6, 151, 163);
    addEnemy(lvl, EnemyKind::SPIN_SAW, 242, 6, 235, 245);
    addEnemy(lvl, EnemyKind::BOMB_PRESENT, 38, 9, 34, 42);
    addEnemy(lvl, EnemyKind::BOMB_PRESENT, 145, 4, 140, 150);
    addEnemy(lvl, EnemyKind::BOMB_PRESENT, 226, 9, 222, 230);
    addEnemy(lvl, EnemyKind::BOMB_PRESENT, 190, 6, 184, 193);

    int flyXs[] = {19, 25, 34, 42, 59, 68, 78, 87, 98, 116, 125, 143, 154, 172, 182, 190, 210, 227, 236, 258};
    int flyYs[] = {6, 7, 9, 6, 4, 5, 8, 9, 5, 4, 6, 10, 5, 9, 6, 4, 6, 9, 5, 5};
    for (int i = 0; i < 20; ++i) {
        EnemyKind k = (i % 4 == 0) ? EnemyKind::FROST_WRAITH :
                      ((i % 4 == 1) ? EnemyKind::SPOOKY_GHOST :
                      ((i % 4 == 2) ? EnemyKind::SNOWFLAKE_FLY : EnemyKind::NIGHT_BIRD));
        addEnemy(lvl, k, flyXs[i], flyYs[i], flyXs[i] - 4, flyXs[i] + 4);
    }

    int px[] = {16, 32, 56, 84, 112, 139, 169, 197, 223, 248};
    int py[] = {6, 9, 4, 9, 5, 10, 9, 4, 9, 5};
    for (int i = 0; i < 10; ++i) {
        addPresentLine(lvl, px[i], py[i], 3, 2, i);
    }

    lvl.startX = 5 * TILE_SIZE;
    lvl.startY = 6 * TILE_SIZE;
    lvl.exitX = 276 * TILE_SIZE;
    lvl.exitY = 6 * TILE_SIZE;
    return lvl;
}

LevelDef makeLevel10() {
    LevelDef lvl;
    lvl.id = 15;
    lvl.worldName = "WORLD 4: NORTH POLE WORKSHOP";
    lvl.levelName = "4-4 FROST SHOWDOWN";
    lvl.subtitle = "Battle Emperor Blizzard amidst traps & minions!";
    lvl.biome = BiomeId::WORKSHOP;
    lvl.mode = LevelMode::BOSS;
    lvl.bgm = BgmId::WORKSHOP;
    initEmpty(lvl, 30, 17);

    addWorkshopBlock(lvl, 0, 14, 30, 3, VIS_FACTORY_STONE, VIS_FACTORY_METAL);
    addWorkshopBlock(lvl, 0, 0, 1, 14, VIS_FACTORY_RIVET, VIS_FACTORY_RIVET);
    addWorkshopBlock(lvl, 29, 0, 1, 14, VIS_FACTORY_RIVET, VIS_FACTORY_RIVET);
    addPopSpikes(lvl, 12, 13, 6);

    addGirderBridge(lvl, 3, 10, 6);
    addGirderBridge(lvl, 21, 10, 6);
    addGirderBridge(lvl, 12, 7, 6);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 6, 11, 6, 6);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 23, 11, 23, 23);
    addEnemy(lvl, EnemyKind::ELF_GUNNER, 6, 9, 3, 8);
    addEnemy(lvl, EnemyKind::CRAZY_DOLL, 23, 9, 21, 26);
    addEnemy(lvl, EnemyKind::SPOOKY_GHOST, 15, 4, 8, 22);

    addSpring(lvl, 2, 13);
    addSpring(lvl, 27, 13);

    addDecor(lvl, DecorKind::TREE_XMAS_SMALL, 9, 13);
    addDecor(lvl, DecorKind::TREE_XMAS_SMALL, 20, 13);
    addLightsRow(lvl, 4, 9, 4);
    addLightsRow(lvl, 22, 9, 4);

    addEnemy(lvl, EnemyKind::BOSS_BLIZZARD, 15, 5, 4, 25);

    lvl.startX = 4 * TILE_SIZE;
    lvl.startY = 13 * TILE_SIZE;
    lvl.exitX = 26 * TILE_SIZE;
    lvl.exitY = 13 * TILE_SIZE;
    return lvl;
}

LevelDef makeLevel11() {
    LevelDef lvl;
    lvl.id = 16;
    lvl.worldName = "WORLD 5: STARLIGHT MINES";
    lvl.levelName = "5-1 STARLIT MINES";
    lvl.subtitle = "Ghosts, zombies, saws & pop-up spike shafts!";
    lvl.biome = BiomeId::CITADEL;
    lvl.mode = LevelMode::PLATFORM;
    lvl.bgm = BgmId::WORKSHOP;
    initEmpty(lvl, 205, 24);

    addCitadelBlock(lvl, 0, 17, 28, 7, false);
    addDecor(lvl, DecorKind::CHAINLINK, 4, 15);
    addEnemy(lvl, EnemyKind::FROST_ZOMBIE, 10, 16, 6, 14);
    addPopSpikes(lvl, 15, 16, 2);
    addEnemy(lvl, EnemyKind::EMBER_WHEEL, 20, 16, 17, 23);
    addChimney(lvl, 24, 14, 3);
    addPresentLine(lvl, 8, 15, 3, 2, 0);

    addCrumble(lvl, 31, 16, 4);
    addCrumble(lvl, 38, 15, 4);
    addEnemy(lvl, EnemyKind::SPOOKY_GHOST, 35, 10, 29, 43);
    addEnemy(lvl, EnemyKind::SPIN_SAW, 36, 13, 30, 42);
    addPresent(lvl, 39, 13, 2);

    addCitadelBlock(lvl, 45, 15, 28, 9, true);
    addEnemy(lvl, EnemyKind::AMBUSH_IMP, 49, 14, 46, 53);
    addConveyor(lvl, 54, 15, 8, false);
    addEnemy(lvl, EnemyKind::NAUGHTY_KID, 58, 14, 54, 62);
    addPopSpikes(lvl, 63, 14, 2);
    addEnemy(lvl, EnemyKind::FLAME_JET, 66, 14, 66, 66);
    addEnemy(lvl, EnemyKind::FLAME_JET, 69, 14, 69, 69);
    addEnemy(lvl, EnemyKind::FROST_WRAITH, 58, 9, 48, 68);
    addChimney(lvl, 70, 12, 3);

    addCitadelBlock(lvl, 76, 14, 26, 10, false);
    addPickup(lvl, PickupKind::WREATH_CHECKPOINT, 78, 13);
    addEnemy(lvl, EnemyKind::ELF_GUNNER, 82, 13, 79, 86);
    addSpring(lvl, 87, 13);
    addCitadelBridge(lvl, 84, 8, 12);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 87, 9, 87, 87);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 92, 9, 92, 92);
    addEnemy(lvl, EnemyKind::CRAZY_DOLL, 90, 7, 85, 95);
    addPresentLine(lvl, 86, 6, 4, 2, 3);
    addPickup(lvl, PickupKind::TRIPLE_SHOT, 94, 7);
    addPickup(lvl, PickupKind::COCOA, 96, 13);
    addEnemy(lvl, EnemyKind::BOMB_PRESENT, 92, 13, 89, 95);

    addMovingPlatform(lvl, 105, 14, 117, 11, 4, 60.0f);
    addEnemy(lvl, EnemyKind::SPOOKY_GHOST, 110, 9, 104, 119);
    addEnemy(lvl, EnemyKind::NIGHT_BIRD, 114, 7, 105, 119);

    addCitadelBlock(lvl, 120, 12, 32, 12, true);
    addEnemy(lvl, EnemyKind::FROST_ZOMBIE, 123, 11, 120, 127);
    addPopSpikes(lvl, 128, 11, 2);
    addEnemy(lvl, EnemyKind::SPIN_SAW, 134, 9, 128, 142);
    addEnemy(lvl, EnemyKind::CRAZY_DOLL, 136, 11, 131, 141);
    addSpikes(lvl, 143, 11, 2);
    addChimney(lvl, 147, 9, 3);
    addPickup(lvl, PickupKind::STAR, 135, 10);

    addCrumble(lvl, 155, 13, 4);
    addCrumble(lvl, 162, 14, 4);
    addEnemy(lvl, EnemyKind::FROST_WRAITH, 159, 9, 153, 167);
    addEnemy(lvl, EnemyKind::SPOOKY_GHOST, 163, 7, 155, 169);

    addCitadelBlock(lvl, 169, 15, 36, 9, false);
    addEnemy(lvl, EnemyKind::ELF_GUNNER, 173, 14, 170, 177);
    addEnemy(lvl, EnemyKind::FLAME_JET, 178, 14, 178, 178);
    addEnemy(lvl, EnemyKind::NAUGHTY_KID, 182, 14, 179, 186);
    addEnemy(lvl, EnemyKind::JACK_TOY, 190, 14, 187, 194);
    addEnemy(lvl, EnemyKind::EMBER_WHEEL, 196, 14, 194, 199);
    addPresentLine(lvl, 175, 12, 5, 2, 1);

    lvl.startX = 2 * TILE_SIZE;
    lvl.startY = 16 * TILE_SIZE;
    lvl.exitX = 200 * TILE_SIZE;
    lvl.exitY = 14 * TILE_SIZE;
    return lvl;
}

LevelDef makeLevel12() {
    LevelDef lvl;
    lvl.id = 17;
    lvl.worldName = "WORLD 5: STARLIGHT MINES";
    lvl.levelName = "5-2 CLOCKWORK GAUNTLET";
    lvl.subtitle = "Alternating flame jets, crazy dolls & saw tracks!";
    lvl.biome = BiomeId::WORKSHOP;
    lvl.mode = LevelMode::PLATFORM;
    lvl.bgm = BgmId::WORKSHOP;
    initEmpty(lvl, 210, 24);

    addWorkshopBlock(lvl, 0, 17, 30, 7, VIS_FACTORY_STONE, VIS_FACTORY_METAL);
    addConveyor(lvl, 8, 17, 10, true);
    addEnemy(lvl, EnemyKind::CRAZY_DOLL, 11, 16, 6, 16);
    addEnemy(lvl, EnemyKind::FLAME_JET, 19, 16, 19, 19);
    addEnemy(lvl, EnemyKind::FLAME_JET, 22, 16, 22, 22);
    addChimney(lvl, 25, 14, 3);
    addPresentLine(lvl, 10, 15, 4, 2, 0);

    addWorkshopBlock(lvl, 33, 15, 28, 9, VIS_FACTORY_CRATE, VIS_FACTORY_RIVET);
    addEnemy(lvl, EnemyKind::ELF_GUNNER, 36, 14, 33, 41);
    addEnemy(lvl, EnemyKind::SPIN_SAW, 44, 12, 38, 52);
    addGirderBridge(lvl, 39, 10, 12);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 42, 11, 42, 42);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 48, 11, 48, 48);
    addEnemy(lvl, EnemyKind::NAUGHTY_KID, 45, 9, 40, 50);
    addEnemy(lvl, EnemyKind::SPOOKY_GHOST, 54, 7, 42, 59);
    addSpring(lvl, 58, 14);
    addPresentLine(lvl, 41, 8, 4, 2, 2);

    addFireHazard(lvl, 62, 21, 16);
    addCrumble(lvl, 63, 14, 4);
    addCrumble(lvl, 70, 13, 4);
    addEnemy(lvl, EnemyKind::FROST_WRAITH, 68, 9, 61, 77);
    addPickup(lvl, PickupKind::MAGNET_BELL, 71, 11);

    addWorkshopBlock(lvl, 78, 15, 32, 9, VIS_FACTORY_STONE, VIS_FACTORY_METAL);
    addPickup(lvl, PickupKind::WREATH_CHECKPOINT, 80, 14);
    addEnemy(lvl, EnemyKind::EMBER_WHEEL, 86, 14, 82, 90);
    addPopSpikes(lvl, 91, 14, 3);
    addEnemy(lvl, EnemyKind::FROST_ZOMBIE, 97, 14, 94, 102);
    addEnemy(lvl, EnemyKind::BOMB_PRESENT, 104, 14, 101, 106);
    addChimney(lvl, 107, 12, 3);
    addPickup(lvl, PickupKind::COCOA, 83, 14);

    addMovingPlatform(lvl, 113, 14, 127, 11, 4, 62.0f);
    addEnemy(lvl, EnemyKind::SPOOKY_GHOST, 118, 9, 112, 128);
    addEnemy(lvl, EnemyKind::SPIN_SAW, 121, 11, 113, 126);

    addWorkshopBlock(lvl, 130, 13, 34, 11, VIS_FACTORY_GREEN, VIS_FACTORY_BLUE);
    addConveyor(lvl, 135, 13, 10, false);
    addEnemy(lvl, EnemyKind::FLAME_JET, 136, 12, 136, 136);
    addEnemy(lvl, EnemyKind::FLAME_JET, 140, 12, 140, 140);
    addEnemy(lvl, EnemyKind::FLAME_JET, 144, 12, 144, 144);
    addGirderBridge(lvl, 136, 8, 10);
    addEnemy(lvl, EnemyKind::CRAZY_DOLL, 141, 7, 137, 145);
    addEnemy(lvl, EnemyKind::ELF_GUNNER, 151, 12, 146, 156);
    addChimney(lvl, 158, 10, 3);
    addPickup(lvl, PickupKind::STAR, 141, 5);

    addWorkshopBlock(lvl, 167, 15, 43, 9, VIS_FACTORY_CRATE, VIS_FACTORY_RIVET);
    addEnemy(lvl, EnemyKind::AMBUSH_IMP, 171, 14, 168, 175);
    addPopSpikes(lvl, 176, 14, 2);
    addEnemy(lvl, EnemyKind::CRAZY_DOLL, 182, 14, 179, 188);
    addEnemy(lvl, EnemyKind::JACK_TOY, 191, 14, 189, 195);
    addEnemy(lvl, EnemyKind::FROST_WRAITH, 185, 8, 170, 200);
    addEnemy(lvl, EnemyKind::NAUGHTY_KID, 198, 14, 196, 203);
    addPresentLine(lvl, 178, 11, 5, 2, 4);

    lvl.startX = 2 * TILE_SIZE;
    lvl.startY = 16 * TILE_SIZE;
    lvl.exitX = 205 * TILE_SIZE;
    lvl.exitY = 14 * TILE_SIZE;
    return lvl;
}

LevelDef makeSleighMeteor() {
    LevelDef lvl;
    lvl.id = 18;
    lvl.worldName = "WORLD 5: STARLIGHT MINES";
    lvl.levelName = "5-3 METEOR SLEIGH";
    lvl.subtitle = "High-speed mine canyon! Weave saws & ghosts!";
    lvl.biome = BiomeId::CITADEL;
    lvl.mode = LevelMode::SLEIGH;
    lvl.bgm = BgmId::ROOFTOPS;
    lvl.scrollSpeed = 180.0f;
    initEmpty(lvl, 295, 17);
    lvl.sleighLengthPx = 286 * TILE_SIZE;

    addCitadelBlock(lvl, 0, 14, 295, 3, true);

    addCitadelBlock(lvl, 28, 0, 14, 5, false);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 31, 5, 31, 31);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 38, 5, 38, 38);
    addSpikes(lvl, 32, 13, 5);

    addCitadelBlock(lvl, 56, 8, 12, 6, false);
    addPopSpikes(lvl, 58, 7, 8);

    addCitadelBlock(lvl, 84, 0, 16, 6, false);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 88, 6, 88, 88);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 95, 6, 95, 95);
    addFireHazard(lvl, 86, 13, 6);

    addCitadelBlock(lvl, 114, 10, 12, 4, false);
    addEnemy(lvl, EnemyKind::ELF_GUNNER, 120, 9, 115, 124);
    addPickup(lvl, PickupKind::TRIPLE_SHOT, 120, 5);

    addCitadelBlock(lvl, 140, 6, 14, 2, false);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 144, 8, 144, 144);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 151, 8, 151, 151);
    addPickup(lvl, PickupKind::STAR, 147, 4);

    addCitadelBlock(lvl, 170, 0, 14, 6, false);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 174, 6, 174, 174);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 180, 6, 180, 180);
    addSpikes(lvl, 172, 13, 6);

    addCitadelBlock(lvl, 198, 9, 12, 5, false);
    addEnemy(lvl, EnemyKind::NAUGHTY_KID, 204, 8, 199, 208);
    addPickup(lvl, PickupKind::COCOA, 204, 5);

    addCitadelBlock(lvl, 224, 0, 16, 6, false);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 228, 6, 228, 228);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 236, 6, 236, 236);
    addFireHazard(lvl, 226, 13, 6);

    addCitadelBlock(lvl, 254, 8, 12, 6, false);
    addEnemy(lvl, EnemyKind::ELF_GUNNER, 260, 7, 255, 264);
    addPickup(lvl, PickupKind::STAR, 270, 5);

    int chimXs[] = {22, 48, 76, 106, 134, 162, 190, 218, 246, 272};
    for (int cx : chimXs) {
        addChimney(lvl, cx, 11, 3);
    }

    addEnemy(lvl, EnemyKind::FLAME_JET, 45, 13, 45, 45);
    addEnemy(lvl, EnemyKind::FLAME_JET, 103, 13, 103, 103);
    addEnemy(lvl, EnemyKind::FLAME_JET, 167, 13, 167, 167);
    addEnemy(lvl, EnemyKind::FLAME_JET, 221, 13, 221, 221);
    addEnemy(lvl, EnemyKind::SPIN_SAW, 52, 5, 46, 55);
    addEnemy(lvl, EnemyKind::SPIN_SAW, 130, 6, 126, 138);
    addEnemy(lvl, EnemyKind::SPIN_SAW, 193, 6, 186, 197);
    addEnemy(lvl, EnemyKind::SPIN_SAW, 250, 5, 242, 253);
    addEnemy(lvl, EnemyKind::BOMB_PRESENT, 72, 6, 68, 76);
    addEnemy(lvl, EnemyKind::BOMB_PRESENT, 156, 9, 151, 161);
    addEnemy(lvl, EnemyKind::BOMB_PRESENT, 214, 6, 210, 218);
    addEnemy(lvl, EnemyKind::BOMB_PRESENT, 247, 7, 243, 252);

    int flyXs[] = {18, 26, 35, 43, 60, 70, 80, 91, 100, 118, 128, 146, 158, 176, 184, 195, 212, 232, 240, 268, 278};
    int flyYs[] = {6, 8, 9, 6, 4, 5, 8, 9, 8, 4, 6, 10, 5, 9, 7, 4, 6, 9, 8, 4, 6};
    for (int i = 0; i < 21; ++i) {
        EnemyKind k = (i % 4 == 0) ? EnemyKind::SPOOKY_GHOST :
                      ((i % 4 == 1) ? EnemyKind::FROST_WRAITH :
                      ((i % 4 == 2) ? EnemyKind::SNOWFLAKE_FLY : EnemyKind::NIGHT_BIRD));
        addEnemy(lvl, k, flyXs[i], flyYs[i], flyXs[i] - 4, flyXs[i] + 4);
    }

    for (int x = 16; x < 268; x += 26) {
        addPresentLine(lvl, x, 5 + ((x / 26) % 2) * 3, 3, 2, x);
    }

    lvl.startX = 5 * TILE_SIZE;
    lvl.startY = 6 * TILE_SIZE;
    lvl.exitX = 286 * TILE_SIZE;
    lvl.exitY = 6 * TILE_SIZE;
    return lvl;
}

LevelDef makeBossKrampus() {
    LevelDef lvl;
    lvl.id = 19;
    lvl.worldName = "WORLD 5: STARLIGHT MINES";
    lvl.levelName = "5-4 CLOCKWORK KRAMPUS";
    lvl.subtitle = "Avoid flame jets, pop spikes & Krampus's barrage!";
    lvl.biome = BiomeId::WORKSHOP;
    lvl.mode = LevelMode::BOSS;
    lvl.bgm = BgmId::FINALE;
    initEmpty(lvl, 30, 17);

    addWorkshopBlock(lvl, 0, 14, 30, 3, VIS_FACTORY_STONE, VIS_FACTORY_METAL);
    addWorkshopBlock(lvl, 0, 0, 1, 14, VIS_FACTORY_RIVET, VIS_FACTORY_RIVET);
    addWorkshopBlock(lvl, 29, 0, 1, 14, VIS_FACTORY_RIVET, VIS_FACTORY_RIVET);
    addPopSpikes(lvl, 12, 13, 6);

    addGirderBridge(lvl, 3, 10, 6);
    addGirderBridge(lvl, 21, 10, 6);
    addGirderBridge(lvl, 12, 7, 6);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 6, 11, 6, 6);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 23, 11, 23, 23);
    addEnemy(lvl, EnemyKind::FLAME_JET, 8, 13, 8, 8);
    addEnemy(lvl, EnemyKind::FLAME_JET, 21, 13, 21, 21);
    addEnemy(lvl, EnemyKind::ELF_GUNNER, 5, 9, 3, 8);
    addEnemy(lvl, EnemyKind::CRAZY_DOLL, 24, 9, 21, 26);

    addSpring(lvl, 2, 13);
    addSpring(lvl, 27, 13);
    addLightsRow(lvl, 11, 6, 8);
    addPickup(lvl, PickupKind::TRIPLE_SHOT, 15, 6);

    addEnemy(lvl, EnemyKind::BOSS_MECH, 21, 11, 3, 25);

    lvl.startX = 4 * TILE_SIZE;
    lvl.startY = 13 * TILE_SIZE;
    lvl.exitX = 26 * TILE_SIZE;
    lvl.exitY = 13 * TILE_SIZE;
    return lvl;
}

LevelDef makeLevel15() {
    LevelDef lvl;
    lvl.id = 20;
    lvl.worldName = "WORLD 6: POLAR CITADEL";
    lvl.levelName = "6-1 FROZEN RUINS";
    lvl.subtitle = "Blizzard winds! Zombies, dolls, ghosts & traps!";
    lvl.biome = BiomeId::CITADEL;
    lvl.mode = LevelMode::PLATFORM;
    lvl.bgm = BgmId::WORKSHOP;
    initEmpty(lvl, 215, 24);

    addCitadelBlock(lvl, 0, 17, 26, 7, true);
    addEnemy(lvl, EnemyKind::FROST_ZOMBIE, 9, 16, 5, 13);
    addPopSpikes(lvl, 14, 16, 2);
    addEnemy(lvl, EnemyKind::CRAZY_DOLL, 19, 16, 17, 22);
    addChimney(lvl, 23, 14, 3);
    addPresentLine(lvl, 8, 15, 3, 2, 0);

    addCrumble(lvl, 29, 16, 4);
    addCrumble(lvl, 36, 15, 4);
    addCrumble(lvl, 43, 14, 4);
    addEnemy(lvl, EnemyKind::SPOOKY_GHOST, 34, 10, 27, 44);
    addEnemy(lvl, EnemyKind::SPIN_SAW, 39, 12, 31, 45);
    addEnemy(lvl, EnemyKind::FROST_WRAITH, 44, 8, 36, 49);

    addCitadelBlock(lvl, 49, 15, 30, 9, true);
    addEnemy(lvl, EnemyKind::NAUGHTY_KID, 52, 14, 50, 56);
    addEnemy(lvl, EnemyKind::FLAME_JET, 57, 14, 57, 57);
    addEnemy(lvl, EnemyKind::FLAME_JET, 60, 14, 60, 60);
    addEnemy(lvl, EnemyKind::ELF_GUNNER, 65, 14, 61, 70);
    addSpikes(lvl, 71, 14, 2);
    addChimney(lvl, 74, 12, 3);
    addPickup(lvl, PickupKind::TRIPLE_SHOT, 68, 13);

    addCitadelBlock(lvl, 82, 14, 28, 10, false);
    addPickup(lvl, PickupKind::WREATH_CHECKPOINT, 84, 13);
    addEnemy(lvl, EnemyKind::EMBER_WHEEL, 90, 13, 86, 95);
    addSpring(lvl, 96, 13);
    addCitadelBridge(lvl, 92, 8, 12);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 94, 9, 94, 94);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 100, 9, 100, 100);
    addEnemy(lvl, EnemyKind::SPOOKY_GHOST, 98, 5, 90, 106);
    addEnemy(lvl, EnemyKind::BOMB_PRESENT, 101, 13, 98, 106);
    addPresentLine(lvl, 94, 6, 4, 2, 2);
    addPickup(lvl, PickupKind::COCOA, 107, 13);

    addMovingPlatform(lvl, 113, 14, 126, 11, 4, 64.0f);
    addEnemy(lvl, EnemyKind::FROST_WRAITH, 118, 8, 112, 128);
    addEnemy(lvl, EnemyKind::SPIN_SAW, 122, 12, 114, 126);

    addCitadelBlock(lvl, 129, 12, 34, 12, true);
    addEnemy(lvl, EnemyKind::AMBUSH_IMP, 132, 11, 129, 136);
    addPopSpikes(lvl, 137, 11, 3);
    addEnemy(lvl, EnemyKind::FROST_ZOMBIE, 144, 11, 141, 149);
    addEnemy(lvl, EnemyKind::CRAZY_DOLL, 152, 11, 149, 156);
    addEnemy(lvl, EnemyKind::SPIN_SAW, 145, 8, 134, 158);
    addChimney(lvl, 158, 9, 3);
    addPickup(lvl, PickupKind::STAR, 146, 9);

    addCrumble(lvl, 166, 13, 4);
    addCrumble(lvl, 173, 15, 4);
    addEnemy(lvl, EnemyKind::SPOOKY_GHOST, 170, 9, 164, 178);

    addCitadelBlock(lvl, 180, 15, 35, 9, true);
    addEnemy(lvl, EnemyKind::ELF_GUNNER, 184, 14, 181, 188);
    addEnemy(lvl, EnemyKind::FLAME_JET, 189, 14, 189, 189);
    addEnemy(lvl, EnemyKind::NAUGHTY_KID, 193, 14, 190, 197);
    addEnemy(lvl, EnemyKind::JACK_TOY, 200, 14, 198, 204);
    addEnemy(lvl, EnemyKind::FROST_WRAITH, 196, 8, 184, 210);
    addEnemy(lvl, EnemyKind::FROST_ZOMBIE, 207, 14, 205, 211);
    addPresentLine(lvl, 186, 12, 5, 2, 4);

    lvl.startX = 2 * TILE_SIZE;
    lvl.startY = 16 * TILE_SIZE;
    lvl.exitX = 210 * TILE_SIZE;
    lvl.exitY = 14 * TILE_SIZE;
    return lvl;
}

LevelDef makeLevel16() {
    LevelDef lvl;
    lvl.id = 21;
    lvl.worldName = "WORLD 6: POLAR CITADEL";
    lvl.levelName = "6-2 SKYWARD SPIRE II";
    lvl.subtitle = "Ascend the Haunted Spire amidst heavy gales!";
    lvl.biome = BiomeId::CITADEL;
    lvl.mode = LevelMode::PLATFORM;
    lvl.bgm = BgmId::VILLAGE;
    initEmpty(lvl, 120, 46);

    addCitadelBlock(lvl, 0, 42, 38, 4, false);
    addEnemy(lvl, EnemyKind::FROST_ZOMBIE, 12, 41, 6, 18);
    addPopSpikes(lvl, 19, 41, 2);
    addChimney(lvl, 23, 39, 3);
    addEnemy(lvl, EnemyKind::CRAZY_DOLL, 28, 41, 26, 33);
    addSpring(lvl, 35, 41);
    addPresentLine(lvl, 9, 40, 3, 2, 0);

    addCitadelBlock(lvl, 38, 35, 32, 3, true);
    addEnemy(lvl, EnemyKind::NAUGHTY_KID, 44, 34, 39, 49);
    addEnemy(lvl, EnemyKind::FLAME_JET, 51, 34, 51, 51);
    addEnemy(lvl, EnemyKind::ELF_GUNNER, 57, 34, 53, 63);
    addEnemy(lvl, EnemyKind::SPOOKY_GHOST, 54, 30, 40, 65);
    addSpring(lvl, 66, 34);
    addPresentLine(lvl, 43, 33, 3, 2, 2);

    addCitadelBlock(lvl, 66, 28, 36, 3, true);
    addPickup(lvl, PickupKind::WREATH_CHECKPOINT, 68, 27);
    addEnemy(lvl, EnemyKind::EMBER_WHEEL, 75, 27, 70, 81);
    addEnemy(lvl, EnemyKind::SPIN_SAW, 83, 25, 75, 92);
    addEnemy(lvl, EnemyKind::AMBUSH_IMP, 88, 27, 83, 93);
    addChimney(lvl, 96, 25, 3);
    addSpring(lvl, 99, 27);

    addCitadelBlock(lvl, 62, 21, 30, 3, false);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 70, 24, 70, 70);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 79, 24, 79, 79);
    addEnemy(lvl, EnemyKind::CRAZY_DOLL, 75, 20, 64, 88);
    addCrumble(lvl, 52, 21, 5);
    addCitadelBlock(lvl, 24, 21, 25, 3, true);
    addEnemy(lvl, EnemyKind::FROST_ZOMBIE, 34, 20, 28, 41);
    addPopSpikes(lvl, 42, 20, 2);
    addPickup(lvl, PickupKind::COCOA, 45, 20);
    addChimney(lvl, 26, 18, 3);
    addEnemy(lvl, EnemyKind::FROST_WRAITH, 53, 19, 45, 61);
    addSpring(lvl, 25, 20);

    addCitadelBlock(lvl, 29, 15, 30, 3, false);
    addPickup(lvl, PickupKind::WREATH_CHECKPOINT, 31, 14);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 35, 18, 35, 35);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 44, 18, 44, 44);
    addEnemy(lvl, EnemyKind::FLAME_JET, 38, 14, 38, 38);
    addEnemy(lvl, EnemyKind::FLAME_JET, 42, 14, 42, 42);
    addEnemy(lvl, EnemyKind::ELF_GUNNER, 50, 14, 44, 56);
    addEnemy(lvl, EnemyKind::SPOOKY_GHOST, 46, 10, 32, 57);
    addPresentLine(lvl, 35, 13, 4, 2, 4);
    addMovingPlatform(lvl, 61, 15, 69, 10, 4, 52.0f);

    addCitadelBlock(lvl, 73, 10, 40, 4, false);
    addChimney(lvl, 78, 7, 3);
    addEnemy(lvl, EnemyKind::NAUGHTY_KID, 84, 9, 81, 89);
    addEnemy(lvl, EnemyKind::SPIN_SAW, 92, 7, 84, 102);
    addEnemy(lvl, EnemyKind::JACK_TOY, 94, 9, 90, 99);
    addEnemy(lvl, EnemyKind::CRAZY_DOLL, 103, 9, 100, 108);
    addEnemy(lvl, EnemyKind::FROST_WRAITH, 96, 5, 82, 108);
    addPickup(lvl, PickupKind::STAR, 87, 7);
    addPresentLine(lvl, 92, 8, 4, 2, 1);

    lvl.startX = 3 * TILE_SIZE;
    lvl.startY = 41 * TILE_SIZE;
    lvl.exitX = 109 * TILE_SIZE;
    lvl.exitY = 9 * TILE_SIZE;
    return lvl;
}

LevelDef makeSleighWarpStorm() {
    LevelDef lvl;
    lvl.id = 22;
    lvl.worldName = "WORLD 6: POLAR CITADEL";
    lvl.levelName = "6-3 WARP STORM SLEIGH";
    lvl.subtitle = "Peak Storm Trial! Dodge every saw, jet & ghost!";
    lvl.biome = BiomeId::CITADEL;
    lvl.mode = LevelMode::SLEIGH;
    lvl.bgm = BgmId::WORKSHOP;
    lvl.scrollSpeed = 198.0f;
    initEmpty(lvl, 310, 17);
    lvl.sleighLengthPx = 300 * TILE_SIZE;

    addCitadelBlock(lvl, 0, 14, 310, 3, true);

    addCitadelBlock(lvl, 28, 0, 14, 6, false);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 32, 6, 32, 32);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 38, 6, 38, 38);
    addSpikes(lvl, 32, 13, 6);

    addCitadelBlock(lvl, 56, 8, 12, 6, false);
    addPopSpikes(lvl, 58, 7, 8);

    addCitadelBlock(lvl, 84, 0, 14, 6, false);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 88, 6, 88, 88);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 94, 6, 94, 94);
    addFireHazard(lvl, 86, 13, 6);

    addCitadelBlock(lvl, 112, 10, 12, 4, false);
    addEnemy(lvl, EnemyKind::ELF_GUNNER, 118, 9, 113, 122);
    addPickup(lvl, PickupKind::TRIPLE_SHOT, 118, 5);

    addCitadelBlock(lvl, 138, 6, 16, 2, false);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 142, 8, 142, 142);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 150, 8, 150, 150);
    addPickup(lvl, PickupKind::STAR, 146, 4);

    addCitadelBlock(lvl, 168, 0, 14, 6, false);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 172, 6, 172, 172);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 178, 6, 178, 178);
    addSpikes(lvl, 170, 13, 6);

    addCitadelBlock(lvl, 196, 8, 12, 6, false);
    addEnemy(lvl, EnemyKind::NAUGHTY_KID, 202, 7, 197, 206);
    addPickup(lvl, PickupKind::COCOA, 202, 4);

    addCitadelBlock(lvl, 224, 0, 16, 6, false);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 228, 6, 228, 228);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 236, 6, 236, 236);
    addFireHazard(lvl, 226, 13, 6);

    addCitadelBlock(lvl, 254, 9, 12, 5, false);
    addEnemy(lvl, EnemyKind::ELF_GUNNER, 260, 8, 255, 264);
    addPickup(lvl, PickupKind::STAR, 276, 5);

    int chimXs[] = {22, 48, 76, 104, 132, 160, 188, 216, 246, 274};
    for (int cx : chimXs) {
        addChimney(lvl, cx, 11, 3);
    }

    addEnemy(lvl, EnemyKind::FLAME_JET, 45, 13, 45, 45);
    addEnemy(lvl, EnemyKind::FLAME_JET, 100, 13, 100, 100);
    addEnemy(lvl, EnemyKind::FLAME_JET, 164, 13, 164, 164);
    addEnemy(lvl, EnemyKind::FLAME_JET, 220, 13, 220, 220);
    addEnemy(lvl, EnemyKind::FLAME_JET, 282, 13, 282, 282);
    addEnemy(lvl, EnemyKind::SPIN_SAW, 52, 5, 46, 55);
    addEnemy(lvl, EnemyKind::SPIN_SAW, 128, 6, 124, 136);
    addEnemy(lvl, EnemyKind::SPIN_SAW, 192, 6, 184, 195);
    addEnemy(lvl, EnemyKind::SPIN_SAW, 249, 5, 242, 253);
    addEnemy(lvl, EnemyKind::BOMB_PRESENT, 72, 6, 68, 76);
    addEnemy(lvl, EnemyKind::BOMB_PRESENT, 156, 9, 152, 161);
    addEnemy(lvl, EnemyKind::BOMB_PRESENT, 212, 6, 208, 216);
    addEnemy(lvl, EnemyKind::BOMB_PRESENT, 270, 7, 266, 274);

    int flyXs[] = {18, 25, 34, 42, 60, 69, 80, 91, 98, 116, 126, 146, 156, 174, 184, 194, 210, 232, 242, 268, 280, 290};
    int flyYs[] = {6, 8, 9, 6, 4, 5, 8, 9, 8, 4, 6, 10, 5, 9, 7, 4, 6, 9, 8, 4, 6, 5};
    for (int i = 0; i < 22; ++i) {
        EnemyKind k = (i % 4 == 0) ? EnemyKind::SPOOKY_GHOST :
                      ((i % 4 == 1) ? EnemyKind::FROST_WRAITH :
                      ((i % 4 == 2) ? EnemyKind::SNOWFLAKE_FLY : EnemyKind::NIGHT_BIRD));
        addEnemy(lvl, k, flyXs[i], flyYs[i], flyXs[i] - 4, flyXs[i] + 4);
    }

    for (int x = 16; x < 284; x += 26) {
        addPresentLine(lvl, x, 5 + ((x / 26) % 2) * 3, 3, 2, x);
    }

    lvl.startX = 5 * TILE_SIZE;
    lvl.startY = 6 * TILE_SIZE;
    lvl.exitX = 300 * TILE_SIZE;
    lvl.exitY = 6 * TILE_SIZE;
    return lvl;
}

LevelDef makeBossOverlord() {
    LevelDef lvl;
    lvl.id = 23;
    lvl.worldName = "WORLD 6: POLAR CITADEL";
    lvl.levelName = "6-4 CROWN OF WINTER";
    lvl.subtitle = "Final Battle! Defeat Polar Overlord & save Christmas!";
    lvl.biome = BiomeId::CITADEL;
    lvl.mode = LevelMode::BOSS;
    lvl.bgm = BgmId::FINALE;
    initEmpty(lvl, 30, 17);

    addCitadelBlock(lvl, 0, 14, 30, 3, false);
    addCitadelBlock(lvl, 0, 0, 1, 14, false);
    addCitadelBlock(lvl, 29, 0, 1, 14, false);
    addPopSpikes(lvl, 12, 13, 6);

    addCitadelBridge(lvl, 3, 10, 6);
    addCitadelBridge(lvl, 21, 10, 6);
    addCitadelBridge(lvl, 12, 7, 6);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 6, 11, 6, 6);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 23, 11, 23, 23);
    addEnemy(lvl, EnemyKind::FLAME_JET, 8, 13, 8, 8);
    addEnemy(lvl, EnemyKind::FLAME_JET, 21, 13, 21, 21);
    addEnemy(lvl, EnemyKind::ELF_GUNNER, 5, 9, 3, 8);
    addEnemy(lvl, EnemyKind::CRAZY_DOLL, 24, 9, 21, 26);

    addSpring(lvl, 2, 13);
    addSpring(lvl, 27, 13);
    addPickup(lvl, PickupKind::TRIPLE_SHOT, 15, 6);

    addEnemy(lvl, EnemyKind::BOSS_OVERLORD, 20, 6, 3, 25);

    lvl.startX = 4 * TILE_SIZE;
    lvl.startY = 13 * TILE_SIZE;
    lvl.exitX = 26 * TILE_SIZE;
    lvl.exitY = 13 * TILE_SIZE;
    return lvl;
}

}

LevelDef buildLevel(int index) {
    switch (index) {
        case 0: return makeLevel1();
        case 1: return makeLevel2();
        case 2: return makeLevel3();
        case 3: return makeLevel4();
        case 4: return makeLevel5();
        case 5: return makeLevel6();
        case 6: return makeSleighAlpine();
        case 7: return makeBossMech();
        case 8: return makeLevel7();
        case 9: return makeLevel8();
        case 10: return makeSleighCrystal();
        case 11: return makeBossSkyWyvern();
        case 12: return makeLevel9();
        case 13: return makeSleighFactory();
        case 14: return makeSleighBlizzard();
        case 15: return makeLevel10();
        case 16: return makeLevel11();
        case 17: return makeLevel12();
        case 18: return makeSleighMeteor();
        case 19: return makeBossKrampus();
        case 20: return makeLevel15();
        case 21: return makeLevel16();
        case 22: return makeSleighWarpStorm();
        case 23: return makeBossOverlord();
        default: return makeLevel1();
    }
}
