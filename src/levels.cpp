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

void addWonderBlock(LevelDef& lvl, int x, int y, int w, int h, uint8_t topVis, uint8_t bodyVis, bool slippery = false) {
    uint8_t sol = slippery ? TILE_ICE_SLIP : TILE_SOLID;
    for (int j = 0; j < h; ++j) {
        for (int i = 0; i < w; ++i) {
            setTile(lvl, x + i, y + j, sol, j == 0 ? topVis : bodyVis);
        }
    }
}

void addWonderBridge(LevelDef& lvl, int x, int y, int w) {
    for (int i = 0; i < w; ++i) {
        uint8_t v = VIS_WONDER_BRIDGE_M;
        if (i == 0) v = VIS_WONDER_BRIDGE_L;
        else if (i == w - 1) v = VIS_WONDER_BRIDGE_R;
        setTile(lvl, x + i, y, TILE_ONEWAY, v);
    }
}

void addWonderConveyor(LevelDef& lvl, int x, int y, int w, bool rightDir) {
    for (int i = 0; i < w; ++i) {
        setTile(lvl, x + i, y, rightDir ? TILE_CONVEYOR_R : TILE_CONVEYOR_L,
                rightDir ? VIS_WONDER_CONV_R : VIS_WONDER_CONV_L);
    }
}

void addObsBlock(LevelDef& lvl, int x, int y, int w, int h, uint8_t topVis, uint8_t bodyVis, bool slippery = false) {
    uint8_t sol = slippery ? TILE_ICE_SLIP : TILE_SOLID;
    for (int j = 0; j < h; ++j) {
        for (int i = 0; i < w; ++i) {
            setTile(lvl, x + i, y + j, sol, j == 0 ? topVis : bodyVis);
        }
    }
}

void addObsBridge(LevelDef& lvl, int x, int y, int w) {
    for (int i = 0; i < w; ++i) {
        uint8_t v = VIS_OBS_ISLAND_M;
        if (i == 0) v = VIS_OBS_ISLAND_L;
        else if (i == w - 1) v = VIS_OBS_ISLAND_R;
        setTile(lvl, x + i, y, TILE_ONEWAY, v);
    }
}

void addObsConveyor(LevelDef& lvl, int x, int y, int w, bool rightDir) {
    for (int i = 0; i < w; ++i) {
        setTile(lvl, x + i, y, rightDir ? TILE_CONVEYOR_R : TILE_CONVEYOR_L,
                rightDir ? VIS_OBS_CONV_R : VIS_OBS_CONV_L);
    }
}

void addObsSpikes(LevelDef& lvl, int x, int y, int w) {
    for (int i = 0; i < w; ++i) {
        setTile(lvl, x + i, y, TILE_SPIKE, VIS_OBS_SPIKE);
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

void addAirPresentLine(LevelDef& lvl, int tx, int ty, int count, int stepX = 2, int startColor = 0) {
    for (int i = 0; i < count; ++i) {
        int px = tx + i * stepX;
        int py = ty;
        if (px >= 0 && px < lvl.width && py >= 0 && py < lvl.height && lvl.solid[py * lvl.width + px] != TILE_EMPTY) {
            for (int off = 1; off <= 8; ++off) {
                if (py - off >= 3 && lvl.solid[(py - off) * lvl.width + px] == TILE_EMPTY) {
                    py = py - off;
                    break;
                }
                if (py + off <= 12 && lvl.solid[(py + off) * lvl.width + px] == TILE_EMPTY) {
                    py = py + off;
                    break;
                }
            }
        }
        addPresent(lvl, px, py, startColor + i);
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
    if (kind == EnemyKind::BOSS_BLIZZARD) hpVal = (lvl.id >= 27) ? 32 : ((lvl.id >= 23) ? 28 : 24);
    else if (kind == EnemyKind::BOSS_MECH) hpVal = (lvl.id >= 19) ? 28 : 22;
    else if (kind == EnemyKind::BOSS_SKY_WYVERN) hpVal = 24;
    else if (kind == EnemyKind::BOSS_OVERLORD) hpVal = 34;
    else if (kind == EnemyKind::SPIN_SAW || kind == EnemyKind::FLAME_JET) hpVal = 99;
    else if (kind == EnemyKind::TOY_BOT_RED || kind == EnemyKind::TOY_BOT_BLUE ||
             kind == EnemyKind::ELF_GUNNER || kind == EnemyKind::FROST_ZOMBIE ||
             kind == EnemyKind::ELF_COMMANDO || kind == EnemyKind::ICE_MAGE) hpVal = (lvl.id >= 14) ? 3 : 2;
    else if (kind == EnemyKind::SNOWMAN_THROW || kind == EnemyKind::SNOWFLAKE_FLY ||
             kind == EnemyKind::EMBER_WHEEL || kind == EnemyKind::AMBUSH_IMP ||
             kind == EnemyKind::FROST_WRAITH || kind == EnemyKind::CRAZY_DOLL ||
             kind == EnemyKind::SPOOKY_GHOST || kind == EnemyKind::SNOW_GOBLIN ||
             kind == EnemyKind::CLOWN_BOX) hpVal = 2;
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
    lvl.subtitle = "Split ice valley! Watch snow goblins & shifting lifts!";
    lvl.biome = BiomeId::ICE;
    lvl.mode = LevelMode::PLATFORM;
    lvl.bgm = BgmId::ROOFTOPS;
    initEmpty(lvl, 192, 24);

    addIceBlock(lvl, 0, 17, 26, 7, true);
    addDecor(lvl, DecorKind::TREE_FROST_PINE, 4, 15);
    addEnemy(lvl, EnemyKind::PENGUIN_SLIDE, 11, 16, 6, 17);
    addEnemy(lvl, EnemyKind::SNOW_GOBLIN, 20, 16, 16, 24);
    addPresentLine(lvl, 8, 15, 4, 2, 0);

    addIceBlock(lvl, 28, 18, 34, 6, true);
    addSpikes(lvl, 35, 17, 3);
    addEnemy(lvl, EnemyKind::FROST_ZOMBIE, 42, 17, 39, 46);
    addEnemy(lvl, EnemyKind::FLAME_JET, 49, 17, 49, 49);
    addChimney(lvl, 56, 15, 3);
    addSpring(lvl, 30, 17);
    addSnowBridge(lvl, 34, 11, 16);
    addEnemy(lvl, EnemyKind::ELF_COMMANDO, 41, 10, 35, 47);
    addPresentLine(lvl, 36, 9, 4, 2, 2);
    addPickup(lvl, PickupKind::STAR, 48, 9);

    addMovingPlatform(lvl, 65, 16, 74, 13, 4, 52.0f);
    addMovingPlatform(lvl, 78, 13, 87, 15, 4, 56.0f);
    addEnemy(lvl, EnemyKind::FROST_WRAITH, 74, 8, 64, 88);
    addEnemy(lvl, EnemyKind::SNOWFLAKE_FLY, 82, 10, 74, 90);

    addIceBlock(lvl, 91, 15, 28, 9, true);
    addPickup(lvl, PickupKind::WREATH_CHECKPOINT, 93, 14);
    addIceBlock(lvl, 99, 6, 14, 2, false);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 102, 8, 102, 102);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 109, 8, 109, 109);
    addEnemy(lvl, EnemyKind::EMBER_WHEEL, 104, 14, 98, 110);
    addPopSpikes(lvl, 111, 14, 3);
    addChimney(lvl, 115, 12, 3);
    addPickup(lvl, PickupKind::COCOA, 97, 14);

    addCrumble(lvl, 122, 15, 4);
    addCrumble(lvl, 129, 13, 4);
    addCrumble(lvl, 136, 11, 4);
    addEnemy(lvl, EnemyKind::SPOOKY_GHOST, 130, 8, 120, 141);
    addPickup(lvl, PickupKind::TRIPLE_SHOT, 137, 9);

    addIceBlock(lvl, 143, 12, 20, 12, true);
    addEnemy(lvl, EnemyKind::SNOW_GOBLIN, 148, 11, 144, 152);
    addEnemy(lvl, EnemyKind::CLOWN_BOX, 156, 11, 153, 161);
    addChimney(lvl, 159, 9, 3);

    addIceBlock(lvl, 166, 16, 26, 8, false);
    addDecor(lvl, DecorKind::TREE_FROST_PINE, 170, 14);
    addEnemy(lvl, EnemyKind::FROST_WRAITH, 174, 10, 166, 184);
    addEnemy(lvl, EnemyKind::CRAZY_DOLL, 177, 15, 170, 184);
    addPresentLine(lvl, 169, 14, 4, 2, 4);
    addChimney(lvl, 185, 13, 3);

    lvl.startX = 2 * TILE_SIZE;
    lvl.startY = 16 * TILE_SIZE;
    lvl.exitX = 188 * TILE_SIZE;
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
    lvl.subtitle = "Ground Juggernaut! Vault his rocket rushes!";
    lvl.biome = BiomeId::VILLAGE;
    lvl.mode = LevelMode::BOSS;
    lvl.bgm = BgmId::VILLAGE;
    initEmpty(lvl, 30, 17);

    addSnowBlock(lvl, 0, 14, 30, 3);
    addSnowBlock(lvl, 0, 0, 1, 14);
    addSnowBlock(lvl, 29, 0, 1, 14);

    addSnowBlock(lvl, 2, 11, 5, 3);
    addSnowBlock(lvl, 23, 11, 5, 3);
    addSnowBridge(lvl, 10, 6, 10);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 15, 7, 15, 15);
    addEnemy(lvl, EnemyKind::ELF_GUNNER, 14, 5, 11, 18);

    addSpring(lvl, 14, 13);
    addSpring(lvl, 15, 13);

    addDecor(lvl, DecorKind::TREE_SNOW_PINE, 8, 12);
    addDecor(lvl, DecorKind::LAMP_POST, 20, 12);
    addPickup(lvl, PickupKind::TRIPLE_SHOT, 15, 5);
    addPickup(lvl, PickupKind::STAR, 4, 9);

    addEnemy(lvl, EnemyKind::BOSS_MECH, 20, 12, 3, 25);

    lvl.startX = 3 * TILE_SIZE;
    lvl.startY = 10 * TILE_SIZE;
    lvl.exitX = 26 * TILE_SIZE;
    lvl.exitY = 10 * TILE_SIZE;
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
    lvl.subtitle = "Outwit the teleporting Emperor on workshop conveyors!";
    lvl.biome = BiomeId::WORKSHOP;
    lvl.mode = LevelMode::BOSS;
    lvl.bgm = BgmId::WORKSHOP;
    initEmpty(lvl, 30, 17);

    addWorkshopBlock(lvl, 0, 14, 30, 3, VIS_FACTORY_STONE, VIS_FACTORY_METAL);
    addWorkshopBlock(lvl, 0, 0, 1, 14, VIS_FACTORY_RIVET, VIS_FACTORY_RIVET);
    addWorkshopBlock(lvl, 29, 0, 1, 14, VIS_FACTORY_RIVET, VIS_FACTORY_RIVET);
    addConveyor(lvl, 3, 14, 7, true);
    addConveyor(lvl, 20, 14, 7, false);

    addGirderBridge(lvl, 8, 11, 6);
    addGirderBridge(lvl, 16, 9, 6);
    addGirderBridge(lvl, 2, 6, 5);
    addGirderBridge(lvl, 23, 6, 5);
    addEnemy(lvl, EnemyKind::CLOWN_BOX, 18, 8, 16, 21);
    addEnemy(lvl, EnemyKind::SPOOKY_GHOST, 15, 4, 8, 22);

    addSpring(lvl, 1, 13);
    addSpring(lvl, 28, 13);
    addPickup(lvl, PickupKind::TRIPLE_SHOT, 11, 10);

    addDecor(lvl, DecorKind::TREE_XMAS_SMALL, 12, 13);
    addDecor(lvl, DecorKind::TREE_XMAS_SMALL, 17, 13);
    addLightsRow(lvl, 10, 10, 4);

    addEnemy(lvl, EnemyKind::BOSS_BLIZZARD, 15, 4, 4, 25);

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
    lvl.subtitle = "Deep mine tunnels & clown bomb shafts! [] Shoot";
    lvl.biome = BiomeId::WORKSHOP;
    lvl.mode = LevelMode::SLEIGH;
    lvl.bgm = BgmId::ROOFTOPS;
    lvl.scrollSpeed = 180.0f;
    initEmpty(lvl, 295, 17);
    lvl.sleighLengthPx = 286 * TILE_SIZE;

    addWorkshopBlock(lvl, 0, 14, 295, 3, VIS_FACTORY_STONE, VIS_FACTORY_METAL);

    addWorkshopBlock(lvl, 26, 0, 26, 5, VIS_FACTORY_RIVET, VIS_FACTORY_METAL);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 32, 5, 32, 32);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 44, 5, 44, 44);
    addFireHazard(lvl, 34, 13, 10);
    addEnemy(lvl, EnemyKind::SPIN_SAW, 39, 9, 28, 50);

    addWorkshopBlock(lvl, 64, 9, 14, 5, VIS_FACTORY_CRATE, VIS_FACTORY_RIVET);
    addEnemy(lvl, EnemyKind::ELF_COMMANDO, 71, 8, 65, 76);
    addPickup(lvl, PickupKind::TRIPLE_SHOT, 70, 5);

    addWorkshopBlock(lvl, 92, 0, 22, 6, VIS_FACTORY_GREEN, VIS_FACTORY_METAL);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 96, 6, 96, 96);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 106, 6, 106, 106);
    addConveyor(lvl, 95, 14, 14, false);
    addSpikes(lvl, 96, 13, 6);
    addPickup(lvl, PickupKind::STAR, 102, 9);

    addGirderBridge(lvl, 124, 7, 14);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 130, 8, 130, 130);
    addEnemy(lvl, EnemyKind::CLOWN_BOX, 131, 6, 125, 136);
    addFireHazard(lvl, 124, 13, 6);

    addWorkshopBlock(lvl, 152, 0, 16, 4, VIS_FACTORY_RIVET, VIS_FACTORY_METAL);
    addWorkshopBlock(lvl, 152, 10, 16, 4, VIS_FACTORY_CRATE, VIS_FACTORY_RIVET);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 158, 4, 158, 158);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 164, 4, 164, 164);
    addPickup(lvl, PickupKind::COCOA, 160, 7);

    addWorkshopBlock(lvl, 184, 7, 14, 7, VIS_FACTORY_STONE, VIS_FACTORY_METAL);
    addEnemy(lvl, EnemyKind::NAUGHTY_KID, 190, 6, 185, 196);
    addPickup(lvl, PickupKind::MAGNET_BELL, 190, 3);

    addWorkshopBlock(lvl, 214, 0, 24, 6, VIS_FACTORY_RIVET, VIS_FACTORY_METAL);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 220, 6, 220, 220);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 232, 6, 232, 232);
    addSpikes(lvl, 218, 13, 8);
    addPickup(lvl, PickupKind::STAR, 226, 9);

    addWorkshopBlock(lvl, 250, 9, 12, 5, VIS_FACTORY_CRATE, VIS_FACTORY_RIVET);
    addEnemy(lvl, EnemyKind::ELF_COMMANDO, 256, 8, 251, 260);

    int chimXs[] = {20, 56, 84, 118, 144, 174, 204, 242, 268, 278};
    for (int cx : chimXs) {
        addChimney(lvl, cx, 11, 3);
    }

    addEnemy(lvl, EnemyKind::FLAME_JET, 60, 13, 60, 60);
    addEnemy(lvl, EnemyKind::FLAME_JET, 114, 13, 114, 114);
    addEnemy(lvl, EnemyKind::FLAME_JET, 178, 13, 178, 178);
    addEnemy(lvl, EnemyKind::FLAME_JET, 264, 13, 264, 264);
    addEnemy(lvl, EnemyKind::SPIN_SAW, 88, 6, 80, 91);
    addEnemy(lvl, EnemyKind::SPIN_SAW, 142, 6, 138, 150);
    addEnemy(lvl, EnemyKind::SPIN_SAW, 206, 5, 200, 212);
    addEnemy(lvl, EnemyKind::BOMB_PRESENT, 58, 7, 54, 62);
    addEnemy(lvl, EnemyKind::BOMB_PRESENT, 146, 5, 140, 150);
    addEnemy(lvl, EnemyKind::BOMB_PRESENT, 202, 7, 198, 208);
    addEnemy(lvl, EnemyKind::BOMB_PRESENT, 244, 6, 240, 248);

    int flyXs[] = {17, 23, 40, 60, 82, 98, 110, 122, 136, 148, 162, 172, 180, 200, 224, 236, 246, 266, 276, 282};
    int flyYs[] = {6, 8, 8, 4, 5, 9, 9, 5, 10, 6, 7, 5, 8, 4, 9, 9, 6, 5, 6, 5};
    for (int i = 0; i < 20; ++i) {
        EnemyKind k = (i % 5 == 0) ? EnemyKind::ICE_MAGE :
                      ((i % 4 == 1) ? EnemyKind::FROST_WRAITH :
                      ((i % 4 == 2) ? EnemyKind::SPOOKY_GHOST : EnemyKind::NIGHT_BIRD));
        addEnemy(lvl, k, flyXs[i], flyYs[i], flyXs[i] - 4, flyXs[i] + 4);
    }

    for (int x = 16; x < 268; x += 24) {
        addAirPresentLine(lvl, x, 6 + ((x / 24) % 2) * 2, 3, 2, x);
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
    lvl.subtitle = "Ride the mine shuttle & dodge Krampus's coal bombs!";
    lvl.biome = BiomeId::WORKSHOP;
    lvl.mode = LevelMode::BOSS;
    lvl.bgm = BgmId::FINALE;
    initEmpty(lvl, 30, 17);

    addWorkshopBlock(lvl, 0, 14, 30, 3, VIS_FACTORY_STONE, VIS_FACTORY_METAL);
    addWorkshopBlock(lvl, 0, 0, 1, 14, VIS_FACTORY_RIVET, VIS_FACTORY_RIVET);
    addWorkshopBlock(lvl, 29, 0, 1, 14, VIS_FACTORY_RIVET, VIS_FACTORY_RIVET);
    addWorkshopBlock(lvl, 2, 0, 5, 2, VIS_FACTORY_METAL, VIS_FACTORY_METAL);
    addWorkshopBlock(lvl, 23, 0, 5, 2, VIS_FACTORY_METAL, VIS_FACTORY_METAL);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 4, 2, 4, 4);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 25, 2, 25, 25);

    addGirderBridge(lvl, 2, 8, 5);
    addGirderBridge(lvl, 23, 8, 5);
    addMovingPlatform(lvl, 9, 10, 17, 10, 4, 56.0f);

    addEnemy(lvl, EnemyKind::FLAME_JET, 8, 13, 8, 8);
    addEnemy(lvl, EnemyKind::FLAME_JET, 11, 13, 11, 11);
    addEnemy(lvl, EnemyKind::FLAME_JET, 18, 13, 18, 18);
    addEnemy(lvl, EnemyKind::FLAME_JET, 21, 13, 21, 21);
    addEnemy(lvl, EnemyKind::SPIN_SAW, 15, 7, 10, 20);
    addEnemy(lvl, EnemyKind::ELF_COMMANDO, 4, 7, 2, 6);

    addSpring(lvl, 1, 13);
    addSpring(lvl, 28, 13);
    addLightsRow(lvl, 11, 5, 8);
    addPickup(lvl, PickupKind::TRIPLE_SHOT, 15, 8);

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
    lvl.subtitle = "Twin-shaft Citadel climb! Branch, loot & ascend!";
    lvl.biome = BiomeId::CITADEL;
    lvl.mode = LevelMode::PLATFORM;
    lvl.bgm = BgmId::VILLAGE;
    initEmpty(lvl, 136, 46);

    addCitadelBlock(lvl, 0, 42, 46, 4, false);
    addEnemy(lvl, EnemyKind::FROST_ZOMBIE, 10, 41, 6, 16);
    addEnemy(lvl, EnemyKind::SNOW_GOBLIN, 21, 41, 17, 25);
    addChimney(lvl, 28, 39, 3);
    addEnemy(lvl, EnemyKind::ELF_COMMANDO, 36, 41, 31, 42);
    addPresentLine(lvl, 8, 40, 4, 2, 0);

    addMovingPlatform(lvl, 48, 41, 48, 31, 4, 52.0f);
    addEnemy(lvl, EnemyKind::SPOOKY_GHOST, 49, 35, 42, 57);

    addCitadelBlock(lvl, 54, 31, 34, 3, true);
    addPickup(lvl, PickupKind::WREATH_CHECKPOINT, 56, 30);
    addPopSpikes(lvl, 62, 30, 3);
    addEnemy(lvl, EnemyKind::CRAZY_DOLL, 70, 30, 66, 76);
    addEnemy(lvl, EnemyKind::CLOWN_BOX, 80, 30, 77, 85);
    addChimney(lvl, 84, 28, 3);
    addSpring(lvl, 56, 30);

    addCitadelBlock(lvl, 12, 24, 38, 3, false);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 20, 27, 20, 20);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 32, 27, 32, 32);
    addEnemy(lvl, EnemyKind::ICE_MAGE, 26, 20, 16, 44);
    addEnemy(lvl, EnemyKind::ELF_COMMANDO, 36, 23, 28, 46);
    addPresentLine(lvl, 18, 22, 4, 2, 2);
    addPickup(lvl, PickupKind::STAR, 14, 22);
    addSpring(lvl, 15, 23);

    addCitadelBlock(lvl, 20, 17, 30, 3, true);
    addPickup(lvl, PickupKind::WREATH_CHECKPOINT, 22, 16);
    addEnemy(lvl, EnemyKind::FLAME_JET, 27, 16, 27, 27);
    addEnemy(lvl, EnemyKind::EMBER_WHEEL, 34, 16, 29, 41);
    addEnemy(lvl, EnemyKind::FLAME_JET, 43, 16, 43, 43);
    addChimney(lvl, 46, 14, 3);

    addCrumble(lvl, 54, 16, 4);
    addCrumble(lvl, 62, 14, 4);
    addCrumble(lvl, 70, 12, 4);
    addEnemy(lvl, EnemyKind::FROST_WRAITH, 62, 9, 52, 76);
    addPickup(lvl, PickupKind::COCOA, 63, 12);

    addCitadelBlock(lvl, 78, 11, 50, 4, false);
    addEnemy(lvl, EnemyKind::ELF_COMMANDO, 84, 10, 80, 90);
    addEnemy(lvl, EnemyKind::SPIN_SAW, 95, 8, 86, 106);
    addPopSpikes(lvl, 94, 10, 3);
    addEnemy(lvl, EnemyKind::SNOW_GOBLIN, 102, 10, 98, 108);
    addEnemy(lvl, EnemyKind::ICE_MAGE, 112, 6, 100, 122);
    addChimney(lvl, 115, 8, 3);
    addPresentLine(lvl, 86, 9, 5, 2, 3);

    lvl.startX = 3 * TILE_SIZE;
    lvl.startY = 41 * TILE_SIZE;
    lvl.exitX = 123 * TILE_SIZE;
    lvl.exitY = 10 * TILE_SIZE;
    return lvl;
}

LevelDef makeSleighWarpStorm() {
    LevelDef lvl;
    lvl.id = 22;
    lvl.worldName = "WORLD 6: POLAR CITADEL";
    lvl.levelName = "6-3 WARP STORM SLEIGH";
    lvl.subtitle = "Citadel Fortress Gates! Pick high or low portals!";
    lvl.biome = BiomeId::CITADEL;
    lvl.mode = LevelMode::SLEIGH;
    lvl.bgm = BgmId::WORKSHOP;
    lvl.scrollSpeed = 198.0f;
    initEmpty(lvl, 310, 17);
    lvl.sleighLengthPx = 300 * TILE_SIZE;

    addCitadelBlock(lvl, 0, 14, 310, 3, true);

    addCitadelBlock(lvl, 24, 0, 10, 4, false);
    addCitadelBlock(lvl, 24, 9, 10, 5, false);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 28, 4, 28, 28);
    addPickup(lvl, PickupKind::TRIPLE_SHOT, 39, 6);

    addCitadelBridge(lvl, 48, 8, 14);
    addEnemy(lvl, EnemyKind::ELF_COMMANDO, 54, 7, 49, 60);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 52, 9, 52, 52);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 58, 9, 58, 58);

    addCitadelBlock(lvl, 76, 5, 14, 4, false);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 80, 9, 80, 80);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 86, 9, 86, 86);
    addSpikes(lvl, 78, 13, 8);
    addPickup(lvl, PickupKind::STAR, 82, 3);

    addCitadelBlock(lvl, 106, 0, 14, 5, false);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 110, 5, 110, 110);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 116, 5, 116, 116);
    addFireHazard(lvl, 108, 13, 10);

    addCitadelBlock(lvl, 136, 9, 14, 5, false);
    addEnemy(lvl, EnemyKind::NAUGHTY_KID, 142, 8, 137, 148);
    addPickup(lvl, PickupKind::MAGNET_BELL, 142, 4);

    addCitadelBlock(lvl, 166, 0, 10, 4, false);
    addCitadelBlock(lvl, 166, 10, 10, 4, false);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 170, 4, 170, 170);
    addPickup(lvl, PickupKind::STAR, 182, 7);

    addCitadelBlock(lvl, 198, 4, 16, 3, false);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 202, 7, 202, 202);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 210, 7, 210, 210);
    addSpikes(lvl, 200, 13, 8);

    addCitadelBlock(lvl, 232, 9, 16, 5, false);
    addEnemy(lvl, EnemyKind::ELF_COMMANDO, 240, 8, 233, 246);
    addPickup(lvl, PickupKind::COCOA, 240, 4);

    addCitadelBlock(lvl, 264, 0, 14, 5, false);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 270, 5, 270, 270);
    addFireHazard(lvl, 266, 13, 8);

    int chimXs[] = {18, 42, 70, 98, 128, 158, 190, 224, 256, 284};
    for (int cx : chimXs) {
        addChimney(lvl, cx, 11, 3);
    }

    addEnemy(lvl, EnemyKind::FLAME_JET, 45, 13, 45, 45);
    addEnemy(lvl, EnemyKind::FLAME_JET, 102, 13, 102, 102);
    addEnemy(lvl, EnemyKind::FLAME_JET, 162, 13, 162, 162);
    addEnemy(lvl, EnemyKind::FLAME_JET, 228, 13, 228, 228);
    addEnemy(lvl, EnemyKind::SPIN_SAW, 66, 6, 62, 74);
    addEnemy(lvl, EnemyKind::SPIN_SAW, 124, 7, 120, 134);
    addEnemy(lvl, EnemyKind::SPIN_SAW, 186, 6, 178, 196);
    addEnemy(lvl, EnemyKind::SPIN_SAW, 252, 6, 248, 262);
    addEnemy(lvl, EnemyKind::BOMB_PRESENT, 92, 8, 90, 96);
    addEnemy(lvl, EnemyKind::BOMB_PRESENT, 152, 7, 148, 156);
    addEnemy(lvl, EnemyKind::BOMB_PRESENT, 218, 8, 214, 222);
    addEnemy(lvl, EnemyKind::BOMB_PRESENT, 280, 7, 276, 284);

    int flyXs[] = {16, 38, 66, 94, 124, 132, 154, 180, 194, 220, 250, 262, 280, 290};
    int flyYs[] = {6, 6, 9, 4, 8, 5, 5, 9, 6, 5, 8, 4, 6, 5};
    for (int i = 0; i < 14; ++i) {
        EnemyKind k = (i % 4 == 0) ? EnemyKind::ICE_MAGE :
                      ((i % 4 == 1) ? EnemyKind::SPOOKY_GHOST :
                      ((i % 4 == 2) ? EnemyKind::FROST_WRAITH : EnemyKind::NIGHT_BIRD));
        addEnemy(lvl, k, flyXs[i], flyYs[i], flyXs[i] - 4, flyXs[i] + 4);
    }

    for (int x = 14; x < 288; x += 28) {
        addAirPresentLine(lvl, x, 6, 3, 2, x);
    }

    lvl.startX = 5 * TILE_SIZE;
    lvl.startY = 6 * TILE_SIZE;
    lvl.exitX = 300 * TILE_SIZE;
    lvl.exitY = 6 * TILE_SIZE;
    return lvl;
}

LevelDef makeBossCitadel() {
    LevelDef lvl;
    lvl.id = 23;
    lvl.worldName = "WORLD 6: POLAR CITADEL";
    lvl.levelName = "6-4 CITADEL SHOWDOWN";
    lvl.subtitle = "Arch Blizzard's Spire! Brave winds & dual saws!";
    lvl.biome = BiomeId::CITADEL;
    lvl.mode = LevelMode::BOSS;
    lvl.bgm = BgmId::FINALE;
    initEmpty(lvl, 30, 17);

    addCitadelBlock(lvl, 0, 14, 30, 3, false);
    addCitadelBlock(lvl, 0, 0, 1, 14, false);
    addCitadelBlock(lvl, 29, 0, 1, 14, false);

    addCitadelBlock(lvl, 5, 10, 3, 4, false);
    addCitadelBlock(lvl, 22, 10, 3, 4, false);
    addCitadelBridge(lvl, 10, 5, 10);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 15, 6, 15, 15);
    addEnemy(lvl, EnemyKind::FLAME_JET, 14, 13, 14, 14);
    addEnemy(lvl, EnemyKind::FLAME_JET, 15, 13, 15, 15);
    addEnemy(lvl, EnemyKind::SPIN_SAW, 3, 13, 2, 4);
    addEnemy(lvl, EnemyKind::SPIN_SAW, 26, 13, 25, 27);
    addEnemy(lvl, EnemyKind::ICE_MAGE, 15, 3, 10, 19);

    addSpring(lvl, 8, 13);
    addSpring(lvl, 21, 13);
    addPickup(lvl, PickupKind::TRIPLE_SHOT, 15, 4);

    addEnemy(lvl, EnemyKind::BOSS_BLIZZARD, 20, 6, 3, 25);

    lvl.startX = 2 * TILE_SIZE;
    lvl.startY = 13 * TILE_SIZE;
    lvl.exitX = 27 * TILE_SIZE;
    lvl.exitY = 13 * TILE_SIZE;
    return lvl;
}

LevelDef makeLevel17() {
    LevelDef lvl;
    lvl.id = 24;
    lvl.worldName = "WORLD 7: WINTER WONDERLAND";
    lvl.levelName = "7-1 FROSTED COTTAGES";
    lvl.subtitle = "Dash past snowbound houses, lanterns & haunting ghosts!";
    lvl.biome = BiomeId::WONDERLAND;
    lvl.mode = LevelMode::PLATFORM;
    lvl.bgm = BgmId::VILLAGE;
    initEmpty(lvl, 225, 22);

    addWonderBlock(lvl, 0, 15, 28, 7, VIS_WONDER_COBBLE_TOP, VIS_WONDER_COBBLE_MID, false);
    addDecor(lvl, DecorKind::WONDER_SIGN, 5, 14);
    addDecor(lvl, DecorKind::WONDER_LANTERN, 9, 13);
    addDecor(lvl, DecorKind::WONDER_FENCE, 12, 14);
    addDecor(lvl, DecorKind::WONDER_SNOWMAN, 18, 14);
    addPresentLine(lvl, 7, 13, 4, 2, 0);
    addEnemy(lvl, EnemyKind::FROST_ZOMBIE, 14, 14, 10, 21);
    addChimney(lvl, 22, 12, 3);
    addEnemy(lvl, EnemyKind::NAUGHTY_KID, 25, 14, 24, 27);

    addWonderBridge(lvl, 30, 14, 7);
    addPresentLine(lvl, 31, 12, 3, 2, 2);
    addEnemy(lvl, EnemyKind::SPOOKY_GHOST, 34, 9, 28, 41);

    addWonderBlock(lvl, 39, 14, 26, 8, VIS_WONDER_BRICK_TOP, VIS_WONDER_BRICK_MID, false);
    addDecor(lvl, DecorKind::WONDER_LIGHTS, 42, 11);
    addDecor(lvl, DecorKind::WONDER_CRATE, 41, 13);
    addEnemy(lvl, EnemyKind::CRAZY_DOLL, 46, 13, 42, 52);
    addPopSpikes(lvl, 53, 13, 3);
    addEnemy(lvl, EnemyKind::EMBER_WHEEL, 58, 13, 56, 63);
    addSpring(lvl, 62, 13);
    addWonderBridge(lvl, 50, 9, 9);
    addPickup(lvl, PickupKind::TRIPLE_SHOT, 54, 8);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 52, 10, 52, 52);

    addWonderBlock(lvl, 68, 11, 24, 11, VIS_WONDER_COBBLE_TOP, VIS_WONDER_COBBLE_MID, true);
    addDecor(lvl, DecorKind::WONDER_STOCKING, 70, 10);
    addDecor(lvl, DecorKind::WONDER_LANTERN, 75, 9);
    addPickup(lvl, PickupKind::WREATH_CHECKPOINT, 72, 10);
    addEnemy(lvl, EnemyKind::ELF_GUNNER, 79, 10, 74, 84);
    addChimney(lvl, 86, 8, 3);
    addEnemy(lvl, EnemyKind::BOMB_PRESENT, 89, 10, 88, 91);

    addMovingPlatform(lvl, 95, 12, 108, 10, 4, 58.0f);
    addEnemy(lvl, EnemyKind::FROST_WRAITH, 102, 7, 94, 112);
    addPresentArc(lvl, 98, 9, 4, 2);

    addWonderBlock(lvl, 112, 13, 30, 9, VIS_WONDER_BRICK_TOP, VIS_WONDER_BRICK_MID, false);
    addDecor(lvl, DecorKind::WONDER_SNOWMAN, 115, 12);
    addDecor(lvl, DecorKind::WONDER_FENCE, 121, 12);
    addEnemy(lvl, EnemyKind::FLAME_JET, 118, 12, 118, 118);
    addEnemy(lvl, EnemyKind::JACK_TOY, 125, 12, 120, 131);
    addEnemy(lvl, EnemyKind::SPIN_SAW, 132, 9, 122, 140);
    addPickup(lvl, PickupKind::MAGNET_BELL, 134, 12);
    addChimney(lvl, 137, 10, 3);
    addEnemy(lvl, EnemyKind::NAUGHTY_KID, 135, 12, 133, 136);

    addCrumble(lvl, 145, 13, 4);
    addCrumble(lvl, 152, 12, 4);
    addEnemy(lvl, EnemyKind::SPOOKY_GHOST, 149, 8, 142, 158);
    addPickup(lvl, PickupKind::STAR, 153, 9);

    addWonderBlock(lvl, 159, 14, 30, 8, VIS_WONDER_COBBLE_TOP, VIS_WONDER_COBBLE_MID, true);
    addPickup(lvl, PickupKind::WREATH_CHECKPOINT, 161, 13);
    addDecor(lvl, DecorKind::WONDER_LANTERN, 164, 12);
    addDecor(lvl, DecorKind::WONDER_LIGHTS, 170, 11);
    addEnemy(lvl, EnemyKind::FROST_ZOMBIE, 168, 13, 163, 173);
    addPopSpikes(lvl, 174, 13, 3);
    addEnemy(lvl, EnemyKind::CRAZY_DOLL, 180, 13, 177, 185);
    addPickup(lvl, PickupKind::COCOA, 186, 13);

    addWonderBlock(lvl, 192, 13, 33, 9, VIS_WONDER_BRICK_TOP, VIS_WONDER_BRICK_MID, false);
    addEnemy(lvl, EnemyKind::FLAME_JET, 195, 12, 195, 195);
    addEnemy(lvl, EnemyKind::ELF_GUNNER, 200, 12, 197, 205);
    addEnemy(lvl, EnemyKind::EMBER_WHEEL, 208, 12, 204, 212);
    addChimney(lvl, 213, 10, 3);
    addPresentLine(lvl, 201, 10, 5, 2, 3);
    addDecor(lvl, DecorKind::WONDER_SNOWMAN, 218, 12);

    lvl.startX = 3 * TILE_SIZE;
    lvl.startY = 14 * TILE_SIZE;
    lvl.exitX = 220 * TILE_SIZE;
    lvl.exitY = 12 * TILE_SIZE;
    return lvl;
}

LevelDef makeLevel18() {
    LevelDef lvl;
    lvl.id = 25;
    lvl.worldName = "WORLD 7: WINTER WONDERLAND";
    lvl.levelName = "7-2 CRYSTAL & CLOCKWORK";
    lvl.subtitle = "Master slick crystal glaciers & enchanted conveyor gears!";
    lvl.biome = BiomeId::WONDERLAND;
    lvl.mode = LevelMode::PLATFORM;
    lvl.bgm = BgmId::WORKSHOP;
    initEmpty(lvl, 235, 24);

    addWonderBlock(lvl, 0, 16, 24, 8, VIS_WONDER_ICE_TOP, VIS_WONDER_ICE_CRACK, true);
    addDecor(lvl, DecorKind::WONDER_SIGN, 4, 15);
    addPresentLine(lvl, 7, 14, 4, 2, 0);
    addEnemy(lvl, EnemyKind::PENGUIN_SLIDE, 13, 15, 7, 21);
    addChimney(lvl, 21, 13, 3);

    addWonderConveyor(lvl, 26, 15, 12, false);
    addEnemy(lvl, EnemyKind::SPIN_SAW, 32, 13, 27, 36);
    addPresentLine(lvl, 28, 13, 4, 2, 2);

    addWonderBlock(lvl, 40, 15, 28, 9, VIS_WONDER_GEAR_TOP, VIS_WONDER_GEAR_MID, false);
    addDecor(lvl, DecorKind::WONDER_CRATE, 42, 14);
    addDecor(lvl, DecorKind::WONDER_STOCKING, 45, 14);
    addEnemy(lvl, EnemyKind::AMBUSH_IMP, 48, 14, 43, 53);
    addEnemy(lvl, EnemyKind::FLAME_JET, 54, 14, 54, 54);
    addEnemy(lvl, EnemyKind::FLAME_JET, 58, 14, 58, 58);
    addEnemy(lvl, EnemyKind::CRAZY_DOLL, 62, 14, 59, 66);
    addSpring(lvl, 66, 14);

    addWonderBridge(lvl, 70, 10, 10);
    addEnemy(lvl, EnemyKind::SPOOKY_GHOST, 75, 6, 68, 82);
    addPickup(lvl, PickupKind::STAR, 74, 8);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 72, 11, 72, 72);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 77, 11, 77, 77);

    addWonderBlock(lvl, 83, 13, 26, 11, VIS_WONDER_ICE_TOP, VIS_WONDER_ICE_CRACK, true);
    addPickup(lvl, PickupKind::WREATH_CHECKPOINT, 85, 12);
    addDecor(lvl, DecorKind::WONDER_LANTERN, 88, 11);
    addEnemy(lvl, EnemyKind::FROST_ZOMBIE, 92, 12, 87, 96);
    addSpikes(lvl, 97, 12, 3);
    addEnemy(lvl, EnemyKind::NAUGHTY_KID, 103, 12, 100, 107);
    addChimney(lvl, 106, 10, 3);

    addMovingPlatform(lvl, 112, 13, 126, 10, 4, 66.0f);
    addEnemy(lvl, EnemyKind::NIGHT_BIRD, 119, 8, 111, 128);

    addWonderBlock(lvl, 130, 12, 32, 12, VIS_WONDER_GEAR_TOP, VIS_WONDER_GEAR_MID, false);
    addWonderConveyor(lvl, 134, 11, 10, true);
    addEnemy(lvl, EnemyKind::BOMB_PRESENT, 139, 10, 135, 143);
    addPopSpikes(lvl, 146, 11, 3);
    addEnemy(lvl, EnemyKind::EMBER_WHEEL, 152, 11, 149, 157);
    addPickup(lvl, PickupKind::TRIPLE_SHOT, 158, 11);
    addChimney(lvl, 159, 9, 3);

    addCrumble(lvl, 165, 12, 4);
    addCrumble(lvl, 172, 14, 4);
    addEnemy(lvl, EnemyKind::FROST_WRAITH, 168, 8, 163, 178);
    addPickup(lvl, PickupKind::COCOA, 173, 12);

    addWonderBlock(lvl, 179, 15, 24, 9, VIS_WONDER_ICE_TOP, VIS_WONDER_ICE_CRACK, true);
    addPickup(lvl, PickupKind::WREATH_CHECKPOINT, 181, 14);
    addDecor(lvl, DecorKind::WONDER_SNOWMAN, 184, 14);
    addEnemy(lvl, EnemyKind::ELF_GUNNER, 188, 14, 184, 193);
    addEnemy(lvl, EnemyKind::JACK_TOY, 196, 14, 194, 201);
    addPresentLine(lvl, 185, 12, 4, 2, 4);

    addWonderBlock(lvl, 206, 13, 29, 11, VIS_WONDER_COBBLE_TOP, VIS_WONDER_COBBLE_MID, false);
    addDecor(lvl, DecorKind::WONDER_LIGHTS, 209, 10);
    addDecor(lvl, DecorKind::WONDER_LANTERN, 214, 11);
    addEnemy(lvl, EnemyKind::FLAME_JET, 211, 12, 211, 211);
    addEnemy(lvl, EnemyKind::CRAZY_DOLL, 218, 12, 214, 224);
    addEnemy(lvl, EnemyKind::SPOOKY_GHOST, 222, 8, 210, 229);
    addChimney(lvl, 226, 10, 3);
    addPresentLine(lvl, 213, 10, 4, 2, 1);

    lvl.startX = 3 * TILE_SIZE;
    lvl.startY = 15 * TILE_SIZE;
    lvl.exitX = 230 * TILE_SIZE;
    lvl.exitY = 12 * TILE_SIZE;
    return lvl;
}

LevelDef makeSleighAurora() {
    LevelDef lvl;
    lvl.id = 26;
    lvl.worldName = "WORLD 7: WINTER WONDERLAND";
    lvl.levelName = "7-3 AURORA EXPRESS";
    lvl.subtitle = "Soar across suspended village bridges & ghost skies!";
    lvl.biome = BiomeId::WONDERLAND;
    lvl.mode = LevelMode::SLEIGH;
    lvl.bgm = BgmId::WORKSHOP;
    lvl.scrollSpeed = 212.0f;
    lvl.sleighLengthPx = 315 * TILE_SIZE;
    initEmpty(lvl, 315, 17);

    addWonderBlock(lvl, 0, 14, 315, 3, VIS_WONDER_COBBLE_TOP, VIS_WONDER_COBBLE_MID, false);

    addWonderBridge(lvl, 26, 7, 14);
    addEnemy(lvl, EnemyKind::SNOW_GOBLIN, 32, 6, 27, 38);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 31, 8, 31, 31);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 36, 8, 36, 36);
    addDecor(lvl, DecorKind::WONDER_LIGHTS, 28, 8);

    addWonderBlock(lvl, 58, 9, 14, 5, VIS_WONDER_BRICK_TOP, VIS_WONDER_BRICK_MID, false);
    addChimney(lvl, 64, 6, 3);
    addDecor(lvl, DecorKind::WONDER_LANTERN, 60, 7);

    addWonderBlock(lvl, 88, 0, 18, 5, VIS_WONDER_ICE_TOP, VIS_WONDER_ICE_CRACK, false);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 92, 5, 92, 92);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 102, 5, 102, 102);
    addFireHazard(lvl, 92, 13, 8);
    addPickup(lvl, PickupKind::TRIPLE_SHOT, 97, 8);

    addWonderBridge(lvl, 122, 6, 16);
    addEnemy(lvl, EnemyKind::ELF_COMMANDO, 130, 5, 123, 136);
    addPickup(lvl, PickupKind::STAR, 130, 10);

    addWonderBlock(lvl, 152, 8, 12, 6, VIS_WONDER_GEAR_TOP, VIS_WONDER_GEAR_MID, false);
    addPopSpikes(lvl, 154, 7, 8);
    addDecor(lvl, DecorKind::WONDER_FENCE, 155, 7);

    addWonderBlock(lvl, 182, 0, 18, 6, VIS_WONDER_COBBLE_TOP, VIS_WONDER_COBBLE_MID, false);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 186, 6, 186, 186);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 195, 6, 195, 195);
    addSpikes(lvl, 186, 13, 8);
    addPickup(lvl, PickupKind::MAGNET_BELL, 190, 9);

    addWonderBridge(lvl, 214, 9, 16);
    addEnemy(lvl, EnemyKind::SNOW_GOBLIN, 222, 8, 215, 228);
    addPickup(lvl, PickupKind::COCOA, 222, 4);

    addWonderBlock(lvl, 246, 0, 14, 5, VIS_WONDER_ICE_TOP, VIS_WONDER_ICE_CRACK, false);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 250, 5, 250, 250);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 256, 5, 256, 256);
    addFireHazard(lvl, 248, 13, 8);
    addPickup(lvl, PickupKind::STAR, 272, 6);

    int chimXs[] = {20, 48, 78, 114, 144, 174, 206, 238, 266, 286};
    for (int cx : chimXs) {
        addChimney(lvl, cx, 11, 3);
    }

    addEnemy(lvl, EnemyKind::FLAME_JET, 52, 13, 52, 52);
    addEnemy(lvl, EnemyKind::FLAME_JET, 118, 13, 118, 118);
    addEnemy(lvl, EnemyKind::FLAME_JET, 170, 13, 170, 170);
    addEnemy(lvl, EnemyKind::FLAME_JET, 234, 13, 234, 234);
    addEnemy(lvl, EnemyKind::SPIN_SAW, 78, 5, 73, 86);
    addEnemy(lvl, EnemyKind::SPIN_SAW, 144, 6, 139, 150);
    addEnemy(lvl, EnemyKind::SPIN_SAW, 206, 7, 201, 212);
    addEnemy(lvl, EnemyKind::SPIN_SAW, 264, 6, 260, 270);
    addEnemy(lvl, EnemyKind::CLOWN_BOX, 62, 8, 59, 63);
    addEnemy(lvl, EnemyKind::BOMB_PRESENT, 112, 8, 108, 116);
    addEnemy(lvl, EnemyKind::BOMB_PRESENT, 178, 7, 173, 181);
    addEnemy(lvl, EnemyKind::BOMB_PRESENT, 242, 7, 238, 245);

    int flyXs[] = {18, 42, 74, 108, 139, 168, 202, 232, 262, 278, 290};
    int flyYs[] = {5, 6, 4, 8, 8, 5, 7, 5, 8, 5, 6};
    for (int i = 0; i < 11; ++i) {
        EnemyKind k = (i % 4 == 0) ? EnemyKind::ICE_MAGE :
                      ((i % 4 == 1) ? EnemyKind::SPOOKY_GHOST :
                      ((i % 4 == 2) ? EnemyKind::FROST_WRAITH : EnemyKind::SNOWFLAKE_FLY));
        addEnemy(lvl, k, flyXs[i], flyYs[i], flyXs[i] - 4, flyXs[i] + 4);
    }

    for (int x = 16; x < 288; x += 28) {
        addAirPresentLine(lvl, x, 5 + ((x / 28) % 2) * 4, 3, 2, x);
    }

    lvl.startX = 5 * TILE_SIZE;
    lvl.startY = 6 * TILE_SIZE;
    lvl.exitX = 300 * TILE_SIZE;
    lvl.exitY = 6 * TILE_SIZE;
    return lvl;
}

LevelDef makeBossWonderland() {
    LevelDef lvl;
    lvl.id = 27;
    lvl.worldName = "WORLD 7: WINTER WONDERLAND";
    lvl.levelName = "7-4 FROST EMPRESS";
    lvl.subtitle = "Wonderland Terrace! Dodge ice spikes & goblins!";
    lvl.biome = BiomeId::WONDERLAND;
    lvl.mode = LevelMode::BOSS;
    lvl.bgm = BgmId::FINALE;
    initEmpty(lvl, 30, 17);

    addWonderBlock(lvl, 0, 14, 30, 3, VIS_WONDER_COBBLE_TOP, VIS_WONDER_COBBLE_MID, false);
    addWonderBlock(lvl, 0, 0, 1, 14, VIS_WONDER_BRICK_MID, VIS_WONDER_BRICK_MID, false);
    addWonderBlock(lvl, 29, 0, 1, 14, VIS_WONDER_BRICK_MID, VIS_WONDER_BRICK_MID, false);

    addWonderBlock(lvl, 6, 11, 7, 3, VIS_WONDER_BRICK_TOP, VIS_WONDER_BRICK_MID, false);
    addWonderBlock(lvl, 19, 9, 8, 2, VIS_WONDER_GEAR_TOP, VIS_WONDER_GEAR_MID, false);
    addWonderBridge(lvl, 3, 6, 6);
    addPopSpikes(lvl, 14, 13, 5);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 23, 11, 23, 23);
    addEnemy(lvl, EnemyKind::SNOW_GOBLIN, 9, 10, 6, 12);

    addDecor(lvl, DecorKind::WONDER_LANTERN, 1, 12);
    addDecor(lvl, DecorKind::WONDER_SNOWMAN, 13, 13);
    addDecor(lvl, DecorKind::WONDER_LIGHTS, 19, 8);

    addSpring(lvl, 4, 13);
    addSpring(lvl, 17, 13);
    addPickup(lvl, PickupKind::STAR, 5, 5);
    addPickup(lvl, PickupKind::TRIPLE_SHOT, 22, 8);

    addEnemy(lvl, EnemyKind::BOSS_BLIZZARD, 20, 5, 3, 25);

    lvl.startX = 2 * TILE_SIZE;
    lvl.startY = 13 * TILE_SIZE;
    lvl.exitX = 26 * TILE_SIZE;
    lvl.exitY = 13 * TILE_SIZE;
    return lvl;
}

LevelDef makeLevel19() {
    LevelDef lvl;
    lvl.id = 28;
    lvl.worldName = "WORLD 8: OBSIDIAN BASTION";
    lvl.levelName = "8-1 OBSIDIAN CAVERNS";
    lvl.subtitle = "Starlight veins, ore conveyors & snow goblins!";
    lvl.biome = BiomeId::OBSIDIAN;
    lvl.mode = LevelMode::PLATFORM;
    lvl.bgm = BgmId::WORKSHOP;
    initEmpty(lvl, 225, 24);

    addObsBlock(lvl, 0, 17, 28, 7, VIS_OBS_ROCK_TOP, VIS_OBS_ROCK_MID, false);
    addDecor(lvl, DecorKind::OBS_CRYSTAL, 4, 16);
    addDecor(lvl, DecorKind::OBS_CRATES, 7, 15);
    addDecor(lvl, DecorKind::OBS_LANTERN, 12, 15);
    addPresentLine(lvl, 8, 14, 4, 2, 0);
    addEnemy(lvl, EnemyKind::SNOW_GOBLIN, 16, 16, 10, 21);
    addChimney(lvl, 23, 14, 3);

    addObsBridge(lvl, 30, 14, 8);
    addObsConveyor(lvl, 40, 15, 12, false);
    addEnemy(lvl, EnemyKind::CLOWN_BOX, 46, 14, 41, 50);
    addEnemy(lvl, EnemyKind::ICE_MAGE, 44, 9, 32, 54);
    addPresentLine(lvl, 41, 13, 4, 2, 2);

    addObsBlock(lvl, 55, 13, 26, 11, VIS_OBS_GOLD_TOP, VIS_OBS_GOLD_MID, false);
    addObsBlock(lvl, 62, 5, 14, 2, VIS_OBS_ROCK_MID, VIS_OBS_ROCK_MID, false);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 66, 7, 66, 66);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 72, 7, 72, 72);
    addEnemy(lvl, EnemyKind::ELF_COMMANDO, 68, 12, 60, 76);
    addObsSpikes(lvl, 57, 12, 3);
    addPickup(lvl, PickupKind::TRIPLE_SHOT, 69, 4);
    addSpring(lvl, 78, 12);

    addMovingPlatform(lvl, 84, 12, 96, 10, 4, 62.0f);
    addEnemy(lvl, EnemyKind::SPOOKY_GHOST, 90, 7, 82, 99);

    addObsBlock(lvl, 99, 12, 28, 12, VIS_OBS_ROCK_TOP, VIS_OBS_ROCK_MID, true);
    addPickup(lvl, PickupKind::WREATH_CHECKPOINT, 101, 11);
    addDecor(lvl, DecorKind::OBS_GATE, 101, 11);
    addDecor(lvl, DecorKind::OBS_LADDER, 106, 10);
    addEnemy(lvl, EnemyKind::FLAME_JET, 110, 11, 110, 110);
    addEnemy(lvl, EnemyKind::EMBER_WHEEL, 116, 11, 112, 121);
    addChimney(lvl, 122, 9, 3);
    addPickup(lvl, PickupKind::COCOA, 119, 11);

    addCrumble(lvl, 130, 13, 4);
    addCrumble(lvl, 137, 15, 4);
    addCrumble(lvl, 144, 13, 4);
    addEnemy(lvl, EnemyKind::ICE_MAGE, 138, 9, 128, 149);
    addPickup(lvl, PickupKind::STAR, 138, 13);

    addObsBlock(lvl, 151, 14, 30, 10, VIS_OBS_GOLD_TOP, VIS_OBS_GOLD_MID, false);
    addDecor(lvl, DecorKind::OBS_CRYSTAL, 154, 13);
    addEnemy(lvl, EnemyKind::SNOW_GOBLIN, 160, 13, 155, 166);
    addPopSpikes(lvl, 168, 13, 3);
    addEnemy(lvl, EnemyKind::ELF_COMMANDO, 174, 13, 171, 179);
    addChimney(lvl, 177, 11, 3);

    addObsBlock(lvl, 184, 15, 41, 9, VIS_OBS_ROCK_TOP, VIS_OBS_ROCK_MID, false);
    addPickup(lvl, PickupKind::WREATH_CHECKPOINT, 186, 14);
    addObsConveyor(lvl, 192, 15, 10, true);
    addEnemy(lvl, EnemyKind::CLOWN_BOX, 197, 14, 192, 202);
    addEnemy(lvl, EnemyKind::SPIN_SAW, 200, 11, 189, 210);
    addEnemy(lvl, EnemyKind::ICE_MAGE, 208, 9, 196, 218);
    addChimney(lvl, 212, 12, 3);
    addPresentLine(lvl, 194, 12, 5, 2, 3);

    lvl.startX = 3 * TILE_SIZE;
    lvl.startY = 16 * TILE_SIZE;
    lvl.exitX = 220 * TILE_SIZE;
    lvl.exitY = 14 * TILE_SIZE;
    return lvl;
}

LevelDef makeLevel20() {
    LevelDef lvl;
    lvl.id = 29;
    lvl.worldName = "WORLD 8: OBSIDIAN BASTION";
    lvl.levelName = "8-2 BASTION BATTLEMENTS";
    lvl.subtitle = "Storm the frosted ramparts & commandos!";
    lvl.biome = BiomeId::OBSIDIAN;
    lvl.mode = LevelMode::PLATFORM;
    lvl.bgm = BgmId::VILLAGE;
    initEmpty(lvl, 232, 26);

    addObsBlock(lvl, 0, 19, 30, 7, VIS_OBS_BRICK_TOP, VIS_OBS_BRICK_MID, false);
    addDecor(lvl, DecorKind::OBS_BATTLEMENT, 4, 18);
    addDecor(lvl, DecorKind::OBS_GATE, 2, 18);
    addDecor(lvl, DecorKind::OBS_LANTERN, 12, 17);
    addEnemy(lvl, EnemyKind::ELF_COMMANDO, 16, 18, 10, 22);
    addChimney(lvl, 24, 16, 3);
    addPresentLine(lvl, 8, 17, 4, 2, 0);

    addMovingPlatform(lvl, 33, 18, 33, 11, 4, 58.0f);
    addObsBlock(lvl, 38, 12, 26, 14, VIS_OBS_BRICK_TOP, VIS_OBS_BRICK_MID, false);
    addDecor(lvl, DecorKind::OBS_CHAIN, 44, 6);
    addDecor(lvl, DecorKind::OBS_BATTLEMENT, 48, 11);
    addEnemy(lvl, EnemyKind::FLAME_JET, 45, 11, 45, 45);
    addEnemy(lvl, EnemyKind::ICE_MAGE, 52, 7, 40, 62);
    addEnemy(lvl, EnemyKind::CLOWN_BOX, 56, 11, 50, 61);
    addPickup(lvl, PickupKind::MAGNET_BELL, 59, 10);

    addObsBridge(lvl, 67, 11, 10);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 70, 12, 70, 70);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 73, 12, 73, 73);
    addPresentLine(lvl, 68, 9, 4, 2, 2);

    addObsBlock(lvl, 80, 14, 30, 12, VIS_OBS_RUNE, VIS_OBS_BRICK_MID, true);
    addPickup(lvl, PickupKind::WREATH_CHECKPOINT, 82, 13);
    addObsSpikes(lvl, 88, 13, 3);
    addEnemy(lvl, EnemyKind::ELF_COMMANDO, 95, 13, 91, 100);
    addEnemy(lvl, EnemyKind::SNOW_GOBLIN, 104, 13, 101, 108);
    addChimney(lvl, 106, 11, 3);
    addSpring(lvl, 108, 13);

    addObsBlock(lvl, 113, 8, 22, 18, VIS_OBS_SCAFFOLD, VIS_OBS_BRICK_MID, false);
    addDecor(lvl, DecorKind::OBS_CRATES, 116, 6);
    addEnemy(lvl, EnemyKind::SPIN_SAW, 123, 5, 114, 133);
    addEnemy(lvl, EnemyKind::FROST_WRAITH, 124, 4, 112, 135);
    addPickup(lvl, PickupKind::STAR, 126, 6);

    addCrumble(lvl, 138, 10, 4);
    addCrumble(lvl, 145, 13, 4);
    addCrumble(lvl, 152, 15, 4);
    addEnemy(lvl, EnemyKind::SPOOKY_GHOST, 146, 8, 136, 157);
    addPickup(lvl, PickupKind::TRIPLE_SHOT, 146, 11);

    addObsBlock(lvl, 158, 16, 34, 10, VIS_OBS_BRICK_TOP, VIS_OBS_BRICK_MID, false);
    addPickup(lvl, PickupKind::WREATH_CHECKPOINT, 160, 15);
    addDecor(lvl, DecorKind::OBS_LANTERN, 166, 14);
    addObsConveyor(lvl, 169, 16, 10, true);
    addEnemy(lvl, EnemyKind::CLOWN_BOX, 174, 15, 169, 179);
    addEnemy(lvl, EnemyKind::FLAME_JET, 181, 15, 181, 181);
    addChimney(lvl, 186, 13, 3);
    addPickup(lvl, PickupKind::COCOA, 184, 15);

    addObsBlock(lvl, 195, 14, 37, 12, VIS_OBS_GOLD_TOP, VIS_OBS_ROCK_MID, false);
    addDecor(lvl, DecorKind::OBS_GATE, 224, 13);
    addDecor(lvl, DecorKind::OBS_CRYSTAL, 200, 13);
    addEnemy(lvl, EnemyKind::ICE_MAGE, 206, 9, 196, 220);
    addEnemy(lvl, EnemyKind::ELF_COMMANDO, 209, 13, 202, 217);
    addPopSpikes(lvl, 218, 13, 3);
    addPresentLine(lvl, 202, 11, 5, 2, 1);

    lvl.startX = 3 * TILE_SIZE;
    lvl.startY = 18 * TILE_SIZE;
    lvl.exitX = 226 * TILE_SIZE;
    lvl.exitY = 13 * TILE_SIZE;
    return lvl;
}

LevelDef makeSleighObsidian() {
    LevelDef lvl;
    lvl.id = 30;
    lvl.worldName = "WORLD 8: OBSIDIAN BASTION";
    lvl.levelName = "8-3 OBSIDIAN SLEIGH";
    lvl.subtitle = "Final Sleigh Run through Bastion & Chasm!";
    lvl.biome = BiomeId::OBSIDIAN;
    lvl.mode = LevelMode::SLEIGH;
    lvl.bgm = BgmId::FINALE;
    lvl.scrollSpeed = 222.0f;
    lvl.sleighLengthPx = 325 * TILE_SIZE;
    initEmpty(lvl, 325, 17);

    addObsBlock(lvl, 0, 14, 325, 3, VIS_OBS_BRICK_TOP, VIS_OBS_BRICK_MID, false);
    addDecor(lvl, DecorKind::OBS_BATTLEMENT, 8, 13);

    addObsBlock(lvl, 26, 0, 14, 5, VIS_OBS_RUNE, VIS_OBS_BRICK_MID, false);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 30, 5, 30, 30);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 36, 5, 36, 36);
    addObsSpikes(lvl, 28, 13, 8);

    addObsBridge(lvl, 56, 7, 14);
    addEnemy(lvl, EnemyKind::ELF_COMMANDO, 63, 6, 57, 68);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 60, 8, 60, 60);
    addPickup(lvl, PickupKind::TRIPLE_SHOT, 62, 4);

    addObsBlock(lvl, 86, 0, 18, 6, VIS_OBS_ROCK_TOP, VIS_OBS_ROCK_MID, false);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 90, 6, 90, 90);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 99, 6, 99, 99);
    addFireHazard(lvl, 90, 13, 8);
    addPickup(lvl, PickupKind::STAR, 95, 9);

    addObsBlock(lvl, 118, 9, 14, 5, VIS_OBS_GOLD_TOP, VIS_OBS_GOLD_MID, false);
    addEnemy(lvl, EnemyKind::SNOW_GOBLIN, 124, 8, 119, 130);
    addDecor(lvl, DecorKind::OBS_CRYSTAL, 120, 8);

    addObsBlock(lvl, 148, 0, 12, 4, VIS_OBS_BRICK_MID, VIS_OBS_BRICK_MID, false);
    addObsBlock(lvl, 148, 10, 12, 4, VIS_OBS_BRICK_TOP, VIS_OBS_BRICK_MID, false);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 152, 4, 152, 152);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 157, 4, 157, 157);
    addPickup(lvl, PickupKind::COCOA, 154, 7);

    addObsBlock(lvl, 178, 7, 14, 7, VIS_OBS_RUNE, VIS_OBS_BRICK_MID, false);
    addPopSpikes(lvl, 180, 6, 8);

    addObsBlock(lvl, 208, 0, 18, 6, VIS_OBS_ROCK_TOP, VIS_OBS_ROCK_MID, false);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 212, 6, 212, 212);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 222, 6, 222, 222);
    addObsSpikes(lvl, 212, 13, 8);
    addPickup(lvl, PickupKind::MAGNET_BELL, 217, 9);

    addObsBridge(lvl, 242, 8, 14);
    addEnemy(lvl, EnemyKind::CLOWN_BOX, 249, 7, 243, 254);
    addPickup(lvl, PickupKind::STAR, 266, 5);

    addObsBlock(lvl, 274, 0, 14, 5, VIS_OBS_GOLD_TOP, VIS_OBS_GOLD_MID, false);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 278, 5, 278, 278);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 284, 5, 284, 284);
    addFireHazard(lvl, 276, 13, 8);

    int chimXs[] = {20, 48, 78, 110, 140, 170, 200, 232, 264, 294};
    for (int cx : chimXs) {
        addChimney(lvl, cx, 11, 3);
    }

    addEnemy(lvl, EnemyKind::FLAME_JET, 45, 13, 45, 45);
    addEnemy(lvl, EnemyKind::FLAME_JET, 106, 13, 106, 106);
    addEnemy(lvl, EnemyKind::FLAME_JET, 166, 13, 166, 166);
    addEnemy(lvl, EnemyKind::FLAME_JET, 228, 13, 228, 228);
    addEnemy(lvl, EnemyKind::FLAME_JET, 290, 13, 290, 290);
    addEnemy(lvl, EnemyKind::SPIN_SAW, 52, 5, 47, 55);
    addEnemy(lvl, EnemyKind::SPIN_SAW, 136, 6, 132, 146);
    addEnemy(lvl, EnemyKind::SPIN_SAW, 198, 6, 192, 206);
    addEnemy(lvl, EnemyKind::SPIN_SAW, 260, 5, 256, 270);
    addEnemy(lvl, EnemyKind::BOMB_PRESENT, 74, 6, 70, 78);
    addEnemy(lvl, EnemyKind::BOMB_PRESENT, 164, 7, 160, 168);
    addEnemy(lvl, EnemyKind::BOMB_PRESENT, 236, 7, 232, 240);

    int flyXs[] = {17, 42, 74, 104, 134, 164, 196, 236, 260, 290, 302};
    int flyYs[] = {5, 6, 4, 8, 7, 5, 6, 7, 5, 6, 5};
    for (int i = 0; i < 11; ++i) {
        EnemyKind k = (i % 4 == 0) ? EnemyKind::ICE_MAGE :
                      ((i % 4 == 1) ? EnemyKind::SPOOKY_GHOST :
                      ((i % 4 == 2) ? EnemyKind::FROST_WRAITH : EnemyKind::NIGHT_BIRD));
        addEnemy(lvl, k, flyXs[i], flyYs[i], flyXs[i] - 4, flyXs[i] + 4);
    }

    for (int x = 14; x < 296; x += 26) {
        addAirPresentLine(lvl, x, 5 + ((x / 26) % 2) * 3, 3, 2, x);
    }

    lvl.startX = 5 * TILE_SIZE;
    lvl.startY = 6 * TILE_SIZE;
    lvl.exitX = 310 * TILE_SIZE;
    lvl.exitY = 6 * TILE_SIZE;
    return lvl;
}

LevelDef makeBossPolarOverlord() {
    LevelDef lvl;
    lvl.id = 31;
    lvl.worldName = "WORLD 8: OBSIDIAN BASTION";
    lvl.levelName = "8-4 CROWN OF WINTER";
    lvl.subtitle = "Final Battle! Grab Starlight Stars & stop Polar Overlord!";
    lvl.biome = BiomeId::OBSIDIAN;
    lvl.mode = LevelMode::BOSS;
    lvl.bgm = BgmId::FINALE;
    initEmpty(lvl, 30, 17);

    addObsBlock(lvl, 0, 14, 30, 3, VIS_OBS_BRICK_TOP, VIS_OBS_BRICK_MID, false);
    addObsBlock(lvl, 0, 0, 1, 14, VIS_OBS_RUNE, VIS_OBS_BRICK_MID, false);
    addObsBlock(lvl, 29, 0, 1, 14, VIS_OBS_RUNE, VIS_OBS_BRICK_MID, false);
    addObsBlock(lvl, 2, 0, 5, 1, VIS_OBS_ROCK_MID, VIS_OBS_ROCK_MID, false);
    addObsBlock(lvl, 23, 0, 5, 1, VIS_OBS_ROCK_MID, VIS_OBS_ROCK_MID, false);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 4, 1, 4, 4);
    addEnemy(lvl, EnemyKind::ICICLE_DROP, 25, 1, 25, 25);

    addObsBlock(lvl, 11, 12, 8, 2, VIS_OBS_RUNE, VIS_OBS_GOLD_MID, false);
    addObsBridge(lvl, 2, 9, 5);
    addObsBridge(lvl, 23, 9, 5);
    addObsBridge(lvl, 12, 5, 6);

    addDecor(lvl, DecorKind::OBS_GATE, 13, 11);
    addDecor(lvl, DecorKind::OBS_LANTERN, 1, 12);
    addDecor(lvl, DecorKind::OBS_LANTERN, 28, 12);
    addDecor(lvl, DecorKind::OBS_CRYSTAL, 10, 13);
    addDecor(lvl, DecorKind::OBS_CRYSTAL, 19, 13);

    addEnemy(lvl, EnemyKind::FLAME_JET, 8, 13, 8, 8);
    addEnemy(lvl, EnemyKind::FLAME_JET, 21, 13, 21, 21);
    addEnemy(lvl, EnemyKind::ELF_COMMANDO, 4, 8, 2, 6);
    addEnemy(lvl, EnemyKind::ELF_COMMANDO, 25, 8, 23, 27);

    addSpring(lvl, 1, 13);
    addSpring(lvl, 28, 13);
    addPickup(lvl, PickupKind::STAR, 14, 4);
    addPickup(lvl, PickupKind::MAGNET_BELL, 4, 8);
    addPickup(lvl, PickupKind::TRIPLE_SHOT, 15, 11);

    addEnemy(lvl, EnemyKind::BOSS_OVERLORD, 20, 5, 3, 25);

    lvl.startX = 3 * TILE_SIZE;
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
        case 23: return makeBossCitadel();
        case 24: return makeLevel17();
        case 25: return makeLevel18();
        case 26: return makeSleighAurora();
        case 27: return makeBossWonderland();
        case 28: return makeLevel19();
        case 29: return makeLevel20();
        case 30: return makeSleighObsidian();
        case 31: return makeBossPolarOverlord();
        default: return makeLevel1();
    }
}
