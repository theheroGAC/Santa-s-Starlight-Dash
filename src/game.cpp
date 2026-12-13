#include "game.hpp"
#include "levels.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>

#ifdef __vita__
#include <psp2/ctrl.h>
#include <psp2/io/stat.h>
#include <psp2/libssl.h>
#include <psp2/net/http.h>
#include <psp2/net/net.h>
#include <psp2/net/netctl.h>
#include <psp2/sysmodule.h>
#endif

static float clampf(float v, float lo, float hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

static bool aabbOverlap(float ax, float ay, float aw, float ah, float bx, float by, float bw, float bh) {
    return ax < bx + bw && ax + aw > bx && ay < by + bh && ay + ah > by;
}

static const char* SAVE_DIR_VITA = "ux0:data/SantaStarlightDash";
static const char* SAVE_FILE_VITA = "ux0:data/SantaStarlightDash/save.dat";
static const char* SAVE_FILE_LOCAL = "save.dat";
static const char* GITHUB_RELEASES_LATEST_URL = "https://github.com/theheroGAC/Santa-s-Starlight-Dash/releases/latest";

static int parseVersionTagCode(const std::string& rawTag) {
    size_t i = 0;
    while (i < rawTag.size() && (rawTag[i] == ' ' || rawTag[i] == 'v' || rawTag[i] == 'V')) {
        ++i;
    }
    if (i >= rawTag.size() || rawTag[i] < '0' || rawTag[i] > '9') return 0;
    int major = 0;
    while (i < rawTag.size() && rawTag[i] >= '0' && rawTag[i] <= '9') {
        major = major * 10 + (rawTag[i] - '0');
        ++i;
    }
    int minor = 0;
    if (i < rawTag.size() && rawTag[i] == '.') {
        ++i;
        int digits = 0;
        while (i < rawTag.size() && rawTag[i] >= '0' && rawTag[i] <= '9' && digits < 2) {
            minor = minor * 10 + (rawTag[i] - '0');
            ++digits;
            ++i;
        }
        if (digits == 1) minor *= 10;
    }
    return major * 100 + minor;
}

static std::string extractTagFromLocation(const std::string& text) {
    size_t pos = text.find("/releases/tag/");
    size_t off = 14;
    if (pos == std::string::npos) {
        pos = text.find("/tag/");
        off = 5;
    }
    if (pos == std::string::npos) return "";
    size_t start = pos + off;
    size_t end = start;
    while (end < text.size()) {
        char c = text[end];
        if (c == '\r' || c == '\n' || c == ' ' || c == '"' || c == '\'' || c == '?' || c == '#' || c == '/' || c == '<') {
            break;
        }
        ++end;
    }
    return text.substr(start, end - start);
}

bool Game::init(SDL_Renderer* r) {
    renderer = r;
    if (!assets.loadAll(renderer)) {
        return false;
    }

    for (int i = 0; i < SDL_NumJoysticks(); ++i) {
        if (SDL_IsGameController(i)) {
            controller = SDL_GameControllerOpen(i);
            if (controller) break;
        }
    }
    if (!controller && SDL_NumJoysticks() > 0) {
        joystick = SDL_JoystickOpen(0);
    }

    saveData.magic = 0x534E5437;
    saveData.musicVol = 80;
    saveData.sfxVol = 96;
    saveData.selectedSkin = 0;
    saveData.endlessBestScore = 0;
    saveData.endlessBestDist = 0;
    saveData.totalChimneysLifetime = 0;
    saveData.achievementsMask = 0;
    saveData.lastSeenVersion = 0;
    for (int i = 0; i < NUM_LEVELS; ++i) {
        saveData.levels[i] = LevelProgress{};
    }
    saveData.levels[0].unlocked = true;
    versionNoticeOpen = false;
    upgradedFromVersion = 0;
    loadSave();

    snowBg.resize(70);
    for (size_t i = 0; i < snowBg.size(); ++i) {
        snowBg[i].x = static_cast<float>(std::rand() % VIRTUAL_W);
        snowBg[i].y = static_cast<float>(std::rand() % VIRTUAL_H);
        snowBg[i].vx = -8.0f - static_cast<float>(std::rand() % 14);
        snowBg[i].vy = 18.0f + static_cast<float>(std::rand() % 28);
        snowBg[i].size = (i % 4 == 0) ? 2 : 1;
        snowBg[i].alpha = static_cast<uint8_t>(140 + (i % 5) * 24);
    }

    state = GameState::TITLE;
    assets.playBgm(BgmId::MENU, saveData.musicVol);
    updateMutex = SDL_CreateMutex();
    startOnlineUpdateCheck();
    if (versionNoticeOpen) {
        assets.playSfx(SfxId::POWERUP, saveData.sfxVol);
    }
    return true;
}

void Game::shutdown() {
    updateCancelRequested.store(true);
    if (updateMutex) SDL_LockMutex(updateMutex);
#ifdef __vita__
    if (activeHttpReqId > 0) {
        sceHttpAbortRequest(activeHttpReqId);
        activeHttpReqId = 0;
    }
#endif
    if (updateMutex) SDL_UnlockMutex(updateMutex);
    if (updateThread) {
        SDL_WaitThread(updateThread, nullptr);
        updateThread = nullptr;
    }
    if (updateMutex) {
        SDL_DestroyMutex(updateMutex);
        updateMutex = nullptr;
    }
    writeSave();
    if (controller) {
        SDL_GameControllerClose(controller);
        controller = nullptr;
    }
    if (joystick) {
        SDL_JoystickClose(joystick);
        joystick = nullptr;
    }
    assets.unloadAll();
}

void Game::loadSave() {
    FILE* f = std::fopen(SAVE_FILE_VITA, "rb");
    if (!f) {
        f = std::fopen(SAVE_FILE_LOCAL, "rb");
    }
    if (!f) {
        upgradedFromVersion = 0;
        return;
    }
    int magic = 0;
    if (std::fread(&magic, sizeof(int), 1, f) == 1) {
        std::rewind(f);
        if (magic == 0x534E5437) {
            SaveData loaded;
            if (std::fread(&loaded, sizeof(SaveData), 1, f) == 1) {
                saveData = loaded;
                upgradedFromVersion = saveData.lastSeenVersion;
                saveData.lastSeenVersion = CURRENT_GAME_VERSION;
            }
        } else if (magic == 0x534E5436) {
            struct LegacySaveV6 {
                int magic;
                int musicVol;
                int sfxVol;
                int selectedSkin;
                int endlessBestScore;
                int endlessBestDist;
                int totalChimneysLifetime;
                uint32_t achievementsMask;
                LevelProgress levels[32];
            };
            LegacySaveV6 old6{};
            if (std::fread(&old6, sizeof(LegacySaveV6), 1, f) == 1) {
                saveData.magic = 0x534E5437;
                saveData.musicVol = old6.musicVol;
                saveData.sfxVol = old6.sfxVol;
                saveData.selectedSkin = old6.selectedSkin;
                saveData.endlessBestScore = old6.endlessBestScore;
                saveData.endlessBestDist = old6.endlessBestDist;
                saveData.totalChimneysLifetime = old6.totalChimneysLifetime;
                saveData.achievementsMask = old6.achievementsMask;
                saveData.lastSeenVersion = CURRENT_GAME_VERSION;
                for (int i = 0; i < 32; ++i) {
                    saveData.levels[i] = old6.levels[i];
                }
                upgradedFromVersion = 101;
            }
        } else if (magic == 0x534E5435) {
            struct LegacySaveV5 {
                int magic;
                int musicVol;
                int sfxVol;
                int selectedSkin;
                int endlessBestScore;
                int endlessBestDist;
                int totalChimneysLifetime;
                uint32_t achievementsMask;
                LevelProgress levels[28];
            };
            LegacySaveV5 old5{};
            if (std::fread(&old5, sizeof(LegacySaveV5), 1, f) == 1) {
                saveData.magic = 0x534E5437;
                saveData.musicVol = old5.musicVol;
                saveData.sfxVol = old5.sfxVol;
                saveData.selectedSkin = old5.selectedSkin;
                saveData.endlessBestScore = old5.endlessBestScore;
                saveData.endlessBestDist = old5.endlessBestDist;
                saveData.totalChimneysLifetime = old5.totalChimneysLifetime;
                saveData.achievementsMask = old5.achievementsMask;
                saveData.lastSeenVersion = CURRENT_GAME_VERSION;
                for (int i = 0; i < 28; ++i) {
                    saveData.levels[i] = old5.levels[i];
                }
                if (saveData.levels[27].cleared) saveData.levels[28].unlocked = true;
                upgradedFromVersion = 101;
            }
        } else if (magic == 0x534E5434) {
            struct LegacySaveV4 {
                int magic;
                int musicVol;
                int sfxVol;
                int selectedSkin;
                int endlessBestScore;
                int endlessBestDist;
                int totalChimneysLifetime;
                uint32_t achievementsMask;
                LevelProgress levels[24];
            };
            LegacySaveV4 old4{};
            if (std::fread(&old4, sizeof(LegacySaveV4), 1, f) == 1) {
                saveData.magic = 0x534E5437;
                saveData.musicVol = old4.musicVol;
                saveData.sfxVol = old4.sfxVol;
                saveData.selectedSkin = old4.selectedSkin;
                saveData.endlessBestScore = old4.endlessBestScore;
                saveData.endlessBestDist = old4.endlessBestDist;
                saveData.totalChimneysLifetime = old4.totalChimneysLifetime;
                saveData.achievementsMask = old4.achievementsMask;
                saveData.lastSeenVersion = CURRENT_GAME_VERSION;
                for (int i = 0; i < 24; ++i) {
                    saveData.levels[i] = old4.levels[i];
                }
                if (saveData.levels[23].cleared) saveData.levels[24].unlocked = true;
                upgradedFromVersion = 101;
            }
        } else if (magic == 0x534E5433) {
            struct LegacySaveV3 {
                int magic;
                int musicVol;
                int sfxVol;
                int selectedSkin;
                int endlessBestScore;
                int endlessBestDist;
                int totalChimneysLifetime;
                uint32_t achievementsMask;
                LevelProgress levels[16];
            };
            LegacySaveV3 old3{};
            if (std::fread(&old3, sizeof(LegacySaveV3), 1, f) == 1) {
                saveData.magic = 0x534E5437;
                saveData.musicVol = old3.musicVol;
                saveData.sfxVol = old3.sfxVol;
                saveData.selectedSkin = old3.selectedSkin;
                saveData.endlessBestScore = old3.endlessBestScore;
                saveData.endlessBestDist = old3.endlessBestDist;
                saveData.totalChimneysLifetime = old3.totalChimneysLifetime;
                saveData.achievementsMask = old3.achievementsMask;
                saveData.lastSeenVersion = CURRENT_GAME_VERSION;
                for (int i = 0; i < 16; ++i) {
                    saveData.levels[i] = old3.levels[i];
                }
                if (saveData.levels[15].cleared) saveData.levels[16].unlocked = true;
                upgradedFromVersion = 100;
            }
        } else if (magic == 0x534E5432) {
            struct LegacySaveV2 {
                int magic;
                int musicVol;
                int sfxVol;
                LevelProgress levels[14];
            };
            LegacySaveV2 old2{};
            if (std::fread(&old2, sizeof(LegacySaveV2), 1, f) == 1) {
                saveData.magic = 0x534E5437;
                saveData.musicVol = old2.musicVol;
                saveData.sfxVol = old2.sfxVol;
                saveData.lastSeenVersion = CURRENT_GAME_VERSION;
                const int mapIdx[14] = {0, 1, 2, 3, 4, 5, 6, 8, 9, 10, 12, 13, 14, 15};
                for (int i = 0; i < 14; ++i) {
                    saveData.levels[mapIdx[i]] = old2.levels[i];
                }
                if (saveData.levels[8].unlocked) saveData.levels[7].unlocked = true;
                if (saveData.levels[12].unlocked) saveData.levels[11].unlocked = true;
                if (saveData.levels[15].cleared) saveData.levels[16].unlocked = true;
                upgradedFromVersion = 100;
            }
        } else if (magic == 0x534E5431) {
            struct LegacySaveV1 {
                int magic;
                int musicVol;
                int sfxVol;
                LevelProgress levels[10];
            };
            LegacySaveV1 oldSave{};
            if (std::fread(&oldSave, sizeof(LegacySaveV1), 1, f) == 1) {
                saveData.magic = 0x534E5437;
                saveData.musicVol = oldSave.musicVol;
                saveData.sfxVol = oldSave.sfxVol;
                saveData.lastSeenVersion = CURRENT_GAME_VERSION;
                const int mapIdx[10] = {0, 1, 2, 3, 4, 5, 8, 9, 12, 15};
                for (int i = 0; i < 10; ++i) {
                    saveData.levels[mapIdx[i]] = oldSave.levels[i];
                }
                if (saveData.levels[8].unlocked) {
                    saveData.levels[6].unlocked = true;
                    saveData.levels[7].unlocked = true;
                }
                if (saveData.levels[12].unlocked) {
                    saveData.levels[10].unlocked = true;
                    saveData.levels[11].unlocked = true;
                }
                if (saveData.levels[15].unlocked) {
                    saveData.levels[13].unlocked = true;
                    saveData.levels[14].unlocked = true;
                }
                if (saveData.levels[15].cleared) saveData.levels[16].unlocked = true;
                upgradedFromVersion = 100;
            }
        } else {
            upgradedFromVersion = 0;
        }
        saveData.levels[0].unlocked = true;
        saveData.musicVol = std::clamp(saveData.musicVol, 0, 100);
        saveData.sfxVol = std::clamp(saveData.sfxVol, 0, 100);
        saveData.selectedSkin = std::clamp(saveData.selectedSkin, 0, 2);
        if (!isSkinUnlocked(saveData.selectedSkin)) saveData.selectedSkin = 0;
    }
    std::fclose(f);
}

void Game::writeSave() {
#ifdef __vita__
    sceIoMkdir(SAVE_DIR_VITA, 0777);
    FILE* f = std::fopen(SAVE_FILE_VITA, "wb");
#else
    FILE* f = std::fopen(SAVE_FILE_LOCAL, "wb");
#endif
    if (!f) return;
    std::fwrite(&saveData, sizeof(SaveData), 1, f);
    std::fclose(f);
}

void Game::handleEvent(const SDL_Event& ev) {
    if (ev.type == SDL_QUIT) {
        quitRequested = true;
    } else if (ev.type == SDL_FINGERDOWN || (ev.type == SDL_MOUSEBUTTONDOWN && ev.button.button == SDL_BUTTON_LEFT)) {
        touchPressed = true;
    } else if (ev.type == SDL_CONTROLLERDEVICEADDED && !controller) {
        if (SDL_IsGameController(ev.cdevice.which)) {
            controller = SDL_GameControllerOpen(ev.cdevice.which);
        }
    }
}

void Game::pollInput() {
    InputState next;
    const uint8_t* keys = SDL_GetKeyboardState(nullptr);

    if (keys[SDL_SCANCODE_LEFT] || keys[SDL_SCANCODE_A]) next.left = true;
    if (keys[SDL_SCANCODE_RIGHT] || keys[SDL_SCANCODE_D]) next.right = true;
    if (keys[SDL_SCANCODE_UP] || keys[SDL_SCANCODE_W]) next.up = true;
    if (keys[SDL_SCANCODE_DOWN] || keys[SDL_SCANCODE_S]) next.down = true;
    if (keys[SDL_SCANCODE_Z] || keys[SDL_SCANCODE_SPACE]) next.jump = true;
    if (keys[SDL_SCANCODE_X]) next.action = true;
    if (keys[SDL_SCANCODE_C] || keys[SDL_SCANCODE_LSHIFT]) next.dash = true;
    bool healNow = keys[SDL_SCANCODE_V] != 0;
    bool startNow = keys[SDL_SCANCODE_RETURN] != 0 || keys[SDL_SCANCODE_ESCAPE] != 0;
    bool selectNow = keys[SDL_SCANCODE_TAB] != 0;
    bool lNow = keys[SDL_SCANCODE_Q] != 0;
    bool rNow = keys[SDL_SCANCODE_E] != 0;

    if (controller) {
        auto btn = [&](SDL_GameControllerButton b) {
            return SDL_GameControllerGetButton(controller, b) != 0;
        };
        if (btn(SDL_CONTROLLER_BUTTON_DPAD_LEFT)) next.left = true;
        if (btn(SDL_CONTROLLER_BUTTON_DPAD_RIGHT)) next.right = true;
        if (btn(SDL_CONTROLLER_BUTTON_DPAD_UP)) next.up = true;
        if (btn(SDL_CONTROLLER_BUTTON_DPAD_DOWN)) next.down = true;
        if (btn(SDL_CONTROLLER_BUTTON_A)) next.jump = true;
        if (btn(SDL_CONTROLLER_BUTTON_X)) next.action = true;
        if (btn(SDL_CONTROLLER_BUTTON_B)) next.dash = true;
        if (btn(SDL_CONTROLLER_BUTTON_Y)) healNow = true;
        if (btn(SDL_CONTROLLER_BUTTON_START)) startNow = true;
        if (btn(SDL_CONTROLLER_BUTTON_BACK)) selectNow = true;
        if (btn(SDL_CONTROLLER_BUTTON_LEFTSHOULDER) ||
            SDL_GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_TRIGGERLEFT) > 12000) lNow = true;
        if (btn(SDL_CONTROLLER_BUTTON_RIGHTSHOULDER) ||
            SDL_GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_TRIGGERRIGHT) > 12000) rNow = true;

        float ax = SDL_GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_LEFTX) / 32767.0f;
        float ay = SDL_GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_LEFTY) / 32767.0f;
        if (std::fabs(ax) > 0.28f) {
            next.analogX = ax;
            if (ax < -0.28f) next.left = true;
            if (ax > 0.28f) next.right = true;
        }
        if (std::fabs(ay) > 0.28f) {
            next.analogY = ay;
            if (ay < -0.45f) next.up = true;
            if (ay > 0.65f && std::fabs(ax) < 0.55f) next.down = true;
        }
    } else if (joystick) {
        auto jbtn = [&](int idx) {
            return SDL_JoystickGetButton(joystick, idx) != 0;
        };
        if (jbtn(7)) next.left = true;
        if (jbtn(9)) next.right = true;
        if (jbtn(8)) next.up = true;
        if (jbtn(6)) next.down = true;
        if (jbtn(2)) next.jump = true;
        if (jbtn(3)) next.action = true;
        if (jbtn(1)) next.dash = true;
        if (jbtn(0)) healNow = true;
        if (jbtn(11)) startNow = true;
        if (jbtn(10)) selectNow = true;
        if (jbtn(4)) lNow = true;
        if (jbtn(5)) rNow = true;
        if (SDL_JoystickNumAxes(joystick) >= 6) {
            if (SDL_JoystickGetAxis(joystick, 4) > 12000) lNow = true;
            if (SDL_JoystickGetAxis(joystick, 5) > 12000) rNow = true;
        }

        float ax = SDL_JoystickGetAxis(joystick, 0) / 32767.0f;
        float ay = SDL_JoystickGetAxis(joystick, 1) / 32767.0f;
        if (std::fabs(ax) > 0.28f) {
            next.analogX = ax;
            if (ax < -0.28f) next.left = true;
            if (ax > 0.28f) next.right = true;
        }
        if (std::fabs(ay) > 0.28f) {
            next.analogY = ay;
            if (ay < -0.45f) next.up = true;
            if (ay > 0.65f && std::fabs(ax) < 0.55f) next.down = true;
        }
    }

    next.jumpPressed = next.jump && !prevJump;
    next.jumpReleased = !next.jump && prevJump;
    next.actionPressed = next.action && !prevAction;
    next.dashPressed = next.dash && !prevDash;
    next.healPressed = healNow && !prevHeal;
    next.startPressed = startNow && !prevStart;
    next.selectPressed = selectNow && !prevSelect;
    next.lPressed = lNow && !prevL;
    next.rPressed = rNow && !prevR;
    next.touchNovaPressed = touchPressed;
    touchPressed = false;

#ifdef __vita__
    for (int port = 0; port <= 1; ++port) {
        SceCtrlData pad{};
        if (sceCtrlPeekBufferPositive2(port, &pad, 1) >= 0) {
            if ((pad.buttons & (SCE_CTRL_L1 | SCE_CTRL_LTRIGGER)) != 0 || pad.lt >= 128) lNow = true;
            if ((pad.buttons & (SCE_CTRL_R1 | SCE_CTRL_RTRIGGER)) != 0 || pad.rt >= 128) rNow = true;
        }
    }
    next.lPressed = lNow && !prevL;
    next.rPressed = rNow && !prevR;
#endif

    menuUpPressed = next.up && !prevUp;
    menuDownPressed = next.down && !prevDown;
    menuLeftPressed = next.left && !prevLeft;
    menuRightPressed = next.right && !prevRight;

    prevJump = next.jump;
    prevAction = next.action;
    prevDash = next.dash;
    prevHeal = healNow;
    prevStart = startNow;
    prevSelect = selectNow;
    prevL = lNow;
    prevR = rNow;
    prevUp = next.up;
    prevDown = next.down;
    prevLeft = next.left;
    prevRight = next.right;

    input = next;
}

void Game::snapIciclesToCeiling() {
    for (auto& e : level.enemies) {
        if (e.kind != EnemyKind::ICICLE_DROP) continue;
        int tx = static_cast<int>((e.x + 8.0f) / TILE_SIZE);
        int ty = static_cast<int>((e.y + 8.0f) / TILE_SIZE);
        if (ty <= 0 || tx < 0 || tx >= level.width) continue;
        uint8_t aboveSol = level.solid[(ty - 1) * level.width + tx];
        uint8_t aboveVis = level.visual[(ty - 1) * level.width + tx];
        float snapUp = 1.0f;
        if (aboveVis == VIS_FACTORY_GIRDER_L || aboveVis == VIS_FACTORY_GIRDER_M || aboveVis == VIS_FACTORY_GIRDER_R) {
            snapUp = 11.0f;
        } else if (aboveVis == VIS_CITADEL_GIRDER_L || aboveVis == VIS_CITADEL_GIRDER_M || aboveVis == VIS_CITADEL_GIRDER_R) {
            snapUp = 9.0f;
        } else if (aboveVis == VIS_WONDER_BRIDGE_L || aboveVis == VIS_WONDER_BRIDGE_R) {
            snapUp = 9.0f;
        } else if (aboveVis == VIS_SNOW_BOT_L || aboveVis == VIS_SNOW_BOT_M || aboveVis == VIS_SNOW_BOT_R) {
            snapUp = 2.0f;
        } else if (aboveSol == TILE_EMPTY) {
            snapUp = 0.0f;
        }
        e.startY -= snapUp;
        e.y = e.startY;
    }
}

void Game::startLevel(int idx) {
    currentLevelIdx = std::clamp(idx, 0, NUM_LEVELS - 1);
    level = buildLevel(currentLevelIdx);
    snapIciclesToCeiling();

    player = PlayerState{};
    player.x = level.startX;
    player.y = level.startY;
    player.spawnX = level.startX;
    player.spawnY = level.startY;
    player.safeX = level.startX;
    player.safeY = level.startY;
    player.hp = 4;
    player.maxHp = 4;
    player.lives = infiniteLives ? 99 : 3;
    player.facing = 1;
    if (level.id == 31) {
        player.shieldHits = 2;
        player.cocoaReserve = 2;
        player.bellCharge = 100;
    } else if (level.id == 27) {
        player.shieldHits = 1;
        player.cocoaReserve = 1;
        player.bellCharge = 50;
    }

    projectiles.clear();
    particles.clear();
    floatingTexts.clear();

    presentsCollected = 0;
    totalPresents = 0;
    for (const auto& p : level.pickups) {
        if (p.kind == PickupKind::PRESENT) totalPresents++;
    }
    chimneysLit = 0;
    totalChimneys = static_cast<int>(level.chimneys.size());
    damageTaken = 0;
    comboCount = 0;
    comboTimer = 0.0f;
    bossSupplyTimer = (level.id >= 27) ? 5.0f : 7.0f;
    novaFlashTimer = 0.0f;
    windGustTimer = 0.0f;
    windStrength = 0.0f;
    dialogueActive = false;
    dialogueVictoryPending = false;
    dialogueQueue.clear();
    dialogueIdx = 0;

    camX = clampf(player.x - VIRTUAL_W * 0.35f, 0.0f, std::max(0.0f, static_cast<float>(level.width * TILE_SIZE - VIRTUAL_W)));
    camY = clampf(player.y - VIRTUAL_H * 0.55f, 0.0f, std::max(0.0f, static_cast<float>(level.height * TILE_SIZE - VIRTUAL_H)));

    state = GameState::LEVEL_INTRO;
    stateTimer = 2.0f;
    assets.playBgm(level.bgm, saveData.musicVol);
}

void Game::startEndlessSleigh() {
    level = LevelDef{};
    level.id = 99;
    level.worldName = "SPECIAL ARCADE MODE";
    level.levelName = "ENDLESS SLEIGH";
    level.subtitle = "Deliver gifts & outrun the never-ending blizzard!";
    level.biome = BiomeId::ICE;
    level.mode = LevelMode::ENDLESS_SLEIGH;
    level.bgm = BgmId::MENU;
    level.width = 30;
    level.height = 17;
    level.solid.assign(30 * 17, TILE_EMPTY);
    level.visual.assign(30 * 17, VIS_NONE);
    for (int ty = 14; ty < 17; ++ty) {
        for (int tx = 0; tx < 30; ++tx) {
            level.solid[ty * 30 + tx] = TILE_SOLID;
            level.visual[ty * 30 + tx] = (ty == 14) ? VIS_SNOW_TOP_M : VIS_SNOW_MID_M;
        }
    }
    level.startX = 48.0f;
    level.startY = 96.0f;
    level.exitX = 999999.0f;
    level.exitY = 96.0f;
    level.scrollSpeed = 96.0f;

    player = PlayerState{};
    player.x = level.startX;
    player.y = level.startY;
    player.spawnX = level.startX;
    player.spawnY = level.startY;
    player.safeX = level.startX;
    player.safeY = level.startY;
    player.hp = 4;
    player.maxHp = 4;
    player.lives = infiniteLives ? 99 : 3;
    player.facing = 1;
    if (level.id == 31) {
        player.shieldHits = 2;
        player.cocoaReserve = 2;
        player.bellCharge = 100;
    } else if (level.id == 27) {
        player.shieldHits = 1;
        player.cocoaReserve = 1;
        player.bellCharge = 50;
    }

    score = 0;
    presentsCollected = 0;
    totalPresents = 0;
    chimneysLit = 0;
    totalChimneys = 0;
    damageTaken = 0;
    comboCount = 0;
    comboTimer = 0.0f;
    novaFlashTimer = 0.0f;
    endlessDistPx = 0.0f;
    endlessSpawnDist = 80.0f;
    endlessWaveCount = 0;
    dialogueActive = false;
    dialogueVictoryPending = false;
    projectiles.clear();
    particles.clear();
    floatingTexts.clear();

    camX = 0.0f;
    camY = 0.0f;
    state = GameState::LEVEL_INTRO;
    stateTimer = 1.8f;
    assets.playBgm(level.bgm, saveData.musicVol);
}

bool Game::isBossEnemy(EnemyKind k) const {
    return k == EnemyKind::BOSS_BLIZZARD || k == EnemyKind::BOSS_MECH ||
           k == EnemyKind::BOSS_SKY_WYVERN || k == EnemyKind::BOSS_OVERLORD;
}

bool Game::isBossStage(int id) const {
    return id == 7 || id == 11 || id == 15 || id == 19 || id == 23 || id == 27 || id == 31;
}

bool Game::isPopSpikeActive() const {
    return std::fmod(globalTimer, 3.0f) >= 1.85f;
}

int Game::getPopSpikeFrame() const {
    float ph = std::fmod(globalTimer, 3.0f);
    if (ph < 1.35f) return 0;
    if (ph < 1.85f) return 1;
    return (static_cast<int>(globalTimer * 10.0f) % 2 == 0) ? 2 : 3;
}

bool Game::isFlameJetActive(const EnemyObj& e) const {
    if (e.timer > 0.0f) return false;
    return std::fmod(globalTimer + e.animTime, 3.0f) >= 1.95f;
}

int Game::getFlameJetFrame(const EnemyObj& e) const {
    if (e.timer > 0.0f) return 0;
    float ph = std::fmod(globalTimer + e.animTime, 3.0f);
    if (ph < 1.45f) return 0;
    if (ph < 1.95f) return 1;
    return 2 + (static_cast<int>(globalTimer * 14.0f) % 2);
}

float Game::getDifficultyScale() const {
    if (level.mode == LevelMode::ENDLESS_SLEIGH) {
        return 1.0f + std::min(0.55f, (endlessDistPx / 12.0f) * 0.00055f);
    }
    return 1.0f + std::min(0.52f, static_cast<float>(std::max(0, level.id)) * 0.023f);
}

int Game::getTotalStars() const {
    int s = 0;
    for (int i = 0; i < NUM_LEVELS; ++i) {
        s += saveData.levels[i].stars;
    }
    return s;
}

bool Game::isSkinUnlocked(int skinId) const {
    if (skinId == 0) return true;
    if (allUnlockedPractice) return true;
    if (skinId == 1) return getTotalStars() >= 18 || (saveData.achievementsMask & (1u << 2)) != 0;
    if (skinId == 2) return getTotalStars() >= 32 || saveData.levels[15].cleared;
    return false;
}

void Game::unlockAchievement(int bitIdx, const char* titleText) {
    if (bitIdx < 0 || bitIdx >= NUM_ACHIEVEMENTS) return;
    uint32_t mask = (1u << bitIdx);
    if ((saveData.achievementsMask & mask) != 0) return;
    saveData.achievementsMask |= mask;
    writeSave();
    assets.playSfx(SfxId::POWERUP, saveData.sfxVol);
    addFloatingText(std::string("BADGE: ") + titleText, player.x - 16.0f, player.y - 18.0f, SDL_Color{255, 235, 95, 255});
}

void Game::triggerBellNova() {
    if (player.bellCharge < 100) return;
    player.bellCharge = 0;
    novaFlashTimer = 0.45f;
    assets.playSfx(SfxId::BELL, saveData.sfxVol);
    triggerShake(0.32f, 6.0f);
    addFloatingText("STARLIGHT BELL NOVA!", player.x - 28.0f, player.y - 20.0f, SDL_Color{255, 240, 95, 255});
    spawnSparkles(player.x + 12.0f, player.y + 8.0f, 32, SDL_Color{255, 240, 100, 255});

    for (auto& pr : projectiles) {
        if (!pr.fromPlayer && pr.active) {
            pr.active = false;
            spawnSparkles(pr.x, pr.y, 4, SDL_Color{255, 230, 120, 255});
        }
    }

    for (auto& pk : level.pickups) {
        if (!pk.collected && pk.kind == PickupKind::PRESENT &&
            pk.x >= camX - 16.0f && pk.x <= camX + VIRTUAL_W + 16.0f) {
            pk.collected = true;
            presentsCollected++;
            comboCount++;
            comboTimer = 2.5f;
            int pts = 100 + std::min(comboCount - 1, 8) * 25;
            score += pts;
            spawnSparkles(pk.x + 8.0f, pk.y + 8.0f, 6, SDL_Color{255, 235, 110, 255});
        }
    }

    for (auto& e : level.enemies) {
        if (!e.alive) continue;
        if (e.x < camX - 32.0f || e.x > camX + VIRTUAL_W + 32.0f) continue;
        if (e.kind == EnemyKind::ICICLE_DROP) {
            e.state = 3;
            e.timer = 3.0f;
            score += 100;
            spawnSparkles(e.x + 8.0f, e.y + 8.0f, 8, SDL_Color{165, 240, 255, 255});
        } else if (e.kind == EnemyKind::SPIN_SAW || e.kind == EnemyKind::FLAME_JET) {
            e.timer = 3.0f;
            e.hurtFlash = 0.4f;
            score += 75;
            spawnSparkles(e.x + 8.0f, e.y + 8.0f, 8, SDL_Color{255, 235, 130, 255});
        } else if (isBossEnemy(e.kind)) {
            int novaDmg = (level.id >= 27) ? 6 : 4;
            e.hp = std::max(0, e.hp - novaDmg);
            e.hurtFlash = 0.4f;
            spawnExplosion(e.x + 16.0f, e.y + 16.0f, 5);
            if (e.hp <= 0) {
                e.alive = false;
                score += 2000;
            }
        } else {
            e.alive = false;
            score += 150;
            spawnSmoke(e.x + 8.0f, e.y + 8.0f, 4);
        }
    }
}

void Game::triggerBossDialogue(int levelIdx, bool victory) {
    dialogueQueue.clear();
    dialogueIdx = 0;
    dialogueVictoryPending = victory;
    if (levelIdx == 7) {
        if (!victory) {
            dialogueQueue.push_back({1, "FROSTBOT TITAN", "INTRUDER DETECTED IN ALPINE SECTOR!", "MY ARMORED CHASSIS WILL HALT YOUR SLEIGH!"});
            dialogueQueue.push_back({0, "SANTA CLAUS", "Nothing stops Christmas cheer, big bot!", "Here come my rapid snowballs!"});
        } else {
            dialogueQueue.push_back({1, "FROSTBOT TITAN", "SYSTEMS OVERHEATED BY HOLIDAY SPIRIT...", "CLEARING PATH TO THE ICE PALACE!"});
        }
    } else if (levelIdx == 11) {
        if (!victory) {
            dialogueQueue.push_back({2, "BLIZZARD WYVERN", "SKREEE! NONE FLY HIGHER THAN MY STORM WINGS!", "TURN BACK OR FREEZE IN THE SKY!"});
            dialogueQueue.push_back({0, "SANTA CLAUS", "Rudolph, steady at full speed!", "Let's blast through with Square []!"});
        } else {
            dialogueQueue.push_back({0, "SANTA CLAUS", "The Crystal Skies are clear again!", "Next stop: the North Pole Workshop!"});
        }
    } else if (levelIdx == 15) {
        if (!victory) {
            dialogueQueue.push_back({3, "EMPEROR BLIZZARD", "YOU MADE IT THIS FAR, RED SUIT?!", "CHRISTMAS NIGHT ENDS RIGHT HERE IN MY WORKSHOP!"});
            dialogueQueue.push_back({0, "SANTA CLAUS", "The children are waiting for their gifts!", "Let's bring joy back to the North Pole!"});
        } else {
            dialogueQueue.push_back({3, "EMPEROR BLIZZARD", "THIS ISN'T OVER YET... THE STARLIGHT MINES AWAIT!", "MY OVERLORD WILL NEVER LET YOU PASS!"});
            dialogueQueue.push_back({0, "SANTA CLAUS", "Then let's ride into World 5, Dasher & Rudolph!", "No trap can stop Christmas joy!"});
        }
    } else if (levelIdx == 19) {
        if (!victory) {
            dialogueQueue.push_back({1, "CLOCKWORK KRAMPUS", "MY SAWS & FLAME JETS GUARD THE MINES!", "DODGE MY BOUNCING TOYBOX BOMBS!"});
            dialogueQueue.push_back({0, "SANTA CLAUS", "Crazy dolls & bombs won't stop me!", "Time to shut down your gears!"});
        } else {
            dialogueQueue.push_back({0, "SANTA CLAUS", "The Starlight Mines are safe again!", "Onward to Polar Citadel in World 6!"});
        }
    } else if (levelIdx == 23) {
        if (!victory) {
            dialogueQueue.push_back({3, "ARCH BLIZZARD", "YOU REACHED THE POLAR CITADEL THRONE!", "FACE MY CYCLONE BEFORE WORLD 7!"});
            dialogueQueue.push_back({0, "SANTA CLAUS", "No storm can freeze Christmas hope!", "Step aside, Arch Blizzard!"});
        } else {
            dialogueQueue.push_back({3, "ARCH BLIZZARD", "THE WONDERLAND GATE IS NOW OPEN!", "DANGER GROWS DEEPER IN WORLD 7!"});
            dialogueQueue.push_back({0, "SANTA CLAUS", "Into Winter Wonderland we ride!", "Hold on tight, Rudolph!"});
        }
    } else if (levelIdx == 27) {
        if (!victory) {
            dialogueQueue.push_back({3, "FROST EMPRESS", "WELCOME TO WINTER WONDERLAND!", "MY ICE SPIKES & GOBLINS GUARD THE WAY!"});
            dialogueQueue.push_back({0, "SANTA CLAUS", "One last realm beyond this bridge!", "Let's melt your frozen barrier!"});
        } else {
            dialogueQueue.push_back({3, "FROST EMPRESS", "THE OBSIDIAN BASTION AWAITS ABOVE!", "POLAR OVERLORD GUARDS THE FINAL CROWN!"});
            dialogueQueue.push_back({0, "SANTA CLAUS", "World 8: the Obsidian Bastion!", "Time for the final showdown!"});
        }
    } else {
        if (!victory) {
            dialogueQueue.push_back({4, "POLAR OVERLORD", "WELCOME TO MY OBSIDIAN SANCTUARY!", "FACE MY SPEARS, TORNADOS & ICE SPIKES!"});
            dialogueQueue.push_back({0, "SANTA CLAUS", "Grab a Starlight Star & dash right in!", "Time to save Christmas once and for all!"});
        } else {
            dialogueQueue.push_back({4, "POLAR OVERLORD", "IMPOSSIBLE... YOUR STARLIGHT SHINES BRIGHT!", "ALL EIGHT WORLDS ARE FREE OF MY CURSE..."});
            dialogueQueue.push_back({0, "SANTA CLAUS", "Merry Christmas to every child tonight!", "Let's light up the sky with fireworks!"});
        }
    }
    dialogueActive = !dialogueQueue.empty();
}

void Game::restartCurrentLevel() {
    if (level.mode == LevelMode::ENDLESS_SLEIGH) {
        startEndlessSleigh();
        return;
    }
    score = std::max(0, score - 250);
    startLevel(currentLevelIdx);
}

void Game::triggerShake(float duration, float strength) {
    shakeTimer = std::max(shakeTimer, duration);
    shakeStrength = std::max(shakeStrength, strength);
}

void Game::spawnSparkles(float x, float y, int count, SDL_Color col) {
    for (int i = 0; i < count; ++i) {
        Particle p;
        p.kind = 0;
        p.x = x + static_cast<float>((std::rand() % 12) - 6);
        p.y = y + static_cast<float>((std::rand() % 12) - 6);
        float ang = static_cast<float>(std::rand() % 628) * 0.01f;
        float spd = 25.0f + static_cast<float>(std::rand() % 65);
        p.vx = std::cos(ang) * spd;
        p.vy = std::sin(ang) * spd - 20.0f;
        p.maxLife = 0.45f + static_cast<float>(std::rand() % 25) * 0.01f;
        p.life = p.maxLife;
        p.color = col;
        p.size = 2;
        p.frameOffset = std::rand() % 4;
        particles.push_back(p);
    }
}

void Game::spawnExplosion(float x, float y, int count) {
    for (int i = 0; i < count; ++i) {
        Particle p;
        p.kind = 1;
        p.x = x + static_cast<float>((std::rand() % 16) - 8);
        p.y = y + static_cast<float>((std::rand() % 16) - 8);
        p.vx = static_cast<float>((std::rand() % 70) - 35);
        p.vy = static_cast<float>((std::rand() % 70) - 45);
        p.maxLife = 0.42f;
        p.life = p.maxLife;
        p.color = SDL_Color{255, 210, 90, 255};
        p.size = 16;
        p.frameOffset = i % 2;
        particles.push_back(p);
    }
}

void Game::spawnSmoke(float x, float y, int count) {
    for (int i = 0; i < count; ++i) {
        Particle p;
        p.kind = 2;
        p.x = x + static_cast<float>((std::rand() % 14) - 7);
        p.y = y;
        p.vx = static_cast<float>((std::rand() % 24) - 12);
        p.vy = -26.0f - static_cast<float>(std::rand() % 18);
        p.maxLife = 0.75f;
        p.life = p.maxLife;
        p.color = SDL_Color{230, 240, 255, 220};
        p.size = 16;
        p.frameOffset = 0;
        particles.push_back(p);
    }
}

void Game::addFloatingText(const std::string& txt, float x, float y, SDL_Color col) {
    FloatingText ft;
    ft.text = txt;
    ft.x = x;
    ft.y = y;
    ft.vy = -28.0f;
    ft.life = 0.95f;
    ft.color = col;
    floatingTexts.push_back(ft);
}

void Game::hurtPlayer(int dmg, float knockDirX) {
    if (player.invulnTimer > 0.0f || player.starTimer > 0.0f || player.dashTimer > 0.0f || !player.alive) {
        return;
    }
    if (player.shieldHits > 0) {
        player.shieldHits--;
        player.invulnTimer = 1.25f;
        assets.playSfx(SfxId::BELL, saveData.sfxVol);
        triggerShake(0.18f, 3.5f);
        spawnSparkles(player.x + 8.0f, player.y + 8.0f, 18, SDL_Color{125, 240, 255, 255});
        addFloatingText("SHIELD SAVED!", player.x - 14.0f, player.y - 12.0f, SDL_Color{140, 245, 255, 255});
        return;
    }
    player.hp -= dmg;
    damageTaken++;
    comboCount = 0;
    comboTimer = 0.0f;
    player.invulnTimer = 1.05f;
    assets.playSfx(SfxId::HURT, saveData.sfxVol);
    triggerShake(0.22f, 4.0f);
    spawnSparkles(player.x + 8.0f, player.y + 8.0f, 10, SDL_Color{255, 90, 90, 255});

    if (player.hp <= 0) {
        loseLife();
        return;
    }

    if (level.mode == LevelMode::SLEIGH) {
        player.vy = -40.0f;
    } else {
        player.vx = knockDirX * 120.0f;
        player.vy = -170.0f;
        player.onGround = false;
    }
}

void Game::loseLife() {
    if (!player.alive) return;
    if (!infiniteLives) {
        player.lives--;
    }
    damageTaken++;
    comboCount = 0;
    comboTimer = 0.0f;
    assets.playSfx(SfxId::HURT, saveData.sfxVol);
    triggerShake(0.28f, 4.5f);

    if (player.lives <= 0) {
        player.lives = 0;
        player.hp = 0;
        player.alive = false;
        if (level.mode == LevelMode::ENDLESS_SLEIGH) {
            int distMeters = static_cast<int>(endlessDistPx / 12.0f);
            saveData.endlessBestScore = std::max(saveData.endlessBestScore, score);
            saveData.endlessBestDist = std::max(saveData.endlessBestDist, distMeters);
            if (distMeters >= 800) {
                saveData.achievementsMask |= (1u << 8);
            }
            writeSave();
        }
        state = GameState::GAME_OVER;
        gameOverCursor = 0;
        return;
    }

    player.hp = player.maxHp;
    respawnAtCheckpoint();
    addFloatingText("-1 LIFE!", player.x - 10.0f, player.y - 12.0f, SDL_Color{255, 130, 130, 255});
}

void Game::respawnAtCheckpoint() {
    if (level.mode == LevelMode::SLEIGH || level.mode == LevelMode::ENDLESS_SLEIGH) {
        float maxSafeX = (level.mode == LevelMode::ENDLESS_SLEIGH) ? 320.0f : std::max(16.0f, level.exitX - 64.0f);
        player.x = clampf(camX + 44.0f, 16.0f, maxSafeX);
        float chosenY = clampf(player.safeY, 28.0f, 176.0f);
        bool ok = false;
        for (int off = 0; off <= 96; off += 8) {
            for (int sign : {0, -1, 1}) {
                if (off == 0 && sign != 0) continue;
                float cy = clampf(chosenY + sign * off, 28.0f, 176.0f);
                bool haz = false;
                if (!querySleighTiles(player.x, cy, haz) && !haz) {
                    chosenY = cy;
                    ok = true;
                    break;
                }
            }
            if (ok) break;
        }
        player.y = chosenY;
        player.vx = 0.0f;
        player.vy = 0.0f;
        player.onGround = false;
        player.invulnTimer = 2.0f;
        spawnSparkles(player.x + 20.0f, player.y + 8.0f, 12, SDL_Color{150, 230, 255, 255});
        return;
    }
    player.x = player.safeX;
    player.y = player.safeY;
    player.vx = 0.0f;
    player.vy = 0.0f;
    player.onGround = false;
    player.invulnTimer = 1.5f;
    spawnSparkles(player.x + 8.0f, player.y + 8.0f, 12, SDL_Color{150, 230, 255, 255});
}

void Game::updateSecretCombo(float dt) {
    if (state == GameState::ENDING) {
        secretComboStep = 0;
        secretComboTimer = 0.0f;
        secretComboTotalTimer = 0.0f;
        return;
    }

    if (secretComboStep > 0) {
        secretComboTimer -= dt;
        secretComboTotalTimer -= dt;
        if (secretComboTimer <= 0.0f || secretComboTotalTimer <= 0.0f) {
            secretComboStep = 0;
            secretComboTimer = 0.0f;
            secretComboTotalTimer = 0.0f;
        }
    }

    static const int code[11] = {1, 1, 1, 1, 2, 2, 2, 2, 1, 2, 1};
    int events[2] = {0, 0};
    int eventCount = 0;

    if (input.lPressed && input.rPressed) {
        if (code[secretComboStep] == 2) {
            events[0] = 2;
            events[1] = 1;
        } else {
            events[0] = 1;
            events[1] = 2;
        }
        eventCount = 2;
    } else if (input.lPressed) {
        events[0] = 1;
        eventCount = 1;
    } else if (input.rPressed) {
        events[0] = 2;
        eventCount = 1;
    } else if (input.jumpPressed || input.actionPressed || input.dashPressed || input.healPressed ||
               input.startPressed || input.selectPressed) {
        events[0] = -1;
        eventCount = 1;
    }
    if (eventCount == 0) return;

    for (int ei = 0; ei < eventCount; ++ei) {
        int pressed = events[ei];
        if (pressed == code[secretComboStep]) {
            if (secretComboStep == 0) {
                secretComboTotalTimer = 15.0f;
            }
            secretComboStep++;
            secretComboTimer = 2.0f;
            if (secretComboStep >= 11) {
                infiniteLives = !infiniteLives;
                secretComboStep = 0;
                secretComboTimer = 0.0f;
                secretComboTotalTimer = 0.0f;
                if (infiniteLives) {
                    player.lives = 99;
                    assets.playSfx(SfxId::BELL, saveData.sfxVol);
                    spawnSparkles(camX + VIRTUAL_W * 0.5f, camY + VIRTUAL_H * 0.5f, 24, SDL_Color{120, 245, 255, 255});
                    statusBannerText = "INFINITE LIVES ACTIVE!";
                    statusBannerColor = SDL_Color{120, 245, 255, 255};
                } else {
                    player.lives = 3;
                    assets.playSfx(SfxId::MENU_MOVE, saveData.sfxVol);
                    statusBannerText = "STANDARD LIVES MODE";
                    statusBannerColor = SDL_Color{255, 210, 140, 255};
                }
                statusBannerTimer = 2.6f;
            }
        } else {
            secretComboStep = (pressed == code[0]) ? 1 : 0;
            secretComboTimer = (secretComboStep == 1) ? 2.0f : 0.0f;
            secretComboTotalTimer = (secretComboStep == 1) ? 15.0f : 0.0f;
        }
    }
}

void Game::startOnlineUpdateCheck() {
    if (updateThread) {
        if (onlineCheckState.load() == 0) return;
        SDL_WaitThread(updateThread, nullptr);
        updateThread = nullptr;
    }
    onlineCheckState.store(0);
    updateCancelRequested.store(false);
    if (updateMutex) {
        SDL_LockMutex(updateMutex);
        onlineRemoteVersion = 0;
        onlineRemoteTag.clear();
        SDL_UnlockMutex(updateMutex);
    }
    updateThread = SDL_CreateThread(onlineUpdateWorker, "OnlineCheck", this);
    if (!updateThread) {
        onlineCheckState.store(3);
    }
}

int SDLCALL Game::onlineUpdateWorker(void* userdata) {
    Game* self = static_cast<Game*>(userdata);
    if (self) self->runOnlineUpdateCheck();
    return 0;
}

void Game::runOnlineUpdateCheck() {
    int resultState = 3;
    int foundVer = 0;
    std::string foundTag;

#ifdef __vita__
    bool loadedNet = false;
    bool loadedHttp = false;
    bool loadedSsl = false;
    bool loadedHttps = false;
    bool initedNet = false;
    bool initedNetCtl = false;
    bool initedSsl = false;
    bool initedHttp = false;
    std::vector<uint8_t> netMem;

    if (sceSysmoduleIsLoaded(SCE_SYSMODULE_NET) != SCE_SYSMODULE_LOADED) {
        if (sceSysmoduleLoadModule(SCE_SYSMODULE_NET) >= 0) loadedNet = true;
    }
    if (sceSysmoduleIsLoaded(SCE_SYSMODULE_HTTP) != SCE_SYSMODULE_LOADED) {
        if (sceSysmoduleLoadModule(SCE_SYSMODULE_HTTP) >= 0) loadedHttp = true;
    }
    if (sceSysmoduleIsLoaded(SCE_SYSMODULE_SSL) != SCE_SYSMODULE_LOADED) {
        if (sceSysmoduleLoadModule(SCE_SYSMODULE_SSL) >= 0) loadedSsl = true;
    }
    if (sceSysmoduleIsLoaded(SCE_SYSMODULE_HTTPS) != SCE_SYSMODULE_LOADED) {
        if (sceSysmoduleLoadModule(SCE_SYSMODULE_HTTPS) >= 0) loadedHttps = true;
    }

    netMem.resize(256 * 1024);
    SceNetInitParam netParam{};
    netParam.memory = netMem.data();
    netParam.size = static_cast<int>(netMem.size());
    netParam.flags = 0;
    if (sceNetInit(&netParam) >= 0) initedNet = true;
    if (sceNetCtlInit() >= 0) initedNetCtl = true;

    int netState = 0;
    if (!updateCancelRequested.load() && sceNetCtlInetGetState(&netState) >= 0 && netState == SCE_NETCTL_STATE_CONNECTED) {
        if (sceSslInit(256 * 1024) >= 0) initedSsl = true;
        if (sceHttpInit(256 * 1024) >= 0) initedHttp = true;

        sceHttpsDisableOption(SCE_HTTPS_FLAG_SERVER_VERIFY | SCE_HTTPS_FLAG_CN_CHECK);

        int tmpl = sceHttpCreateTemplate("SantaStarlightDash/1.02", SCE_HTTP_VERSION_1_1, SCE_HTTP_ENABLE);
        if (tmpl >= 0) {
            sceHttpSetAutoRedirect(tmpl, SCE_HTTP_DISABLE);
            sceHttpSetResolveTimeOut(tmpl, 3 * 1000 * 1000);
            sceHttpSetConnectTimeOut(tmpl, 4 * 1000 * 1000);
            sceHttpSetSendTimeOut(tmpl, 4 * 1000 * 1000);
            sceHttpSetRecvTimeOut(tmpl, 4 * 1000 * 1000);

            int conn = sceHttpCreateConnectionWithURL(tmpl, GITHUB_RELEASES_LATEST_URL, SCE_HTTP_DISABLE);
            if (conn >= 0) {
                int req = sceHttpCreateRequestWithURL(conn, SCE_HTTP_METHOD_GET, GITHUB_RELEASES_LATEST_URL, 0);
                if (req >= 0) {
                    sceHttpSetAutoRedirect(req, SCE_HTTP_DISABLE);
                    if (updateMutex) SDL_LockMutex(updateMutex);
                    activeHttpReqId = req;
                    if (updateMutex) SDL_UnlockMutex(updateMutex);

                    if (!updateCancelRequested.load() && sceHttpSendRequest(req, nullptr, 0) >= 0) {
                        int statusCode = 0;
                        if (sceHttpGetStatusCode(req, &statusCode) >= 0) {
                            if (statusCode >= 300 && statusCode < 400) {
                                char* hdrs = nullptr;
                                unsigned int hdrLen = 0;
                                if (sceHttpGetAllResponseHeaders(req, &hdrs, &hdrLen) >= 0 && hdrs && hdrLen > 0) {
                                    const char* loc = nullptr;
                                    unsigned int locLen = 0;
                                    if (sceHttpParseResponseHeader(hdrs, hdrLen, "Location", &loc, &locLen) >= 0 && loc && locLen > 0) {
                                        foundTag = extractTagFromLocation(std::string(loc, locLen));
                                    } else if (sceHttpParseResponseHeader(hdrs, hdrLen, "location", &loc, &locLen) >= 0 && loc && locLen > 0) {
                                        foundTag = extractTagFromLocation(std::string(loc, locLen));
                                    }
                                    if (foundTag.empty()) {
                                        foundTag = extractTagFromLocation(std::string(hdrs, hdrLen));
                                    }
                                }
                            } else if (statusCode == SCE_HTTP_STATUS_CODE_OK) {
                                std::string body;
                                char buf[1024];
                                while (!updateCancelRequested.load() && body.size() < 8192) {
                                    int n = sceHttpReadData(req, buf, sizeof(buf));
                                    if (n <= 0) break;
                                    body.append(buf, n);
                                }
                                foundTag = extractTagFromLocation(body);
                            }
                        }
                    }

                    if (updateMutex) SDL_LockMutex(updateMutex);
                    activeHttpReqId = 0;
                    if (updateMutex) SDL_UnlockMutex(updateMutex);
                    sceHttpDeleteRequest(req);
                }
                sceHttpDeleteConnection(conn);
            }
            sceHttpDeleteTemplate(tmpl);
        }
    }

    if (initedHttp) sceHttpTerm();
    if (initedSsl) sceSslTerm();
    if (initedNetCtl) sceNetCtlTerm();
    if (initedNet) sceNetTerm();
    if (loadedHttps) sceSysmoduleUnloadModule(SCE_SYSMODULE_HTTPS);
    if (loadedSsl) sceSysmoduleUnloadModule(SCE_SYSMODULE_SSL);
    if (loadedHttp) sceSysmoduleUnloadModule(SCE_SYSMODULE_HTTP);
    if (loadedNet) sceSysmoduleUnloadModule(SCE_SYSMODULE_NET);
#endif

    if (!foundTag.empty()) {
        foundVer = parseVersionTagCode(foundTag);
        if (foundVer > CURRENT_GAME_VERSION) {
            resultState = 2;
        } else if (foundVer > 0) {
            resultState = 1;
        }
    }

    if (updateMutex) SDL_LockMutex(updateMutex);
    onlineRemoteVersion = foundVer;
    onlineRemoteTag = foundTag;
    if (updateMutex) SDL_UnlockMutex(updateMutex);
    onlineCheckState.store(resultState);
}

void Game::update(float dt) {
    dt = clampf(dt, 0.0f, 0.033f);
    globalTimer += dt;
    pollInput();
    updateSecretCombo(dt);
    updateSnow(dt);

    if (statusBannerTimer > 0.0f) {
        statusBannerTimer = std::max(0.0f, statusBannerTimer - dt);
    }

    if (!onlineUpdateNotified && onlineCheckState.load() == 2) {
        onlineUpdateNotified = true;
        std::string rTag;
        if (updateMutex) SDL_LockMutex(updateMutex);
        rTag = onlineRemoteTag;
        if (updateMutex) SDL_UnlockMutex(updateMutex);
        statusBannerText = rTag.empty() ? "NEW GITHUB UPDATE AVAILABLE!" : ("UPDATE " + rTag + " ON GITHUB!");
        statusBannerColor = SDL_Color{120, 255, 165, 255};
        statusBannerTimer = 4.5f;
        if (state == GameState::TITLE) {
            versionNoticeOpen = true;
        }
        assets.playSfx(SfxId::POWERUP, saveData.sfxVol);
    }

    if (shakeTimer > 0.0f) {
        shakeTimer = std::max(0.0f, shakeTimer - dt);
    }
    if (novaFlashTimer > 0.0f) {
        novaFlashTimer = std::max(0.0f, novaFlashTimer - dt);
    }

    switch (state) {
        case GameState::TITLE: updateTitle(dt); break;
        case GameState::LEVEL_SELECT: updateLevelSelect(dt); break;
        case GameState::ACHIEVEMENTS: updateAchievements(dt); break;
        case GameState::OPTIONS: updateOptions(dt); break;
        case GameState::CREDITS: updateCredits(dt); break;
        case GameState::LEVEL_INTRO: updateLevelIntro(dt); break;
        case GameState::PLAYING: updatePlaying(dt); break;
        case GameState::PAUSED: updatePaused(dt); break;
        case GameState::LEVEL_CLEAR: updateLevelClear(dt); break;
        case GameState::GAME_OVER: updateGameOver(dt); break;
        case GameState::ENDING: updateEnding(dt); break;
    }
}

void Game::updateSnow(float dt) {
    float gustOffset = 0.0f;
    if (state == GameState::PLAYING && (level.biome == BiomeId::ICE || level.biome == BiomeId::CITADEL || level.biome == BiomeId::WONDERLAND || level.biome == BiomeId::OBSIDIAN || level.id == 23 || level.id >= 14 || level.mode == LevelMode::ENDLESS_SLEIGH)) {
        windGustTimer += dt;
        windStrength = std::sin(windGustTimer * 0.9f) * 28.0f;
        gustOffset = windStrength * 2.4f;
    } else {
        windStrength = 0.0f;
    }
    for (auto& s : snowBg) {
        s.x += (s.vx + gustOffset) * dt;
        s.y += s.vy * dt;
        if (s.y > VIRTUAL_H + 4) {
            s.y = -4.0f;
            s.x = static_cast<float>(std::rand() % VIRTUAL_W);
        }
        if (s.x < -4) s.x += VIRTUAL_W + 4;
        if (s.x > VIRTUAL_W + 4) s.x -= VIRTUAL_W + 4;
    }
}

void Game::updateTitle(float dt) {
    if (!particles.empty()) updateParticles(dt);
    if (versionNoticeOpen) {
        if (input.healPressed && onlineCheckState.load() != 0) {
            startOnlineUpdateCheck();
            assets.playSfx(SfxId::MENU_MOVE, saveData.sfxVol);
            return;
        }
        if (input.jumpPressed || input.dashPressed || input.startPressed || input.selectPressed || input.touchNovaPressed) {
            versionNoticeOpen = false;
            saveData.lastSeenVersion = CURRENT_GAME_VERSION;
            writeSave();
            assets.playSfx(SfxId::MENU_SELECT, saveData.sfxVol);
        }
        return;
    }
    if (menuUpPressed) {
        titleCursor = (titleCursor + 6) % 7;
        assets.playSfx(SfxId::MENU_MOVE, saveData.sfxVol);
    }
    if (menuDownPressed) {
        titleCursor = (titleCursor + 1) % 7;
        assets.playSfx(SfxId::MENU_MOVE, saveData.sfxVol);
    }
    if (input.jumpPressed || input.startPressed) {
        assets.playSfx(SfxId::MENU_SELECT, saveData.sfxVol);
        if (titleCursor == 0) {
            score = 0;
            int highest = 0;
            for (int i = 0; i < NUM_LEVELS; ++i) {
                if (saveData.levels[i].unlocked) highest = i;
            }
            if (saveData.levels[NUM_LEVELS - 1].cleared) highest = 0;
            startLevel(highest);
        } else if (titleCursor == 1) {
            state = GameState::LEVEL_SELECT;
        } else if (titleCursor == 2) {
            startEndlessSleigh();
        } else if (titleCursor == 3) {
            achievementsScroll = 0;
            state = GameState::ACHIEVEMENTS;
        } else if (titleCursor == 4) {
            optionsCursor = 0;
            state = GameState::OPTIONS;
        } else if (titleCursor == 5) {
            state = GameState::CREDITS;
        } else if (titleCursor == 6) {
            quitRequested = true;
        }
    }
}

void Game::updateLevelSelect(float dt) {
    if (menuUpPressed) {
        levelSelectCursor = (levelSelectCursor + NUM_LEVELS - 1) % NUM_LEVELS;
        assets.playSfx(SfxId::MENU_MOVE, saveData.sfxVol);
    }
    if (menuDownPressed) {
        levelSelectCursor = (levelSelectCursor + 1) % NUM_LEVELS;
        assets.playSfx(SfxId::MENU_MOVE, saveData.sfxVol);
    }
    if (menuLeftPressed || menuRightPressed) {
        int page = levelSelectCursor / 8;
        int local = levelSelectCursor % 8;
        int leftLim = (page == 0) ? 3 : 4;
        int pageEnd = std::min(NUM_LEVELS - 1, page * 8 + 7);
        if (pageEnd >= page * 8 + leftLim) {
            if (local < leftLim) {
                levelSelectCursor = std::min(pageEnd, page * 8 + leftLim + local);
            } else {
                levelSelectCursor = page * 8 + std::min(leftLim - 1, local - leftLim);
            }
        }
        assets.playSfx(SfxId::MENU_MOVE, saveData.sfxVol);
    }
    if (input.lPressed) {
        int pages = (NUM_LEVELS + 7) / 8;
        int page = (levelSelectCursor / 8 + pages - 1) % pages;
        levelSelectCursor = std::min(NUM_LEVELS - 1, page * 8 + (levelSelectCursor % 8));
        assets.playSfx(SfxId::MENU_MOVE, saveData.sfxVol);
    }
    if (input.rPressed) {
        int pages = (NUM_LEVELS + 7) / 8;
        int page = (levelSelectCursor / 8 + 1) % pages;
        levelSelectCursor = std::min(NUM_LEVELS - 1, page * 8 + (levelSelectCursor % 8));
        assets.playSfx(SfxId::MENU_MOVE, saveData.sfxVol);
    }
    if (input.selectPressed) {
        allUnlockedPractice = !allUnlockedPractice;
        assets.playSfx(SfxId::POWERUP, saveData.sfxVol);
    }
    if (input.dashPressed) {
        assets.playSfx(SfxId::MENU_MOVE, saveData.sfxVol);
        state = GameState::TITLE;
        return;
    }
    if (input.jumpPressed || input.startPressed) {
        if (allUnlockedPractice || saveData.levels[levelSelectCursor].unlocked) {
            assets.playSfx(SfxId::MENU_SELECT, saveData.sfxVol);
            score = 0;
            startLevel(levelSelectCursor);
        } else {
            assets.playSfx(SfxId::HURT, saveData.sfxVol);
        }
    }
}

void Game::updateAchievements(float dt) {
    if (input.dashPressed || input.jumpPressed || input.startPressed) {
        assets.playSfx(SfxId::MENU_SELECT, saveData.sfxVol);
        state = GameState::TITLE;
    }
}

void Game::updateOptions(float dt) {
    if (versionNoticeOpen) {
        if (input.healPressed && onlineCheckState.load() != 0) {
            startOnlineUpdateCheck();
            assets.playSfx(SfxId::MENU_MOVE, saveData.sfxVol);
            return;
        }
        if (input.jumpPressed || input.dashPressed || input.startPressed || input.selectPressed || input.touchNovaPressed) {
            versionNoticeOpen = false;
            saveData.lastSeenVersion = CURRENT_GAME_VERSION;
            writeSave();
            assets.playSfx(SfxId::MENU_SELECT, saveData.sfxVol);
        }
        return;
    }
    if (menuUpPressed) {
        optionsCursor = (optionsCursor + 5) % 6;
        assets.playSfx(SfxId::MENU_MOVE, saveData.sfxVol);
    }
    if (menuDownPressed) {
        optionsCursor = (optionsCursor + 1) % 6;
        assets.playSfx(SfxId::MENU_MOVE, saveData.sfxVol);
    }
    if (optionsCursor == 0 && (menuLeftPressed || menuRightPressed)) {
        saveData.musicVol = std::clamp(saveData.musicVol + (menuRightPressed ? 10 : -10), 0, 100);
        assets.setMusicVolume(saveData.musicVol);
        assets.playSfx(SfxId::MENU_MOVE, saveData.sfxVol);
        writeSave();
    } else if (optionsCursor == 1 && (menuLeftPressed || menuRightPressed)) {
        saveData.sfxVol = std::clamp(saveData.sfxVol + (menuRightPressed ? 10 : -10), 0, 100);
        assets.playSfx(SfxId::MENU_SELECT, saveData.sfxVol);
        writeSave();
    } else if (optionsCursor == 2 && (input.jumpPressed || menuLeftPressed || menuRightPressed)) {
        allUnlockedPractice = !allUnlockedPractice;
        assets.playSfx(SfxId::POWERUP, saveData.sfxVol);
    } else if (optionsCursor == 3 && (input.jumpPressed || menuLeftPressed || menuRightPressed)) {
        int dir = menuLeftPressed ? -1 : 1;
        for (int step = 1; step <= 3; ++step) {
            int cand = (saveData.selectedSkin + dir * step + 30) % 3;
            if (isSkinUnlocked(cand)) {
                saveData.selectedSkin = cand;
                break;
            }
        }
        assets.playSfx(SfxId::MENU_SELECT, saveData.sfxVol);
        writeSave();
    } else if (optionsCursor == 4 && (input.jumpPressed || menuRightPressed || input.startPressed)) {
        versionNoticeOpen = true;
        assets.playSfx(SfxId::MENU_SELECT, saveData.sfxVol);
        return;
    }
    if (input.dashPressed || (optionsCursor == 5 && (input.jumpPressed || input.startPressed))) {
        assets.playSfx(SfxId::MENU_SELECT, saveData.sfxVol);
        writeSave();
        state = GameState::TITLE;
    }
}

void Game::updateCredits(float dt) {
    if (input.jumpPressed || input.dashPressed || input.startPressed) {
        assets.playSfx(SfxId::MENU_SELECT, saveData.sfxVol);
        state = GameState::TITLE;
    }
}

void Game::updateLevelIntro(float dt) {
    stateTimer -= dt;
    if (stateTimer <= 0.0f || input.jumpPressed || input.startPressed) {
        state = GameState::PLAYING;
        if (isBossStage(level.id)) {
            triggerBossDialogue(level.id, false);
        }
    }
}

void Game::updatePlaying(float dt) {
    if (dialogueActive) {
        updateParticles(dt);
        if (input.jumpPressed || input.startPressed || input.touchNovaPressed) {
            assets.playSfx(SfxId::MENU_SELECT, saveData.sfxVol);
            dialogueIdx++;
            if (dialogueIdx >= static_cast<int>(dialogueQueue.size())) {
                dialogueActive = false;
                if (dialogueVictoryPending) {
                    dialogueVictoryPending = false;
                    completeLevel();
                }
            }
        }
        return;
    }

    if (input.startPressed) {
        pauseCursor = 0;
        state = GameState::PAUSED;
        Mix_PauseMusic();
        assets.playSfx(SfxId::PAUSE, saveData.sfxVol);
        return;
    }

    if ((input.lPressed || input.rPressed || input.touchNovaPressed) && player.bellCharge >= 100) {
        triggerBellNova();
    }

    if (comboTimer > 0.0f) {
        comboTimer -= dt;
        if (comboTimer <= 0.0f) comboCount = 0;
    }

    updatePlatforms(dt);
    updateCrumbles(dt);

    if (level.mode == LevelMode::SLEIGH || level.mode == LevelMode::ENDLESS_SLEIGH) {
        updateSleighPlayer(dt);
        if (level.mode == LevelMode::ENDLESS_SLEIGH) {
            updateEndlessSleigh(dt);
        }
    } else {
        updatePlatformPlayer(dt);
    }

    updateEnemies(dt);
    updateProjectiles(dt);
    updatePickups(dt);
    updateChimneys(dt);
    updateParticles(dt);
    updateCamera(dt);

    bool hasBoss = isBossStage(level.id);
    if (hasBoss) {
        bool bossAlive = false;
        for (const auto& e : level.enemies) {
            if (isBossEnemy(e.kind) && e.alive) {
                bossAlive = true;
                break;
            }
        }
        if (bossAlive) {
            bossSupplyTimer -= dt;
            if (bossSupplyTimer <= 0.0f) {
                bossSupplyTimer = (level.id == 31) ? 6.0f : ((level.id >= 23) ? 8.0f : 10.5f);
                int activeCount = 0;
                bool hasStar = false;
                for (const auto& pk : level.pickups) {
                    if (!pk.collected) {
                        activeCount++;
                        if (pk.kind == PickupKind::STAR) hasStar = true;
                    }
                }
                int maxPickups = (level.id >= 27) ? 3 : 2;
                if (activeCount < maxPickups) {
                    PickupObj pk;
                    if (level.id == 31 && !hasStar) {
                        pk.kind = PickupKind::STAR;
                    } else if (level.id >= 27) {
                        int rChoice = std::rand() % 5;
                        pk.kind = (rChoice == 0) ? PickupKind::COCOA
                                : ((rChoice <= 2) ? PickupKind::STAR
                                : ((rChoice == 3) ? PickupKind::TRIPLE_SHOT : PickupKind::MAGNET_BELL));
                    } else {
                        int rChoice = std::rand() % 3;
                        pk.kind = (rChoice == 0) ? PickupKind::COCOA : ((rChoice == 1) ? PickupKind::STAR : PickupKind::TRIPLE_SHOT);
                    }
                    pk.colorVariant = 0;
                    if (level.mode == LevelMode::SLEIGH) {
                        pk.x = static_cast<float>(96 + (std::rand() % 140));
                        pk.y = static_cast<float>((4 + (std::rand() % 4)) * TILE_SIZE);
                    } else {
                        int spawnCols[4] = {6, 14, 15, 23};
                        pk.x = static_cast<float>(spawnCols[std::rand() % 4] * TILE_SIZE);
                        pk.y = (pk.x > 160.0f && pk.x < 300.0f) ? 6.0f * TILE_SIZE : 8.0f * TILE_SIZE;
                    }
                    pk.baseY = pk.y;
                    pk.phase = 0.0f;
                    pk.collected = false;
                    level.pickups.push_back(pk);
                    spawnSparkles(pk.x + 8.0f, pk.y + 8.0f, 8, SDL_Color{255, 230, 90, 255});
                }
            }
        } else {
            triggerBossDialogue(level.id, true);
        }
    } else if (level.mode == LevelMode::SLEIGH) {
        if (player.x >= level.exitX) {
            completeLevel();
        }
    } else if (level.mode == LevelMode::PLATFORM) {
        if (aabbOverlap(player.x + 2, player.y + 2, 12, 14, level.exitX, level.exitY - 4, 24, 20)) {
            completeLevel();
        }
    }
}

void Game::updateEndlessSleigh(float dt) {
    float step = level.scrollSpeed * dt;
    endlessDistPx += step;
    endlessSpawnDist -= step;
    int distMeters = static_cast<int>(endlessDistPx / 12.0f);
    level.scrollSpeed = std::min(235.0f, 98.0f + distMeters * 0.095f);
    if (distMeters >= 800) {
        unlockAchievement(8, "ENDLESS MARATHON");
    }

    for (auto& ch : level.chimneys) {
        ch.x -= step;
    }
    level.chimneys.erase(
        std::remove_if(level.chimneys.begin(), level.chimneys.end(), [](const ChimneyObj& c) { return c.x < -64.0f; }),
        level.chimneys.end()
    );

    for (auto& pk : level.pickups) {
        pk.x -= step;
    }
    level.pickups.erase(
        std::remove_if(level.pickups.begin(), level.pickups.end(), [](const PickupObj& p) { return p.collected || p.x < -48.0f; }),
        level.pickups.end()
    );

    for (auto& e : level.enemies) {
        e.x -= step;
        e.startX -= step;
        e.patrolMinX -= step;
        e.patrolMaxX -= step;
    }
    level.enemies.erase(
        std::remove_if(level.enemies.begin(), level.enemies.end(), [](const EnemyObj& e) { return !e.alive || e.x < -64.0f; }),
        level.enemies.end()
    );

    if (endlessSpawnDist <= 0.0f) {
        endlessWaveCount++;
        endlessSpawnDist = std::max(145.0f, 235.0f - level.scrollSpeed * 0.35f);
        float spawnX = 496.0f;

        if (endlessWaveCount % 2 == 1) {
            ChimneyObj ch;
            ch.x = spawnX + 32.0f;
            ch.y = 11.0f * TILE_SIZE;
            ch.width = 32;
            ch.delivered = false;
            ch.animTimer = 0.0f;
            level.chimneys.push_back(ch);
            totalChimneys++;
        }

        int arcY = 48 + (endlessWaveCount % 4) * 20;
        for (int i = 0; i < 3; ++i) {
            PickupObj pk;
            pk.kind = PickupKind::PRESENT;
            pk.colorVariant = (endlessWaveCount + i) % 7;
            pk.x = spawnX + i * 22.0f;
            pk.y = static_cast<float>(arcY + ((i == 1) ? -12 : 0));
            pk.baseY = pk.y;
            pk.phase = static_cast<float>(i * 0.5f);
            pk.collected = false;
            level.pickups.push_back(pk);
            totalPresents++;
        }

        if (endlessWaveCount % 4 == 0) {
            PickupObj pu;
            int r = std::rand() % 4;
            pu.kind = (r == 0) ? PickupKind::STAR : ((r == 1) ? PickupKind::COCOA : ((r == 2) ? PickupKind::MAGNET_BELL : PickupKind::TRIPLE_SHOT));
            pu.colorVariant = 0;
            pu.x = spawnX + 76.0f;
            pu.y = static_cast<float>(64 + (std::rand() % 56));
            pu.baseY = pu.y;
            pu.phase = 0.0f;
            pu.collected = false;
            level.pickups.push_back(pu);
        }

        EnemyObj f;
        int waveType = endlessWaveCount % 7;
        if (waveType == 0) f.kind = EnemyKind::BOMB_PRESENT;
        else if (waveType == 1) f.kind = EnemyKind::FROST_WRAITH;
        else if (waveType == 2) f.kind = EnemyKind::SPIN_SAW;
        else if (waveType == 3) f.kind = EnemyKind::SPOOKY_GHOST;
        else if (waveType == 4) f.kind = EnemyKind::SNOWFLAKE_FLY;
        else f.kind = EnemyKind::NIGHT_BIRD;
        f.x = spawnX + 48.0f;
        f.y = static_cast<float>(42 + ((endlessWaveCount * 29) % 96));
        f.startX = f.x;
        f.startY = f.y;
        f.patrolMinX = f.x - 42.0f;
        f.patrolMaxX = f.x + 42.0f;
        f.vx = -38.0f;
        f.vy = 0.0f;
        f.hp = (f.kind == EnemyKind::SNOWFLAKE_FLY || f.kind == EnemyKind::FROST_WRAITH || f.kind == EnemyKind::SPOOKY_GHOST) ? 2 : 1;
        f.maxHp = f.hp;
        f.facing = -1;
        f.state = 0;
        f.timer = 0.0f;
        f.shootTimer = 1.4f;
        f.animTime = 0.0f;
        f.hurtFlash = 0.0f;
        f.alive = true;
        level.enemies.push_back(f);

        if (endlessWaveCount % 3 == 2) {
            EnemyObj ic = f;
            ic.kind = (endlessWaveCount % 6 == 2) ? EnemyKind::SPIN_SAW : EnemyKind::NIGHT_BIRD;
            ic.x = spawnX + 88.0f;
            ic.y = static_cast<float>(48 + (endlessWaveCount % 3) * 24);
            ic.startX = ic.x;
            ic.startY = ic.y;
            ic.patrolMinX = ic.x - 48.0f;
            ic.patrolMaxX = ic.x + 48.0f;
            ic.hp = (ic.kind == EnemyKind::SPIN_SAW) ? 99 : 2;
            level.enemies.push_back(ic);
        }
        if (endlessWaveCount >= 4 && endlessWaveCount % 4 == 3) {
            EnemyObj fl = f;
            fl.kind = EnemyKind::FLAME_JET;
            fl.x = spawnX + 104.0f;
            fl.y = 13.0f * TILE_SIZE;
            fl.startX = fl.x;
            fl.startY = fl.y;
            fl.patrolMinX = fl.x;
            fl.patrolMaxX = fl.x;
            fl.hp = 99;
            level.enemies.push_back(fl);
        }
    }
}

void Game::updatePaused(float dt) {
    if (input.startPressed || input.dashPressed) {
        Mix_ResumeMusic();
        assets.playSfx(SfxId::MENU_SELECT, saveData.sfxVol);
        state = GameState::PLAYING;
        return;
    }
    if (menuUpPressed) {
        pauseCursor = (pauseCursor + 3) % 4;
        assets.playSfx(SfxId::MENU_MOVE, saveData.sfxVol);
    }
    if (menuDownPressed) {
        pauseCursor = (pauseCursor + 1) % 4;
        assets.playSfx(SfxId::MENU_MOVE, saveData.sfxVol);
    }
    if (input.jumpPressed) {
        assets.playSfx(SfxId::MENU_SELECT, saveData.sfxVol);
        if (pauseCursor == 0) {
            Mix_ResumeMusic();
            state = GameState::PLAYING;
        } else if (pauseCursor == 1) {
            Mix_ResumeMusic();
            restartCurrentLevel();
        } else if (pauseCursor == 2) {
            Mix_HaltMusic();
            assets.playBgm(BgmId::MENU, saveData.musicVol);
            camX = 0.0f;
            camY = 0.0f;
            state = GameState::LEVEL_SELECT;
        } else {
            Mix_HaltMusic();
            assets.playBgm(BgmId::MENU, saveData.musicVol);
            camX = 0.0f;
            camY = 0.0f;
            state = GameState::TITLE;
        }
    }
}

void Game::updateLevelClear(float dt) {
    stateTimer += dt;
    updateParticles(dt);
    if (stateTimer > 0.6f && (input.jumpPressed || input.startPressed)) {
        assets.playSfx(SfxId::MENU_SELECT, saveData.sfxVol);
        if (currentLevelIdx + 1 < NUM_LEVELS) {
            startLevel(currentLevelIdx + 1);
        } else {
            state = GameState::ENDING;
            stateTimer = 0.0f;
            endingFireworkTimer = 0.3f;
            particles.clear();
            assets.playBgm(BgmId::FINALE, saveData.musicVol);
        }
    } else if (stateTimer > 0.6f && input.dashPressed) {
        assets.playSfx(SfxId::MENU_MOVE, saveData.sfxVol);
        assets.playBgm(BgmId::MENU, saveData.musicVol);
        camX = 0.0f;
        camY = 0.0f;
        state = GameState::LEVEL_SELECT;
    }
}

void Game::updateGameOver(float dt) {
    if (menuUpPressed) {
        gameOverCursor = (gameOverCursor + 2) % 3;
        assets.playSfx(SfxId::MENU_MOVE, saveData.sfxVol);
    }
    if (menuDownPressed) {
        gameOverCursor = (gameOverCursor + 1) % 3;
        assets.playSfx(SfxId::MENU_MOVE, saveData.sfxVol);
    }
    if (input.jumpPressed || input.startPressed) {
        assets.playSfx(SfxId::MENU_SELECT, saveData.sfxVol);
        if (gameOverCursor == 0) {
            if (level.mode == LevelMode::ENDLESS_SLEIGH) {
                startEndlessSleigh();
            } else {
                startLevel(currentLevelIdx);
            }
        } else if (gameOverCursor == 1) {
            assets.playBgm(BgmId::MENU, saveData.musicVol);
            camX = 0.0f;
            camY = 0.0f;
            state = GameState::LEVEL_SELECT;
        } else {
            assets.playBgm(BgmId::MENU, saveData.musicVol);
            camX = 0.0f;
            camY = 0.0f;
            state = GameState::TITLE;
        }
    }
}

void Game::updateEnding(float dt) {
    stateTimer += dt;
    endingFireworkTimer -= dt;
    if (endingFireworkTimer <= 0.0f) {
        endingFireworkTimer = 0.65f;
        float fx = 40.0f + static_cast<float>(std::rand() % (VIRTUAL_W - 80));
        float fy = 36.0f + static_cast<float>(std::rand() % 90);
        spawnExplosion(fx, fy, 3);
        SDL_Color cols[] = {
            {255, 90, 90, 255}, {90, 255, 140, 255}, {255, 225, 80, 255}, {120, 215, 255, 255}
        };
        spawnSparkles(fx, fy, 12, cols[std::rand() % 4]);
    }
    updateParticles(dt);

    if (stateTimer > 1.2f && input.jumpPressed) {
        assets.playSfx(SfxId::MENU_SELECT, saveData.sfxVol);
        assets.playBgm(BgmId::MENU, saveData.musicVol);
        camX = 0.0f;
        camY = 0.0f;
        state = GameState::TITLE;
    } else if (stateTimer > 1.2f && input.actionPressed) {
        assets.playSfx(SfxId::MENU_SELECT, saveData.sfxVol);
        score = 0;
        startLevel(0);
    }
}

void Game::completeLevel() {
    assets.playSfx(SfxId::WIN, saveData.sfxVol);
    int bonus = 500 + player.hp * 100 + chimneysLit * 200;
    score += bonus;

    int stars = 1;
    if (totalChimneys == 0 || chimneysLit >= totalChimneys) stars = 2;
    if (stars == 2 && (totalPresents == 0 || presentsCollected * 10 >= totalPresents * 7) && damageTaken <= 1) {
        stars = 3;
    }
    if (level.mode == LevelMode::BOSS || level.id == 11) {
        stars = (damageTaken <= 2) ? 3 : 2;
    }

    auto& prog = saveData.levels[currentLevelIdx];
    prog.unlocked = true;
    prog.cleared = true;
    prog.stars = std::max(prog.stars, stars);
    prog.bestScore = std::max(prog.bestScore, score);
    if (currentLevelIdx + 1 < NUM_LEVELS) {
        saveData.levels[currentLevelIdx + 1].unlocked = true;
    }

    if (saveData.levels[0].cleared) saveData.achievementsMask |= (1u << 0);
    if (saveData.totalChimneysLifetime >= 30) saveData.achievementsMask |= (1u << 1);
    if (saveData.levels[2].cleared && saveData.levels[6].cleared && saveData.levels[10].cleared &&
        saveData.levels[13].cleared && saveData.levels[14].cleared &&
        saveData.levels[18].cleared && saveData.levels[22].cleared &&
        saveData.levels[26].cleared && saveData.levels[30].cleared) {
        saveData.achievementsMask |= (1u << 2);
    }
    if (saveData.levels[7].cleared) saveData.achievementsMask |= (1u << 3);
    if (saveData.levels[11].cleared) saveData.achievementsMask |= (1u << 4);
    if (saveData.levels[15].cleared) saveData.achievementsMask |= (1u << 5);
    if (isBossStage(level.id) && damageTaken == 0) {
        saveData.achievementsMask |= (1u << 6);
    }
    if (getTotalStars() >= 72) saveData.achievementsMask |= (1u << 9);
    if (saveData.levels[19].cleared) saveData.achievementsMask |= (1u << 10);
    if (saveData.levels[31].cleared) saveData.achievementsMask |= (1u << 11);

    writeSave();

    spawnSparkles(player.x + 8.0f, player.y + 8.0f, 24, SDL_Color{255, 230, 85, 255});
    state = GameState::LEVEL_CLEAR;
    stateTimer = 0.0f;
}

uint8_t Game::getTileSolid(int tx, int ty) const {
    if (tx < 0 || tx >= level.width) return TILE_SOLID;
    if (ty < 0) return TILE_EMPTY;
    if (ty >= level.height) return TILE_EMPTY;
    return level.solid[ty * level.width + tx];
}

bool Game::isTileSolidForBody(int tx, int ty, bool includeOneWay, float prevBottom, bool dropThrough) const {
    uint8_t s = getTileSolid(tx, ty);
    if (s == TILE_SOLID || s == TILE_ICE_SLIP || s == TILE_CONVEYOR_R || s == TILE_CONVEYOR_L || s == TILE_SPRING) {
        return true;
    }
    if (s == TILE_CRUMBLE) {
        for (const auto& ct : level.crumbles) {
            if (ct.tx == tx && ct.ty == ty) {
                return ct.state != 2;
            }
        }
        return true;
    }
    if (s == TILE_ONEWAY && includeOneWay && !dropThrough) {
        float tileTop = static_cast<float>(ty * TILE_SIZE);
        return prevBottom <= tileTop + 4.0f;
    }
    return false;
}

bool Game::querySleighTiles(float x, float y, bool& outHazard) const {
    outHazard = false;
    bool hitSolid = false;
    float hx = x + 6.0f;
    float hy = y + 3.0f;
    float hw = 36.0f;
    float hh = 14.0f;
    int minTx = static_cast<int>(std::floor(hx / TILE_SIZE));
    int maxTx = static_cast<int>(std::floor((hx + hw - 0.1f) / TILE_SIZE));
    int minTy = static_cast<int>(std::floor(hy / TILE_SIZE));
    int maxTy = static_cast<int>(std::floor((hy + hh - 0.1f) / TILE_SIZE));
    for (int ty = minTy; ty <= maxTy; ++ty) {
        for (int tx = minTx; tx <= maxTx; ++tx) {
            uint8_t s = getTileSolid(tx, ty);
            if (s == TILE_SPIKE || s == TILE_FIRE || (s == TILE_POP_SPIKE && isPopSpikeActive())) {
                outHazard = true;
            } else if (s == TILE_SOLID || s == TILE_ICE_SLIP || s == TILE_CONVEYOR_R ||
                       s == TILE_CONVEYOR_L || s == TILE_SPRING) {
                hitSolid = true;
            }
        }
    }
    return hitSolid;
}

void Game::resolveMapCollisionX(float& x, float& y, float w, float h, float& vx) {
    int topT = static_cast<int>(std::floor((y + 1.0f) / TILE_SIZE));
    int botT = static_cast<int>(std::floor((y + h - 1.0f) / TILE_SIZE));
    if (vx > 0.0f) {
        int rightT = static_cast<int>(std::floor((x + w) / TILE_SIZE));
        for (int ty = topT; ty <= botT; ++ty) {
            if (isTileSolidForBody(rightT, ty, false, y + h, false)) {
                x = static_cast<float>(rightT * TILE_SIZE) - w;
                vx = 0.0f;
                break;
            }
        }
    } else if (vx < 0.0f) {
        int leftT = static_cast<int>(std::floor(x / TILE_SIZE));
        for (int ty = topT; ty <= botT; ++ty) {
            if (isTileSolidForBody(leftT, ty, false, y + h, false)) {
                x = static_cast<float>((leftT + 1) * TILE_SIZE);
                vx = 0.0f;
                break;
            }
        }
    }
}

void Game::resolveMapCollisionY(float& x, float& y, float w, float h, float prevBottom, float& vy, bool& onGround,
                                bool& onIce, bool& onOneWay, bool dropThrough, int& conveyorDir,
                                bool& hitSpring, bool& hitHazard) {
    int leftT = static_cast<int>(std::floor((x + 1.0f) / TILE_SIZE));
    int rightT = static_cast<int>(std::floor((x + w - 1.0f) / TILE_SIZE));
    onGround = false;
    onIce = false;
    onOneWay = false;
    conveyorDir = 0;
    hitSpring = false;
    hitHazard = false;

    if (vy >= 0.0f) {
        int prevBotT = static_cast<int>(std::floor((prevBottom - 0.5f) / TILE_SIZE));
        int botT = static_cast<int>(std::floor((y + h) / TILE_SIZE));
        bool hitSolidTile = false;
        bool hitOneWayTile = false;
        for (int ty = prevBotT; ty <= botT; ++ty) {
            bool landedOnRow = false;
            for (int tx = leftT; tx <= rightT; ++tx) {
                uint8_t rawS = getTileSolid(tx, ty);
                if (rawS == TILE_SPIKE || rawS == TILE_FIRE || (rawS == TILE_POP_SPIKE && isPopSpikeActive())) {
                    hitHazard = true;
                }
                if (isTileSolidForBody(tx, ty, true, prevBottom, dropThrough)) {
                    y = static_cast<float>(ty * TILE_SIZE) - h;
                    vy = 0.0f;
                    onGround = true;
                    landedOnRow = true;
                    if (rawS == TILE_ONEWAY) hitOneWayTile = true;
                    else hitSolidTile = true;
                    if (rawS == TILE_ICE_SLIP) onIce = true;
                    if (rawS == TILE_CONVEYOR_R) conveyorDir = 1;
                    if (rawS == TILE_CONVEYOR_L) conveyorDir = -1;
                    if (rawS == TILE_SPRING) hitSpring = true;
                    if (rawS == TILE_CRUMBLE) {
                        for (auto& ct : level.crumbles) {
                            if (ct.tx == tx && ct.ty == ty && ct.state == 0) {
                                ct.state = 1;
                                ct.timer = 0.65f;
                            }
                        }
                    }
                }
            }
            if (landedOnRow) break;
        }
        onOneWay = hitOneWayTile && !hitSolidTile;
    } else {
        int topT = static_cast<int>(std::floor(y / TILE_SIZE));
        for (int tx = leftT; tx <= rightT; ++tx) {
            if (isTileSolidForBody(tx, topT, false, y + h, false)) {
                y = static_cast<float>((topT + 1) * TILE_SIZE);
                vy = 0.0f;
                break;
            }
        }
    }

    int bodyTop = static_cast<int>(std::floor((y + 3.0f) / TILE_SIZE));
    int bodyBot = static_cast<int>(std::floor((y + h - 3.0f) / TILE_SIZE));
    int bodyLeft = static_cast<int>(std::floor((x + 2.0f) / TILE_SIZE));
    int bodyRight = static_cast<int>(std::floor((x + w - 2.0f) / TILE_SIZE));
    for (int ty = bodyTop; ty <= bodyBot; ++ty) {
        for (int tx = bodyLeft; tx <= bodyRight; ++tx) {
            uint8_t s = getTileSolid(tx, ty);
            if (s == TILE_SPIKE || s == TILE_FIRE || (s == TILE_POP_SPIKE && isPopSpikeActive())) {
                hitHazard = true;
            }
        }
    }
}

void Game::updatePlatforms(float dt) {
    for (auto& mp : level.platforms) {
        float prevX = mp.x;
        float prevY = mp.y;
        float distX = mp.endX - mp.startX;
        float distY = mp.endY - mp.startY;
        float len = std::sqrt(distX * distX + distY * distY);
        if (len < 1.0f) len = 1.0f;
        mp.t += mp.dir * (mp.speed / len) * dt;
        if (mp.t >= 1.0f) {
            mp.t = 1.0f;
            mp.dir = -1;
        } else if (mp.t <= 0.0f) {
            mp.t = 0.0f;
            mp.dir = 1;
        }
        float smooth = mp.t * mp.t * (3.0f - 2.0f * mp.t);
        mp.x = mp.startX + distX * smooth;
        mp.y = mp.startY + distY * smooth;
        mp.dx = mp.x - prevX;
        mp.dy = mp.y - prevY;
    }
}

void Game::updateCrumbles(float dt) {
    for (auto& ct : level.crumbles) {
        if (ct.state == 1) {
            ct.timer -= dt;
            if (ct.timer <= 0.0f) {
                ct.state = 2;
                ct.timer = 2.4f;
                spawnSmoke(static_cast<float>(ct.tx * TILE_SIZE + 8), static_cast<float>(ct.ty * TILE_SIZE + 8), 3);
            }
        } else if (ct.state == 2) {
            ct.timer -= dt;
            if (ct.timer <= 0.0f) {
                ct.state = 0;
                ct.timer = 0.0f;
            }
        }
    }
}

void Game::updatePlatformPlayer(float dt) {
    player.animTimer += dt;
    if (player.invulnTimer > 0.0f) player.invulnTimer = std::max(0.0f, player.invulnTimer - dt);
    if (player.starTimer > 0.0f) player.starTimer = std::max(0.0f, player.starTimer - dt);
    if (player.magnetTimer > 0.0f) player.magnetTimer = std::max(0.0f, player.magnetTimer - dt);
    if (player.tripleTimer > 0.0f) player.tripleTimer = std::max(0.0f, player.tripleTimer - dt);
    if (player.dashCooldown > 0.0f) player.dashCooldown = std::max(0.0f, player.dashCooldown - dt);
    if (player.throwCooldown > 0.0f) player.throwCooldown = std::max(0.0f, player.throwCooldown - dt);
    if (player.dropThroughTimer > 0.0f) {
        player.dropThroughTimer -= dt;
        if (player.dropThroughTimer <= 0.0f) player.dropThrough = false;
    }

    if (input.healPressed && player.cocoaReserve > 0 && player.hp < player.maxHp) {
        player.cocoaReserve--;
        player.hp++;
        assets.playSfx(SfxId::POWERUP, saveData.sfxVol);
        addFloatingText("+1 HEART!", player.x, player.y - 10.0f, SDL_Color{255, 160, 180, 255});
    }

    if (player.standingPlatform >= 0 && player.standingPlatform < static_cast<int>(level.platforms.size())) {
        const auto& mp = level.platforms[player.standingPlatform];
        player.x += mp.dx;
        player.y += mp.dy;
    }

    int moveDir = 0;
    if (input.left) moveDir -= 1;
    if (input.right) moveDir += 1;
    if (moveDir != 0) player.facing = moveDir;

    if (input.dashPressed && player.dashCooldown <= 0.0f && player.dashTimer <= 0.0f) {
        player.dashTimer = 0.16f;
        player.dashCooldown = 0.62f;
        player.vx = player.facing * 290.0f;
        player.vy = 0.0f;
        assets.playSfx(SfxId::DASH, saveData.sfxVol);
        spawnSparkles(player.x + 8.0f, player.y + 8.0f, 8, SDL_Color{255, 240, 140, 255});
    }

    if (input.actionPressed && player.throwCooldown <= 0.0f) {
        bool starPower = (player.starTimer > 0.0f);
        player.throwCooldown = starPower ? 0.13f : ((player.tripleTimer > 0.0f) ? 0.22f : 0.28f);
        int shots = (starPower || player.tripleTimer > 0.0f) ? 3 : 1;
        float shotVys[3] = {-35.0f, -85.0f, 15.0f};
        float shotSpeed = starPower ? 268.0f : 235.0f;
        for (int s = 0; s < shots; ++s) {
            Projectile pr;
            pr.fromPlayer = true;
            pr.kind = starPower ? 9 : 0;
            pr.x = player.x + (player.facing > 0 ? 12.0f : -2.0f);
            pr.y = player.y + 4.0f;
            pr.vx = player.facing * shotSpeed;
            pr.vy = shotVys[s];
            pr.life = 1.15f;
            pr.active = true;
            projectiles.push_back(pr);
        }
        assets.playSfx(SfxId::THROW, saveData.sfxVol);
    }

    if (player.onGround) {
        player.coyoteTimer = 0.11f;
    } else {
        player.coyoteTimer = std::max(0.0f, player.coyoteTimer - dt);
    }

    if (input.jumpPressed) {
        if (input.down && player.onGround && (player.onOneWay || player.standingPlatform >= 0)) {
            player.dropThrough = true;
            player.dropThroughTimer = 0.22f;
            player.onGround = false;
            player.onOneWay = false;
            player.standingPlatform = -1;
        } else {
            player.jumpBufferTimer = 0.12f;
        }
    } else {
        player.jumpBufferTimer = std::max(0.0f, player.jumpBufferTimer - dt);
    }

    if (player.dashTimer > 0.0f) {
        player.dashTimer -= dt;
        player.vx = player.facing * 290.0f;
        player.vy = 0.0f;
        if (static_cast<int>(globalTimer * 60.0f) % 2 == 0) {
            spawnSparkles(player.x + 8.0f, player.y + 8.0f, 1, SDL_Color{255, 225, 110, 255});
        }
    } else {
        float maxSpeed = (player.starTimer > 0.0f) ? 168.0f : 138.0f;
        if (player.onIce) maxSpeed *= 1.15f;
        float accel = player.onGround ? (player.onIce ? 340.0f : 980.0f) : 640.0f;
        float decel = player.onGround ? (player.onIce ? 130.0f : 1050.0f) : 280.0f;

        if (moveDir != 0) {
            float target = moveDir * maxSpeed;
            if (player.vx < target) player.vx = std::min(target, player.vx + accel * dt);
            else if (player.vx > target) player.vx = std::max(target, player.vx - accel * dt);
        } else {
            if (player.vx > 0.0f) player.vx = std::max(0.0f, player.vx - decel * dt);
            else if (player.vx < 0.0f) player.vx = std::min(0.0f, player.vx + decel * dt);
        }

        if (player.jumpBufferTimer > 0.0f && player.coyoteTimer > 0.0f) {
            player.vy = -332.0f;
            player.onGround = false;
            player.coyoteTimer = 0.0f;
            player.jumpBufferTimer = 0.0f;
            player.standingPlatform = -1;
            assets.playSfx(SfxId::JUMP, saveData.sfxVol);
        }

        if (input.jumpReleased && player.vy < -120.0f) {
            player.vy *= 0.55f;
        }

        player.vy = std::min(430.0f, player.vy + 880.0f * dt);
    }

    constexpr float PW = 12.0f;
    constexpr float PH = 15.0f;
    float bx = player.x + 2.0f;
    float by = player.y + 1.0f;
    float prevBottom = by + PH;

    bx += player.vx * dt;
    if (std::fabs(windStrength) > 16.0f && !isBossStage(level.id) && level.id >= 14) {
        bx += windStrength * 0.48f * dt;
    }
    resolveMapCollisionX(bx, by, PW, PH, player.vx);

    by += player.vy * dt;
    bool hitGround = false;
    bool hitIce = false;
    bool hitOneWay = false;
    int conveyorDir = 0;
    bool hitSpring = false;
    bool hitHazard = false;
    resolveMapCollisionY(bx, by, PW, PH, prevBottom, player.vy, hitGround, hitIce, hitOneWay,
                         player.dropThrough, conveyorDir, hitSpring, hitHazard);

    player.standingPlatform = -1;
    if (!hitGround && player.vy >= 0.0f && !player.dropThrough) {
        for (size_t i = 0; i < level.platforms.size(); ++i) {
            const auto& mp = level.platforms[i];
            float pw = static_cast<float>(mp.widthTiles * TILE_SIZE);
            float prevMpY = mp.y - mp.dy;
            if (bx + PW > mp.x + 1.0f && bx < mp.x + pw - 1.0f &&
                prevBottom <= prevMpY + 6.0f && by + PH >= mp.y - 1.0f) {
                by = mp.y - PH;
                player.vy = 0.0f;
                hitGround = true;
                hitOneWay = true;
                player.standingPlatform = static_cast<int>(i);
                break;
            }
        }
    }

    player.x = clampf(bx - 2.0f, 0.0f, static_cast<float>(level.width * TILE_SIZE - 16));
    player.y = by - 1.0f;
    player.onGround = hitGround;
    player.onIce = hitIce;
    player.onOneWay = hitOneWay;

    if (conveyorDir != 0) {
        player.x += conveyorDir * 68.0f * dt;
        player.x = clampf(player.x, 0.0f, static_cast<float>(level.width * TILE_SIZE - 16));
    }

    if (hitSpring) {
        player.vy = -495.0f;
        player.onGround = false;
        player.dashCooldown = 0.0f;
        assets.playSfx(SfxId::SPRING, saveData.sfxVol);
        spawnSparkles(player.x + 8.0f, player.y + 14.0f, 8, SDL_Color{255, 110, 120, 255});
    }

    if (hitHazard) {
        hurtPlayer(1, -static_cast<float>(player.facing));
    }

    if (player.onGround && player.standingPlatform == -1 && !hitHazard && !hitSpring) {
        int footTx = static_cast<int>((player.x + 8.0f) / TILE_SIZE);
        int footTy = static_cast<int>((player.y + 17.0f) / TILE_SIZE);
        uint8_t under = getTileSolid(footTx, footTy);
        if (under == TILE_SOLID || under == TILE_ICE_SLIP) {
            player.safeX = static_cast<float>(footTx * TILE_SIZE);
            player.safeY = player.y;
        }
    }

    if (player.y > static_cast<float>(level.height * TILE_SIZE + 12)) {
        loseLife();
    }
}

void Game::updateSleighPlayer(float dt) {
    player.animTimer += dt;
    if (player.invulnTimer > 0.0f) player.invulnTimer = std::max(0.0f, player.invulnTimer - dt);
    if (player.starTimer > 0.0f) player.starTimer = std::max(0.0f, player.starTimer - dt);
    if (player.magnetTimer > 0.0f) player.magnetTimer = std::max(0.0f, player.magnetTimer - dt);
    if (player.tripleTimer > 0.0f) player.tripleTimer = std::max(0.0f, player.tripleTimer - dt);
    if (player.dashCooldown > 0.0f) player.dashCooldown = std::max(0.0f, player.dashCooldown - dt);
    if (player.throwCooldown > 0.0f) player.throwCooldown = std::max(0.0f, player.throwCooldown - dt);

    if (input.healPressed && player.cocoaReserve > 0 && player.hp < player.maxHp) {
        player.cocoaReserve--;
        player.hp++;
        assets.playSfx(SfxId::POWERUP, saveData.sfxVol);
        addFloatingText("+1 HEART!", player.x, player.y - 10.0f, SDL_Color{255, 160, 180, 255});
    }

    if (input.dashPressed && player.dashCooldown <= 0.0f) {
        player.dashTimer = 0.32f;
        player.dashCooldown = 1.15f;
        assets.playSfx(SfxId::DASH, saveData.sfxVol);
    }

    float spdMult = 1.0f;
    if (player.dashTimer > 0.0f) {
        player.dashTimer -= dt;
        spdMult = 1.9f;
        if (static_cast<int>(globalTimer * 60.0f) % 2 == 0) {
            SDL_Color trailCol = (saveData.selectedSkin == 2) ? SDL_Color{140, 235, 255, 255} : SDL_Color{255, 225, 110, 255};
            spawnSparkles(player.x + 4.0f, player.y + 10.0f, 1, trailCol);
        }
    }

    float dx = 0.0f;
    float dy = 0.0f;
    if (input.left) dx -= 1.0f;
    if (input.right) dx += 1.0f;
    if (input.up) dy -= 1.0f;
    if (input.down) dy += 1.0f;

    bool arenaSleigh = (level.mode == LevelMode::ENDLESS_SLEIGH || level.id == 11);
    float minX = arenaSleigh ? 14.0f : (camX + 14.0f);
    float maxX = arenaSleigh ? 330.0f : (camX + VIRTUAL_W - 76.0f);
    if (!arenaSleigh && camX >= static_cast<float>(level.width * TILE_SIZE - VIRTUAL_W - 4)) {
        maxX = static_cast<float>(level.width * TILE_SIZE - 48);
    }

    float oldX = player.x;
    float oldY = player.y;
    float horizVel = arenaSleigh ? (dx * 155.0f * spdMult) : (level.scrollSpeed * spdMult + dx * 125.0f);
    float nextX = clampf(oldX + horizVel * dt, minX, maxX);
    float nextY = clampf(oldY + dy * 135.0f * dt, 26.0f, 184.0f);

    bool hazY = false;
    if (querySleighTiles(oldX, nextY, hazY)) {
        player.y = oldY;
    } else {
        player.y = nextY;
    }

    player.x = nextX;
    bool hazX = false;
    bool solX = querySleighTiles(player.x, player.y, hazX);
    if (hazX) {
        hurtPlayer(1, -1.0f);
    }
    if (solX) {
        if (player.invulnTimer <= 0.0f && player.starTimer <= 0.0f && player.dashTimer <= 0.0f) {
            hurtPlayer(1, -1.0f);
        }
        bool cleared = false;
        for (int offset = 4; offset <= 112; offset += 4) {
            for (int sign : {-1, 1}) {
                float candY = clampf(player.y + sign * offset, 26.0f, 184.0f);
                bool ch = false;
                if (!querySleighTiles(player.x, candY, ch) && !ch) {
                    player.y = candY;
                    cleared = true;
                    break;
                }
            }
            if (cleared) break;
        }
    } else if (!hazX) {
        player.safeX = player.x;
        player.safeY = player.y;
    }

    if ((input.actionPressed || input.jumpPressed) && player.throwCooldown <= 0.0f) {
        player.throwCooldown = 0.25f;
        Projectile pr;
        pr.fromPlayer = true;
        pr.kind = 2;
        pr.x = player.x + 10.0f;
        pr.y = player.y + 14.0f;
        pr.vx = arenaSleigh ? 18.0f : (level.scrollSpeed * 0.45f);
        pr.vy = 110.0f;
        pr.life = 2.5f;
        pr.active = true;
        projectiles.push_back(pr);
        if (input.actionPressed) {
            int shots = (player.tripleTimer > 0.0f) ? 3 : 1;
            float vys[3] = {-12.0f, -52.0f, 28.0f};
            for (int s = 0; s < shots; ++s) {
                Projectile sb;
                sb.fromPlayer = true;
                sb.kind = 0;
                sb.x = player.x + 38.0f;
                sb.y = player.y + 7.0f;
                sb.vx = (arenaSleigh ? 250.0f : (level.scrollSpeed + 240.0f));
                sb.vy = vys[s];
                sb.life = 1.6f;
                sb.active = true;
                projectiles.push_back(sb);
            }
        }
        assets.playSfx(SfxId::THROW, saveData.sfxVol);
    }
}

void Game::updateEnemies(float dt) {
    float pBoxX = player.x + 3.0f;
    float pBoxY = player.y + 2.0f;
    bool sleighShape = (level.mode == LevelMode::SLEIGH || level.mode == LevelMode::ENDLESS_SLEIGH);
    float pBoxW = sleighShape ? 40.0f : 10.0f;
    float pBoxH = sleighShape ? 14.0f : 13.0f;
    float diffMult = getDifficultyScale();

    for (auto& e : level.enemies) {
        if (!e.alive) continue;
        e.animTime += dt;
        if (e.hurtFlash > 0.0f) e.hurtFlash = std::max(0.0f, e.hurtFlash - dt);

        if (e.kind == EnemyKind::BOSS_BLIZZARD) {
            if (level.id == 27) updateWonderBoss(e, dt);
            else if (level.id == 23) updateArchBlizzardBoss(e, dt);
            else updateBoss(e, dt);
            continue;
        }
        if (e.kind == EnemyKind::BOSS_MECH) {
            if (level.id == 19) updateKrampusBoss(e, dt);
            else updateMechTitanBoss(e, dt);
            continue;
        }
        if (e.kind == EnemyKind::BOSS_SKY_WYVERN) {
            updateAerialBoss(e, dt);
            continue;
        }
        if (e.kind == EnemyKind::BOSS_OVERLORD) {
            updateOverlordBoss(e, dt);
            continue;
        }

        if (e.kind == EnemyKind::SPIN_SAW) {
            if (e.timer > 0.0f) {
                e.timer -= dt;
                continue;
            }
            float sawSpd = (82.0f + (sleighShape ? 22.0f : 0.0f)) * diffMult;
            e.x += e.facing * sawSpd * dt;
            if (e.x <= e.patrolMinX) {
                e.x = e.patrolMinX;
                e.facing = 1;
            } else if (e.x >= e.patrolMaxX) {
                e.x = e.patrolMaxX;
                e.facing = -1;
            }
            if (aabbOverlap(pBoxX, pBoxY, pBoxW, pBoxH, e.x + 2.0f, e.y + 2.0f, 12.0f, 12.0f)) {
                if (player.starTimer <= 0.0f && player.dashTimer <= 0.0f) {
                    hurtPlayer(1, (player.x < e.x) ? -1.0f : 1.0f);
                }
            }
            continue;
        }

        if (e.kind == EnemyKind::FLAME_JET) {
            if (e.timer > 0.0f) {
                e.timer -= dt;
                continue;
            }
            if (isFlameJetActive(e)) {
                if (aabbOverlap(pBoxX, pBoxY, pBoxW, pBoxH, e.x + 3.0f, e.y - 14.0f, 10.0f, 28.0f)) {
                    if (player.starTimer <= 0.0f && player.dashTimer <= 0.0f) {
                        hurtPlayer(1, (player.x < e.x) ? -1.0f : 1.0f);
                    }
                }
            }
            continue;
        }

        if (e.kind == EnemyKind::ICICLE_DROP) {
            if (e.state == 0) {
                bool triggerIcicle = false;
                if (sleighShape) {
                    float dxAhead = (e.x + 8.0f) - (player.x + 24.0f);
                    triggerIcicle = (dxAhead >= -24.0f && dxAhead <= std::max(70.0f, level.scrollSpeed * 0.75f)) &&
                                    (player.y >= e.y - 8.0f && player.y < e.y + 185.0f);
                } else {
                    triggerIcicle = std::fabs((player.x + 8.0f) - (e.x + 8.0f)) < 50.0f &&
                                    player.y >= e.y - 8.0f && player.y < e.y + 185.0f;
                }
                if (triggerIcicle) {
                    e.state = 1;
                    e.timer = std::max(0.24f, 0.38f / diffMult);
                }
            } else if (e.state == 1) {
                e.timer -= dt;
                if (e.timer <= 0.0f) {
                    e.state = 2;
                    e.vy = 25.0f;
                }
            } else if (e.state == 2) {
                e.vy = std::min(315.0f, e.vy + 820.0f * dt);
                e.y += e.vy * dt;
                int tx = static_cast<int>((e.x + 8.0f) / TILE_SIZE);
                int ty = static_cast<int>((e.y + 14.0f) / TILE_SIZE);
                uint8_t s = getTileSolid(tx, ty);
                if (s == TILE_SOLID || s == TILE_ICE_SLIP || s == TILE_CONVEYOR_R || s == TILE_CONVEYOR_L ||
                    s == TILE_SPRING || e.y > static_cast<float>(level.height * TILE_SIZE + 8)) {
                    spawnSparkles(e.x + 8.0f, e.y + 10.0f, 8, SDL_Color{165, 240, 255, 255});
                    e.state = 3;
                    e.timer = 2.6f;
                    e.vy = 0.0f;
                }
            } else {
                e.timer -= dt;
                if (e.timer <= 0.0f) {
                    e.x = e.startX;
                    e.y = e.startY;
                    e.vy = 0.0f;
                    e.state = 0;
                }
                continue;
            }

            if (aabbOverlap(pBoxX, pBoxY, pBoxW, pBoxH, e.x + 3.0f, e.y + 1.0f, 10.0f, 13.0f)) {
                if (player.starTimer > 0.0f || player.dashTimer > 0.0f) {
                    e.state = 3;
                    e.timer = 2.6f;
                    e.vy = 0.0f;
                    score += 100;
                    assets.playSfx(SfxId::ENEMY_HIT, saveData.sfxVol);
                    spawnSparkles(e.x + 8.0f, e.y + 8.0f, 10, SDL_Color{165, 240, 255, 255});
                    addFloatingText("+100", e.x, e.y - 6.0f, SDL_Color{165, 240, 255, 255});
                } else {
                    hurtPlayer(1, (player.x < e.x) ? -1.0f : 1.0f);
                }
            }
            continue;
        }

        if (e.kind == EnemyKind::SNOWFLAKE_FLY || e.kind == EnemyKind::NIGHT_BIRD ||
            e.kind == EnemyKind::FROST_WRAITH || e.kind == EnemyKind::SPOOKY_GHOST) {
            if (e.kind == EnemyKind::SPOOKY_GHOST) {
                float dxP = (player.x + 4.0f) - e.x;
                float dyP = (player.y + 2.0f) - e.y;
                float dist = std::sqrt(dxP * dxP + dyP * dyP);
                bool lookingAtGhost = !sleighShape && (((e.x > player.x) && (player.facing > 0)) || ((e.x < player.x) && (player.facing < 0)));
                if (dist > 2.0f && dist < 210.0f) {
                    e.state = lookingAtGhost ? 1 : 0;
                    float spd = (lookingAtGhost ? 20.0f : 78.0f) * diffMult;
                    e.vx = (dxP / dist) * spd;
                    e.vy = (dyP / dist) * spd * 0.85f;
                    e.x += e.vx * dt;
                    e.y += e.vy * dt;
                    e.facing = (dxP >= 0.0f) ? 1 : -1;
                } else {
                    e.state = 0;
                    float patrolSpd = 38.0f * diffMult;
                    if (e.vx == 0.0f) e.vx = -patrolSpd;
                    e.x += (e.vx >= 0.0f ? patrolSpd : -patrolSpd) * dt;
                    if (e.x <= e.patrolMinX) {
                        e.x = e.patrolMinX;
                        e.vx = patrolSpd;
                    } else if (e.x >= e.patrolMaxX) {
                        e.x = e.patrolMaxX;
                        e.vx = -patrolSpd;
                    }
                    e.facing = (e.vx >= 0.0f) ? 1 : -1;
                    e.y = e.startY + std::sin(e.animTime * 3.2f) * 12.0f;
                }
            } else if (e.kind == EnemyKind::FROST_WRAITH) {
                float dxP = (player.x + 4.0f) - e.x;
                float dyP = (player.y + 2.0f) - e.y;
                float dist = std::sqrt(dxP * dxP + dyP * dyP);
                if (dist > 2.0f && dist < 185.0f) {
                    float spd = 66.0f * diffMult;
                    e.vx = (dxP / dist) * spd;
                    e.vy = (dyP / dist) * spd * 0.78f;
                    e.x += e.vx * dt;
                    e.y += e.vy * dt;
                    e.x = clampf(e.x, e.patrolMinX - 80.0f, e.patrolMaxX + 80.0f);
                    e.y = clampf(e.y, 24.0f, 224.0f);
                    e.facing = (dxP >= 0.0f) ? 1 : -1;
                } else {
                    float patrolSpd = 38.0f * diffMult;
                    if (e.vx == 0.0f) e.vx = -patrolSpd;
                    e.x += (e.vx >= 0.0f ? patrolSpd : -patrolSpd) * dt;
                    if (e.x <= e.patrolMinX) {
                        e.x = e.patrolMinX;
                        e.vx = patrolSpd;
                    } else if (e.x >= e.patrolMaxX) {
                        e.x = e.patrolMaxX;
                        e.vx = -patrolSpd;
                    }
                    e.facing = (e.vx >= 0.0f) ? 1 : -1;
                    e.y = e.startY + std::sin(e.animTime * 3.0f) * 12.0f;
                }
            } else {
                float birdSpd = ((level.mode == LevelMode::SLEIGH && level.scrollSpeed >= 120.0f) ? 84.0f : 64.0f) * diffMult;
                float flySpeed = (e.kind == EnemyKind::NIGHT_BIRD) ? birdSpd : (34.0f * diffMult);
                if (e.vx == 0.0f) e.vx = -flySpeed;
                e.x += (e.vx > 0.0f ? flySpeed : -flySpeed) * dt;
                if (e.x <= e.patrolMinX) {
                    e.x = e.patrolMinX;
                    e.vx = flySpeed;
                    e.facing = 1;
                } else if (e.x >= e.patrolMaxX) {
                    e.x = e.patrolMaxX;
                    e.vx = -flySpeed;
                    e.facing = -1;
                } else {
                    e.facing = (e.vx >= 0.0f) ? 1 : -1;
                }
                e.y = e.startY + std::sin(e.animTime * (e.kind == EnemyKind::NIGHT_BIRD ? 4.4f : 2.9f)) * 14.0f;
            }

            if (aabbOverlap(pBoxX, pBoxY, pBoxW, pBoxH, e.x + 2.0f, e.y + 2.0f, 14.0f, 14.0f)) {
                bool stomping = !sleighShape && (e.kind == EnemyKind::NIGHT_BIRD || e.kind == EnemyKind::FROST_WRAITH || e.kind == EnemyKind::SPOOKY_GHOST) &&
                                (player.vy > 30.0f) && (player.y + 10.0f <= e.y + 8.0f);
                if (player.starTimer > 0.0f || player.dashTimer > 0.0f || stomping) {
                    e.hp--;
                    e.hurtFlash = 0.25f;
                    if (stomping) player.vy = -255.0f;
                    if ((e.kind != EnemyKind::FROST_WRAITH && e.kind != EnemyKind::SPOOKY_GHOST) || e.hp <= 0) {
                        e.alive = false;
                        int pts = (e.kind == EnemyKind::FROST_WRAITH || e.kind == EnemyKind::SPOOKY_GHOST) ? 250 : 200;
                        score += pts;
                        assets.playSfx(SfxId::ENEMY_HIT, saveData.sfxVol);
                        spawnSparkles(e.x + 8.0f, e.y + 8.0f, 14, SDL_Color{150, 235, 255, 255});
                        addFloatingText("+" + std::to_string(pts), e.x, e.y - 6.0f, SDL_Color{150, 240, 255, 255});
                    } else {
                        assets.playSfx(SfxId::ENEMY_HIT, saveData.sfxVol);
                    }
                } else {
                    hurtPlayer(1, (player.x < e.x) ? -1.0f : 1.0f);
                }
            }
            continue;
        }

        if (e.kind == EnemyKind::JACK_TOY) {
            if (e.state == 0) {
                float speedScale = ((std::fabs(player.x - e.x) < 96.0f) ? 1.85f : 1.0f) * diffMult;
                e.timer -= dt * speedScale;
                if (e.timer <= 0.0f) {
                    e.state = 1;
                    e.vy = -275.0f;
                }
            } else {
                e.x += e.facing * (78.0f * diffMult) * dt;
                if (e.x <= e.patrolMinX) {
                    e.x = e.patrolMinX;
                    e.facing = 1;
                } else if (e.x >= e.patrolMaxX) {
                    e.x = e.patrolMaxX;
                    e.facing = -1;
                }
                e.vy += 680.0f * dt;
                e.y += e.vy * dt;
                if (e.y >= e.startY) {
                    e.y = e.startY;
                    e.vy = 0.0f;
                    e.state = 0;
                    e.timer = std::max(0.28f, 0.55f / diffMult);
                }
            }

            if (aabbOverlap(pBoxX, pBoxY, pBoxW, pBoxH, e.x + 2.0f, e.y + 1.0f, 12.0f, 15.0f)) {
                bool stomping = !sleighShape && (player.vy > 30.0f) && (player.y + 10.0f <= e.y + 8.0f);
                if (player.starTimer > 0.0f || player.dashTimer > 0.0f || stomping) {
                    e.alive = false;
                    score += 200;
                    if (stomping) player.vy = -345.0f;
                    player.bellCharge = std::min(100, player.bellCharge + 15);
                    assets.playSfx(SfxId::SPRING, saveData.sfxVol);
                    spawnSparkles(e.x + 8.0f, e.y + 8.0f, 12, SDL_Color{255, 220, 90, 255});
                    addFloatingText("BOING! +200", e.x - 6.0f, e.y - 8.0f, SDL_Color{255, 235, 100, 255});
                } else {
                    hurtPlayer(1, (player.x < e.x) ? -1.0f : 1.0f);
                }
            }
            continue;
        }

        if (e.kind == EnemyKind::BOMB_PRESENT) {
            e.x += e.facing * (26.0f * diffMult) * dt;
            if (e.x <= e.patrolMinX) {
                e.x = e.patrolMinX;
                e.facing = 1;
            } else if (e.x >= e.patrolMaxX) {
                e.x = e.patrolMaxX;
                e.facing = -1;
            }
            if (sleighShape) {
                e.y = e.startY + std::sin(e.animTime * 3.5f) * 6.0f;
            }

            bool touchBomb = aabbOverlap(pBoxX, pBoxY, pBoxW, pBoxH, e.x + 2.0f, e.y + 2.0f, 12.0f, 12.0f);
            if (touchBomb && (player.starTimer > 0.0f || player.dashTimer > 0.0f)) {
                e.alive = false;
                score += 175;
                player.bellCharge = std::min(100, player.bellCharge + 15);
                assets.playSfx(SfxId::ENEMY_HIT, saveData.sfxVol);
                spawnExplosion(e.x + 8.0f, e.y + 8.0f, 4);
                addFloatingText("+175", e.x, e.y - 8.0f, SDL_Color{255, 225, 100, 255});
                continue;
            }

            if (e.state == 0 && std::fabs(player.x - e.x) < 70.0f && std::fabs(player.y - e.y) < 58.0f) {
                e.state = 1;
                e.timer = std::max(0.55f, 0.85f / diffMult);
            }
            if (e.state == 1) {
                e.timer -= dt;
            }
            if ((e.state == 1 && e.timer <= 0.0f) || touchBomb) {
                e.alive = false;
                assets.playSfx(SfxId::ENEMY_HIT, saveData.sfxVol);
                triggerShake(0.24f, 4.5f);
                spawnExplosion(e.x + 8.0f, e.y + 8.0f, 6);
                spawnSparkles(e.x + 8.0f, e.y + 8.0f, 12, SDL_Color{255, 130, 60, 255});
                addFloatingText("BOOM!", e.x - 4.0f, e.y - 10.0f, SDL_Color{255, 140, 80, 255});
                if (aabbOverlap(pBoxX, pBoxY, pBoxW, pBoxH, e.x - 10.0f, e.y - 10.0f, 36.0f, 36.0f)) {
                    hurtPlayer(1, (player.x < e.x) ? -1.0f : 1.0f);
                }
            }
            continue;
        }

        if (e.kind == EnemyKind::EMBER_WHEEL) {
            e.x += e.facing * (92.0f * diffMult) * dt;
            if (e.x <= e.patrolMinX) {
                e.x = e.patrolMinX;
                e.facing = 1;
            } else if (e.x >= e.patrolMaxX) {
                e.x = e.patrolMaxX;
                e.facing = -1;
            }
            if (aabbOverlap(pBoxX, pBoxY, pBoxW, pBoxH, e.x + 2.0f, e.y + 2.0f, 12.0f, 13.0f)) {
                if (player.starTimer > 0.0f || player.dashTimer > 0.0f) {
                    e.alive = false;
                    score += 225;
                    assets.playSfx(SfxId::ENEMY_HIT, saveData.sfxVol);
                    spawnExplosion(e.x + 8.0f, e.y + 8.0f, 4);
                    addFloatingText("+225", e.x, e.y - 6.0f, SDL_Color{255, 185, 85, 255});
                } else {
                    hurtPlayer(1, (player.x < e.x) ? -1.0f : 1.0f);
                }
            }
            continue;
        }

        if (e.kind == EnemyKind::AMBUSH_IMP) {
            if (e.state == 0) {
                if (std::fabs(player.x - e.x) < 78.0f && std::fabs(player.y - e.y) < 58.0f) {
                    e.state = 1;
                    e.timer = 0.24f;
                    e.vy = -130.0f;
                    e.shootTimer = 0.75f;
                    e.facing = (player.x >= e.x) ? 1 : -1;
                    assets.playSfx(SfxId::SPRING, saveData.sfxVol);
                    spawnSparkles(e.x + 8.0f, e.y + 12.0f, 6, SDL_Color{255, 110, 80, 255});
                }
                continue;
            } else {
                if (e.timer > 0.0f) e.timer -= dt;
                if (e.y < e.startY || e.vy < 0.0f) {
                    e.vy += 600.0f * dt;
                    e.y += e.vy * dt;
                    if (e.y >= e.startY) {
                        e.y = e.startY;
                        e.vy = 0.0f;
                    }
                }
                e.x += e.facing * (44.0f * diffMult) * dt;
                if (e.x <= e.patrolMinX) {
                    e.x = e.patrolMinX;
                    e.facing = 1;
                } else if (e.x >= e.patrolMaxX) {
                    e.x = e.patrolMaxX;
                    e.facing = -1;
                }
                e.shootTimer -= dt;
                if (e.shootTimer <= 0.0f && std::fabs(player.x - e.x) < 175.0f && std::fabs(player.y - e.y) < 90.0f) {
                    e.shootTimer = std::max(1.05f, 1.75f / diffMult);
                    e.facing = (player.x >= e.x) ? 1 : -1;
                    Projectile co;
                    co.fromPlayer = false;
                    co.kind = 4;
                    co.x = e.x + 5.0f;
                    co.y = e.y + 2.0f;
                    co.vx = e.facing * (120.0f * diffMult);
                    co.vy = -125.0f;
                    co.life = 2.1f;
                    co.active = true;
                    projectiles.push_back(co);
                }
                if (e.timer > 0.0f) continue;
            }
        } else if (e.kind == EnemyKind::ELF_GUNNER) {
            if (e.state == 0) {
                e.x += e.facing * (54.0f * diffMult) * dt;
                if (e.x <= e.patrolMinX) {
                    e.x = e.patrolMinX;
                    e.facing = 1;
                } else if (e.x >= e.patrolMaxX) {
                    e.x = e.patrolMaxX;
                    e.facing = -1;
                }
                e.shootTimer -= dt;
                float detectY = sleighShape ? 115.0f : 44.0f;
                if (e.shootTimer <= 0.0f && std::fabs(player.x - e.x) < 220.0f && std::fabs(player.y - e.y) < detectY) {
                    e.state = 1;
                    e.timer = 0.42f;
                    e.facing = (player.x >= e.x) ? 1 : -1;
                }
            } else {
                e.timer -= dt;
                if (e.timer <= 0.0f) {
                    e.state = 0;
                    e.shootTimer = std::max(0.95f, 1.65f / diffMult);
                    Projectile pl;
                    pl.fromPlayer = false;
                    pl.kind = 3;
                    pl.x = e.x + (e.facing > 0 ? 12.0f : -2.0f);
                    pl.y = e.y + 5.0f;
                    pl.vx = e.facing * (185.0f * diffMult);
                    pl.vy = 0.0f;
                    pl.life = 1.9f;
                    pl.active = true;
                    projectiles.push_back(pl);
                }
            }
        } else if (e.kind == EnemyKind::ELF_COMMANDO) {
            if (e.state == 0) {
                e.x += e.facing * (70.0f * diffMult) * dt;
                if (e.x <= e.patrolMinX) {
                    e.x = e.patrolMinX;
                    e.facing = 1;
                } else if (e.x >= e.patrolMaxX) {
                    e.x = e.patrolMaxX;
                    e.facing = -1;
                }
                e.shootTimer -= dt;
                float detectY = sleighShape ? 115.0f : 56.0f;
                if (e.shootTimer <= 0.0f && std::fabs(player.x - e.x) < 235.0f && std::fabs(player.y - e.y) < detectY) {
                    e.state = 1;
                    e.timer = 0.36f;
                    e.facing = (player.x >= e.x) ? 1 : -1;
                }
            } else {
                e.timer -= dt;
                if (e.timer <= 0.0f) {
                    e.state = 0;
                    e.shootTimer = std::max(0.85f, 1.45f / diffMult);
                    for (int s = 0; s < 2; ++s) {
                        Projectile pl;
                        pl.fromPlayer = false;
                        pl.kind = 3;
                        pl.x = e.x + (e.facing > 0 ? 12.0f : -2.0f);
                        pl.y = e.y + 4.0f;
                        pl.vx = e.facing * (195.0f * diffMult);
                        pl.vy = (s == 0) ? -14.0f : 14.0f;
                        pl.life = 1.9f;
                        pl.active = true;
                        projectiles.push_back(pl);
                    }
                    assets.playSfx(SfxId::THROW, saveData.sfxVol);
                }
            }
        } else if (e.kind == EnemyKind::ICE_MAGE) {
            float dxP = (player.x + 8.0f) - (e.x + 8.0f);
            float dyP = (player.y + 8.0f) - (e.y + 8.0f);
            float dist = std::sqrt(dxP * dxP + dyP * dyP);
            e.facing = (dxP >= 0.0f) ? 1 : -1;
            if (dist < 220.0f) {
                float moveDirX = (dist < 84.0f) ? -e.facing : ((dist > 140.0f) ? e.facing : 0.0f);
                e.x = clampf(e.x + moveDirX * 42.0f * diffMult * dt, e.patrolMinX, e.patrolMaxX);
                e.y = e.startY + std::sin(e.animTime * 2.8f) * 10.0f;
                e.shootTimer -= dt;
                if (e.state == 0 && e.shootTimer <= 0.0f) {
                    e.state = 1;
                    e.timer = 0.42f;
                } else if (e.state == 1) {
                    e.timer -= dt;
                    if (e.timer <= 0.0f) {
                        e.state = 0;
                        e.shootTimer = std::max(1.05f, 1.75f / diffMult);
                        float ang = std::atan2(dyP, dxP);
                        Projectile sp;
                        sp.fromPlayer = false;
                        sp.kind = 5;
                        sp.x = e.x + 6.0f;
                        sp.y = e.y + 6.0f;
                        sp.vx = std::cos(ang) * (162.0f * diffMult);
                        sp.vy = std::sin(ang) * (162.0f * diffMult);
                        sp.life = 2.4f;
                        sp.active = true;
                        projectiles.push_back(sp);
                        assets.playSfx(SfxId::THROW, saveData.sfxVol);
                    }
                }
            } else {
                e.state = 0;
                e.y = e.startY + std::sin(e.animTime * 2.4f) * 8.0f;
            }
        } else if (e.kind == EnemyKind::SNOW_GOBLIN) {
            if (e.state == 0) {
                if (std::fabs(player.x - e.x) < 130.0f && std::fabs(player.y - e.y) < 68.0f) {
                    e.state = 1;
                    e.timer = 1.65f;
                    e.shootTimer = 0.35f;
                    e.vy = -155.0f;
                    e.facing = (player.x >= e.x) ? 1 : -1;
                    spawnSparkles(e.x + 8.0f, e.y + 12.0f, 6, SDL_Color{210, 240, 255, 255});
                }
            } else {
                e.timer -= dt;
                e.shootTimer -= dt;
                e.x = clampf(e.x + e.facing * 52.0f * diffMult * dt, e.patrolMinX, e.patrolMaxX);
                if (e.x <= e.patrolMinX) e.facing = 1;
                if (e.x >= e.patrolMaxX) e.facing = -1;
                if (e.y < e.startY || e.vy < 0.0f) {
                    e.vy += 640.0f * dt;
                    e.y += e.vy * dt;
                    if (e.y >= e.startY) {
                        e.y = e.startY;
                        e.vy = 0.0f;
                    }
                }
                if (e.shootTimer <= 0.0f) {
                    e.shootTimer = 0.95f;
                    e.facing = (player.x >= e.x) ? 1 : -1;
                    Projectile sb;
                    sb.fromPlayer = false;
                    sb.kind = 1;
                    sb.x = e.x + 6.0f;
                    sb.y = e.y + 4.0f;
                    sb.vx = e.facing * (142.0f * diffMult);
                    sb.vy = -125.0f;
                    sb.life = 2.0f;
                    sb.active = true;
                    projectiles.push_back(sb);
                }
                if (e.timer <= 0.0f && e.y >= e.startY) {
                    e.state = 0;
                }
            }
        } else if (e.kind == EnemyKind::CLOWN_BOX) {
            if (e.state == 0) {
                if (std::fabs(player.x - e.x) < 88.0f && std::fabs(player.y - e.y) < 62.0f) {
                    e.state = 1;
                    e.timer = 1.25f;
                    e.vy = -165.0f;
                    e.facing = (player.x >= e.x) ? 1 : -1;
                    assets.playSfx(SfxId::SPRING, saveData.sfxVol);
                    spawnSparkles(e.x + 8.0f, e.y + 8.0f, 8, SDL_Color{255, 210, 90, 255});
                }
            } else if (e.state == 1) {
                e.timer -= dt;
                e.facing = (player.x >= e.x) ? 1 : -1;
                e.x = clampf(e.x + e.facing * 56.0f * diffMult * dt, e.patrolMinX, e.patrolMaxX);
                e.vy += 620.0f * dt;
                e.y += e.vy * dt;
                if (e.y >= e.startY) {
                    e.y = e.startY;
                    e.vy = -140.0f;
                }
                if (e.timer <= 0.0f) {
                    e.state = 2;
                    e.timer = 0.35f;
                    e.y = e.startY;
                    e.vy = 0.0f;
                    assets.playSfx(SfxId::ENEMY_HIT, saveData.sfxVol);
                    triggerShake(0.20f, 4.0f);
                    spawnExplosion(e.x + 8.0f, e.y + 8.0f, 6);
                    if (aabbOverlap(pBoxX, pBoxY, pBoxW, pBoxH, e.x - 12.0f, e.y - 12.0f, 40.0f, 36.0f)) {
                        hurtPlayer(1, (player.x < e.x) ? -1.0f : 1.0f);
                    }
                }
            } else {
                e.timer -= dt;
                if (e.timer <= 0.0f) {
                    e.alive = false;
                }
                continue;
            }
        } else if (e.kind == EnemyKind::FROST_ZOMBIE) {
            float distY = std::fabs(player.y - e.y);
            float distX = player.x - e.x;
            float speed = 34.0f * diffMult;
            if (distY < 32.0f && std::fabs(distX) < 105.0f) {
                e.state = 1;
                speed = 76.0f * diffMult;
                e.facing = (distX >= 0.0f) ? 1 : -1;
            } else {
                e.state = 0;
            }
            e.x += e.facing * speed * dt;
            if (e.x <= e.patrolMinX) {
                e.x = e.patrolMinX;
                e.facing = 1;
                e.state = 0;
            } else if (e.x >= e.patrolMaxX) {
                e.x = e.patrolMaxX;
                e.facing = -1;
                e.state = 0;
            }
        } else if (e.kind == EnemyKind::NAUGHTY_KID) {
            e.x += e.facing * (68.0f * diffMult) * dt;
            if (e.x <= e.patrolMinX) {
                e.x = e.patrolMinX;
                e.facing = 1;
            } else if (e.x >= e.patrolMaxX) {
                e.x = e.patrolMaxX;
                e.facing = -1;
            }
            if (e.y < e.startY || e.vy < 0.0f) {
                e.vy += 640.0f * dt;
                e.y += e.vy * dt;
                if (e.y >= e.startY) {
                    e.y = e.startY;
                    e.vy = 0.0f;
                }
            }
            e.shootTimer -= dt;
            if (e.state == 1) {
                e.timer -= dt;
                if (e.timer <= 0.0f) {
                    e.state = 0;
                    Projectile co;
                    co.fromPlayer = false;
                    co.kind = 4;
                    co.x = e.x + 6.0f;
                    co.y = e.y + 4.0f;
                    co.vx = e.facing * (145.0f * diffMult);
                    co.vy = -120.0f;
                    co.life = 2.0f;
                    co.active = true;
                    projectiles.push_back(co);
                }
            } else if (e.shootTimer <= 0.0f && std::fabs(player.x - e.x) < 185.0f && std::fabs(player.y - e.y) < 88.0f) {
                e.state = 1;
                e.timer = 0.25f;
                e.shootTimer = std::max(0.95f, 1.55f / diffMult);
                e.facing = (player.x >= e.x) ? 1 : -1;
                if (e.y >= e.startY) e.vy = -145.0f;
            }
        } else if (e.kind == EnemyKind::CRAZY_DOLL) {
            float distY = std::fabs(player.y - e.y);
            float distX = player.x - e.x;
            float speed = (std::fabs(distX) < 120.0f && distY < 56.0f) ? (96.0f * diffMult) : (56.0f * diffMult);
            if (std::fabs(distX) < 120.0f && distY < 56.0f) {
                e.facing = (distX >= 0.0f) ? 1 : -1;
            }
            e.x += e.facing * speed * dt;
            if (e.x <= e.patrolMinX) {
                e.x = e.patrolMinX;
                e.facing = 1;
            } else if (e.x >= e.patrolMaxX) {
                e.x = e.patrolMaxX;
                e.facing = -1;
            }
            if (e.state == 0) {
                e.timer -= dt * diffMult;
                if (e.timer <= 0.0f) {
                    e.state = 1;
                    e.vy = -195.0f;
                }
            } else {
                e.vy += 680.0f * dt;
                e.y += e.vy * dt;
                if (e.y >= e.startY) {
                    e.y = e.startY;
                    e.vy = 0.0f;
                    e.state = 0;
                    e.timer = 0.35f;
                }
            }
        } else if (e.kind == EnemyKind::FROST_HOPPER) {
            if (e.state == 0) {
                e.timer -= dt * diffMult;
                if (e.timer <= 0.0f) {
                    e.state = 1;
                    e.vy = -215.0f;
                }
            } else {
                e.x += e.facing * (60.0f * diffMult) * dt;
                if (e.x <= e.patrolMinX) {
                    e.x = e.patrolMinX;
                    e.facing = 1;
                } else if (e.x >= e.patrolMaxX) {
                    e.x = e.patrolMaxX;
                    e.facing = -1;
                }
                e.vy += 680.0f * dt;
                e.y += e.vy * dt;
                if (e.y >= e.startY) {
                    e.y = e.startY;
                    e.vy = 0.0f;
                    e.state = 0;
                    e.timer = std::max(0.24f, 0.45f / diffMult);
                }
            }
        } else if (e.kind == EnemyKind::TOY_BOT_RED || e.kind == EnemyKind::TOY_BOT_BLUE) {
            float distY = std::fabs(player.y - e.y);
            float distX = player.x - e.x;
            float speed = 54.0f * diffMult;
            if (distY < 24.0f && std::fabs(distX) < 102.0f) {
                speed = 86.0f * diffMult;
                e.facing = (distX >= 0.0f) ? 1 : -1;
            }
            e.x += e.facing * speed * dt;
            if (e.x <= e.patrolMinX) {
                e.x = e.patrolMinX;
                e.facing = 1;
            } else if (e.x >= e.patrolMaxX) {
                e.x = e.patrolMaxX;
                e.facing = -1;
            }
        } else if (e.kind == EnemyKind::PENGUIN_WALK || e.kind == EnemyKind::PENGUIN_SLIDE) {
            float distY = std::fabs(player.y - e.y);
            float distX = player.x - e.x;
            float speed = 36.0f * diffMult;
            if (e.kind == EnemyKind::PENGUIN_SLIDE) {
                if (distY < 22.0f && std::fabs(distX) < 125.0f && e.state == 0) {
                    e.state = 1;
                    e.timer = 1.4f;
                    e.facing = (distX >= 0.0f) ? 1 : -1;
                }
                if (e.state == 1) {
                    speed = 98.0f * diffMult;
                    e.timer -= dt;
                    if (e.timer <= 0.0f) e.state = 0;
                }
            }
            e.x += e.facing * speed * dt;
            if (e.x <= e.patrolMinX) {
                e.x = e.patrolMinX;
                e.facing = 1;
                e.state = 0;
            } else if (e.x >= e.patrolMaxX) {
                e.x = e.patrolMaxX;
                e.facing = -1;
                e.state = 0;
            }
        } else if (e.kind == EnemyKind::SNOWMAN_THROW) {
            if (e.state == 0) {
                e.x += e.facing * (24.0f * diffMult) * dt;
                if (e.x <= e.patrolMinX) {
                    e.x = e.patrolMinX;
                    e.facing = 1;
                } else if (e.x >= e.patrolMaxX) {
                    e.x = e.patrolMaxX;
                    e.facing = -1;
                }
                e.shootTimer -= dt;
                float detectY = (level.mode == LevelMode::SLEIGH) ? 140.0f : 72.0f;
                if (e.shootTimer <= 0.0f && std::fabs(player.x - e.x) < 195.0f && std::fabs(player.y - e.y) < detectY) {
                    e.state = 1;
                    e.timer = 0.42f;
                    e.facing = (player.x >= e.x) ? 1 : -1;
                }
            } else {
                e.timer -= dt;
                if (e.timer <= 0.0f) {
                    e.state = 0;
                    e.shootTimer = std::max(0.95f, ((level.mode == LevelMode::SLEIGH) ? 1.55f : 2.0f) / diffMult);
                    Projectile sb;
                    sb.fromPlayer = false;
                    sb.kind = 1;
                    sb.x = e.x + 4.0f;
                    sb.y = e.y + 4.0f;
                    sb.vx = e.facing * (128.0f * diffMult);
                    sb.vy = (level.mode == LevelMode::SLEIGH && player.y < e.y - 24.0f) ? -145.0f : -55.0f;
                    sb.life = 2.2f;
                    sb.active = true;
                    projectiles.push_back(sb);
                }
            }
        }

        if (aabbOverlap(pBoxX, pBoxY, pBoxW, pBoxH, e.x + 2.0f, e.y + 2.0f, 12.0f, 14.0f)) {
            bool stomping = !sleighShape && (player.vy > 30.0f) && (player.y + 10.0f <= e.y + 8.0f);
            if (player.starTimer > 0.0f || player.dashTimer > 0.0f || stomping) {
                e.hp--;
                e.hurtFlash = 0.2f;
                if (stomping) {
                    player.vy = -255.0f;
                }
                if (e.hp <= 0) {
                    e.alive = false;
                    int pts = (e.kind == EnemyKind::CRAZY_DOLL || e.kind == EnemyKind::CLOWN_BOX || e.kind == EnemyKind::ELF_COMMANDO) ? 250 :
                              ((e.kind == EnemyKind::ICE_MAGE) ? 275 :
                              ((e.kind == EnemyKind::SNOW_GOBLIN || e.kind == EnemyKind::FROST_ZOMBIE ||
                                e.kind == EnemyKind::NAUGHTY_KID || e.kind == EnemyKind::ELF_GUNNER ||
                                e.kind == EnemyKind::AMBUSH_IMP) ? 225 : 150));
                    score += pts;
                    assets.playSfx(SfxId::ENEMY_HIT, saveData.sfxVol);
                    spawnSmoke(e.x + 8.0f, e.y + 8.0f, 4);
                    addFloatingText("+" + std::to_string(pts), e.x, e.y - 6.0f, SDL_Color{255, 240, 120, 255});
                } else {
                    assets.playSfx(SfxId::ENEMY_HIT, saveData.sfxVol);
                }
            } else {
                hurtPlayer(1, (player.x < e.x) ? -1.0f : 1.0f);
            }
        }
    }
}

static void spawnBossProj(std::vector<Projectile>& projs, bool fromP, int kind, float x, float y, float vx, float vy, float life) {
    Projectile p;
    p.fromPlayer = fromP;
    p.kind = kind;
    p.x = x;
    p.y = y;
    p.vx = vx;
    p.vy = vy;
    p.life = life;
    p.active = true;
    projs.push_back(p);
}

void Game::updateBoss(EnemyObj& boss, float dt) {
    boss.timer += dt;
    boss.shootTimer -= dt;
    float diffMult = getDifficultyScale();

    if (boss.state == 0) {
        boss.y = 48.0f + std::sin(boss.animTime * 3.0f) * 14.0f;
        boss.facing = (player.x >= boss.x) ? 1 : -1;
        if (boss.shootTimer <= 0.0f) {
            boss.shootTimer = (boss.hp <= boss.maxHp / 2) ? 1.15f : 1.55f;
            float spots[3] = {46.0f, 224.0f, 398.0f};
            spawnSparkles(boss.x + 16.0f, boss.y + 16.0f, 12, SDL_Color{150, 230, 255, 255});
            boss.x = spots[(static_cast<int>(boss.animTime * 2.0f) + boss.hp) % 3];
            spawnSparkles(boss.x + 16.0f, boss.y + 16.0f, 12, SDL_Color{220, 250, 255, 255});
            float ang = std::atan2((player.y + 8.0f) - (boss.y + 16.0f), (player.x + 8.0f) - (boss.x + 16.0f));
            for (int i = -1; i <= 1; ++i) {
                spawnBossProj(projectiles, false, 1, boss.x + 12.0f, boss.y + 16.0f,
                              std::cos(ang + i * 0.22f) * (142.0f * diffMult),
                              std::sin(ang + i * 0.22f) * (142.0f * diffMult), 3.0f);
            }
            assets.playSfx(SfxId::THROW, saveData.sfxVol);
        }
        if (boss.timer >= 5.2f) {
            boss.state = 1;
            boss.timer = 0.0f;
        }
    } else if (boss.state == 1) {
        boss.x += (224.0f - boss.x) * 4.0f * dt;
        boss.y += (38.0f - boss.y) * 4.0f * dt;
        if (boss.timer >= 0.78f) {
            int hail = (boss.hp <= boss.maxHp / 2) ? 6 : 4;
            for (int i = 0; i < hail; ++i) {
                float hx = 56.0f + static_cast<float>(i) * (360.0f / static_cast<float>(hail)) + static_cast<float>((std::rand() % 24) - 12);
                spawnBossProj(projectiles, false, 6, hx, 24.0f, 0.0f, 125.0f * diffMult, 2.8f);
            }
            assets.playSfx(SfxId::THROW, saveData.sfxVol);
            boss.state = 2;
            boss.timer = 0.0f;
            boss.vx = (player.x >= boss.x) ? 155.0f : -155.0f;
        }
    } else {
        boss.x += boss.vx * dt;
        boss.y = 122.0f + std::cos(boss.timer * 3.8f) * 34.0f;
        if (boss.x <= 32.0f) boss.vx = std::fabs(boss.vx);
        if (boss.x >= 416.0f) boss.vx = -std::fabs(boss.vx);
        if (boss.shootTimer <= 0.0f) {
            boss.shootTimer = 0.85f;
            spawnBossProj(projectiles, false, 6, boss.x + 14.0f, boss.y + 18.0f, 0.0f, 130.0f, 2.5f);
        }
        if (boss.timer >= 3.0f) {
            boss.state = 0;
            boss.timer = 0.0f;
        }
    }

    if (aabbOverlap(player.x + 3.0f, player.y + 2.0f, 10.0f, 13.0f, boss.x + 4.0f, boss.y + 4.0f, 26.0f, 26.0f)) {
        bool stomping = (player.vy > 30.0f) && (player.y + 8.0f <= boss.y + 10.0f);
        if (player.starTimer > 0.0f || player.dashTimer > 0.0f || stomping) {
            if (boss.hurtFlash <= 0.0f) {
                boss.hp--;
                boss.hurtFlash = 0.35f;
                assets.playSfx(SfxId::ENEMY_HIT, saveData.sfxVol);
                triggerShake(0.18f, 3.5f);
                spawnSparkles(boss.x + 16.0f, boss.y + 16.0f, 12, SDL_Color{180, 245, 255, 255});
                if (stomping) player.vy = -290.0f;
                if (boss.hp <= 0) {
                    boss.alive = false;
                    score += 2000;
                    spawnExplosion(boss.x + 16.0f, boss.y + 16.0f, 6);
                }
            }
        } else {
            hurtPlayer(1, (player.x < boss.x + 16.0f) ? -1.0f : 1.0f);
        }
    }
}

void Game::updateMechTitanBoss(EnemyObj& boss, float dt) {
    boss.timer += dt;
    boss.shootTimer -= dt;
    float rage = static_cast<float>(boss.maxHp - boss.hp);

    if (boss.state == 0) {
        boss.y = 12.0f * TILE_SIZE;
        boss.x += boss.facing * (68.0f + rage * 2.2f) * dt;
        if (boss.x <= 32.0f) boss.facing = 1;
        if (boss.x >= 416.0f) boss.facing = -1;
        if (boss.shootTimer <= 0.0f) {
            boss.shootTimer = (boss.hp <= 11) ? 1.0f : 1.35f;
            int dir = (player.x >= boss.x) ? 1 : -1;
            boss.facing = dir;
            spawnBossProj(projectiles, false, 3, boss.x + 14.0f, boss.y + 12.0f, dir * 185.0f, 0.0f, 2.4f);
            spawnBossProj(projectiles, false, 1, boss.x + 14.0f, boss.y + 4.0f, dir * 115.0f, -155.0f, 2.4f);
            assets.playSfx(SfxId::THROW, saveData.sfxVol);
        }
        if (boss.timer >= 4.4f) {
            boss.state = 1;
            boss.timer = 0.0f;
            boss.vx = (player.x >= boss.x) ? 232.0f : -232.0f;
            boss.facing = (boss.vx >= 0.0f) ? 1 : -1;
            spawnSparkles(boss.x + 16.0f, boss.y + 16.0f, 10, SDL_Color{255, 165, 90, 255});
        }
    } else if (boss.state == 1) {
        if (boss.timer >= 0.45f) {
            boss.x += boss.vx * dt;
            if (boss.x <= 24.0f) {
                boss.x = 24.0f;
                boss.vx = std::fabs(boss.vx);
                boss.facing = 1;
                boss.state = 2;
                boss.timer = 0.0f;
                boss.vy = -310.0f;
            } else if (boss.x >= 424.0f) {
                boss.x = 424.0f;
                boss.vx = -std::fabs(boss.vx);
                boss.facing = -1;
                boss.state = 2;
                boss.timer = 0.0f;
                boss.vy = -310.0f;
            }
        }
    } else {
        boss.x += boss.facing * 92.0f * dt;
        boss.x = clampf(boss.x, 36.0f, 412.0f);
        boss.vy += 680.0f * dt;
        boss.y += boss.vy * dt;
        if (boss.y >= 12.0f * TILE_SIZE) {
            boss.y = 12.0f * TILE_SIZE;
            boss.vy = 0.0f;
            triggerShake(0.24f, 5.0f);
            assets.playSfx(SfxId::ENEMY_HIT, saveData.sfxVol);
            for (int k : {-2, -1, 1, 2}) {
                spawnBossProj(projectiles, false, 4, boss.x + 14.0f, boss.y + 20.0f, k * 80.0f, -150.0f, 2.2f);
            }
            boss.state = 0;
            boss.timer = 0.0f;
        }
    }

    if (aabbOverlap(player.x + 3.0f, player.y + 2.0f, 10.0f, 13.0f, boss.x + 3.0f, boss.y + 4.0f, 26.0f, 26.0f)) {
        bool stomping = (player.vy > 30.0f) && (player.y + 8.0f <= boss.y + 10.0f);
        if (player.starTimer > 0.0f || player.dashTimer > 0.0f || stomping) {
            if (boss.hurtFlash <= 0.0f) {
                boss.hp--;
                boss.hurtFlash = 0.35f;
                assets.playSfx(SfxId::ENEMY_HIT, saveData.sfxVol);
                triggerShake(0.18f, 3.5f);
                spawnSparkles(boss.x + 16.0f, boss.y + 16.0f, 12, SDL_Color{255, 220, 120, 255});
                if (stomping) player.vy = -295.0f;
                if (boss.hp <= 0) {
                    boss.alive = false;
                    score += 2000;
                    spawnExplosion(boss.x + 16.0f, boss.y + 16.0f, 6);
                }
            }
        } else {
            hurtPlayer(1, (player.x < boss.x + 16.0f) ? -1.0f : 1.0f);
        }
    }
}

void Game::updateKrampusBoss(EnemyObj& boss, float dt) {
    boss.timer += dt;
    boss.shootTimer -= dt;

    if (boss.state == 0) {
        if (boss.vx == 0.0f) boss.vx = -135.0f;
        boss.x += boss.vx * dt;
        boss.vy += 580.0f * dt;
        boss.y += boss.vy * dt;
        if (boss.x <= 32.0f) { boss.x = 32.0f; boss.vx = std::fabs(boss.vx); }
        if (boss.x >= 416.0f) { boss.x = 416.0f; boss.vx = -std::fabs(boss.vx); }
        boss.facing = (boss.vx >= 0.0f) ? 1 : -1;
        if (boss.y >= 12.0f * TILE_SIZE) {
            boss.y = 12.0f * TILE_SIZE;
            boss.vy = -275.0f;
            spawnBossProj(projectiles, false, 4, boss.x + 12.0f, boss.y + 14.0f, -110.0f, -120.0f, 2.2f);
            spawnBossProj(projectiles, false, 4, boss.x + 12.0f, boss.y + 14.0f, 110.0f, -120.0f, 2.2f);
        }
        if (boss.timer >= 4.2f) {
            boss.state = 1;
            boss.timer = 0.0f;
            boss.vx = 0.0f;
            boss.vy = 0.0f;
        }
    } else if (boss.state == 1) {
        float perchX = (player.x < 240.0f) ? 376.0f : 68.0f;
        boss.x += (perchX - boss.x) * 4.5f * dt;
        boss.y += (6.0f * TILE_SIZE - boss.y) * 4.5f * dt;
        boss.facing = (player.x >= boss.x) ? 1 : -1;
        if (boss.timer >= 0.85f) {
            for (int lane = -1; lane <= 1; ++lane) {
                spawnBossProj(projectiles, false, 3, boss.x + 12.0f, boss.y + 12.0f,
                              boss.facing * 195.0f, lane * 44.0f, 2.4f);
            }
            int activeHelpers = 0;
            for (const auto& h : level.enemies) {
                if (h.alive && !isBossEnemy(h.kind) && h.kind != EnemyKind::ICICLE_DROP &&
                    h.kind != EnemyKind::SPIN_SAW && h.kind != EnemyKind::FLAME_JET) activeHelpers++;
            }
            if (activeHelpers < 2) {
                EnemyObj m;
                m.kind = (boss.hp <= 14) ? EnemyKind::CLOWN_BOX : EnemyKind::EMBER_WHEEL;
                m.x = 224.0f;
                m.y = 13.0f * TILE_SIZE;
                m.startX = m.x; m.startY = m.y;
                m.patrolMinX = 32.0f; m.patrolMaxX = 432.0f;
                m.vx = -75.0f; m.vy = 0.0f;
                m.hp = 2; m.maxHp = 2;
                m.facing = (player.x >= m.x) ? 1 : -1;
                m.state = 0; m.timer = 0.4f; m.shootTimer = 1.2f;
                m.animTime = 0.0f; m.hurtFlash = 0.0f; m.alive = true;
                level.enemies.push_back(m);
            }
            assets.playSfx(SfxId::THROW, saveData.sfxVol);
            boss.state = 2;
            boss.timer = 0.0f;
            float dx = (player.x - boss.x);
            float dy = (player.y - boss.y);
            float d = std::max(1.0f, std::sqrt(dx * dx + dy * dy));
            boss.vx = (dx / d) * 215.0f;
            boss.vy = (dy / d) * 215.0f;
        }
    } else {
        boss.x += boss.vx * dt;
        boss.y += boss.vy * dt;
        boss.facing = (boss.vx >= 0.0f) ? 1 : -1;
        if (boss.x <= 28.0f || boss.x >= 420.0f) boss.vx = -boss.vx;
        if (boss.y <= 32.0f || boss.y >= 12.2f * TILE_SIZE) boss.vy = -boss.vy;
        if (boss.timer >= 2.1f) {
            boss.state = 0;
            boss.timer = 0.0f;
            boss.vx = (boss.facing >= 0) ? 140.0f : -140.0f;
            boss.vy = -220.0f;
        }
    }

    if (aabbOverlap(player.x + 3.0f, player.y + 2.0f, 10.0f, 13.0f, boss.x + 4.0f, boss.y + 4.0f, 26.0f, 26.0f)) {
        bool stomping = (player.vy > 30.0f) && (player.y + 8.0f <= boss.y + 10.0f);
        if (player.starTimer > 0.0f || player.dashTimer > 0.0f || stomping) {
            if (boss.hurtFlash <= 0.0f) {
                boss.hp--;
                boss.hurtFlash = 0.35f;
                assets.playSfx(SfxId::ENEMY_HIT, saveData.sfxVol);
                triggerShake(0.18f, 3.5f);
                spawnSparkles(boss.x + 16.0f, boss.y + 16.0f, 12, SDL_Color{255, 160, 90, 255});
                if (stomping) player.vy = -290.0f;
                if (boss.hp <= 0) {
                    boss.alive = false;
                    score += 2400;
                    spawnExplosion(boss.x + 16.0f, boss.y + 16.0f, 7);
                }
            }
        } else {
            hurtPlayer(1, (player.x < boss.x + 16.0f) ? -1.0f : 1.0f);
        }
    }
}

void Game::updateArchBlizzardBoss(EnemyObj& boss, float dt) {
    boss.timer += dt;
    boss.shootTimer -= dt;
    float rage = (boss.hp <= 15) ? 1.35f : 1.0f;

    if (boss.state == 0) {
        float t = boss.animTime * 1.45f * rage;
        boss.x = 224.0f + std::sin(t) * 172.0f;
        boss.y = 84.0f + std::sin(2.0f * t) * 42.0f;
        boss.facing = (std::cos(t) >= 0.0f) ? 1 : -1;
        if (boss.shootTimer <= 0.0f) {
            boss.shootTimer = (boss.hp <= 15) ? 0.72f : 0.95f;
            float baseAng = boss.animTime * 2.2f;
            for (int k = 0; k < 4; ++k) {
                float a = baseAng + k * 1.5708f;
                spawnBossProj(projectiles, false, 3, boss.x + 14.0f, boss.y + 14.0f,
                              std::cos(a) * 145.0f, std::sin(a) * 145.0f, 2.8f);
            }
            assets.playSfx(SfxId::THROW, saveData.sfxVol);
        }
        if (boss.timer >= 5.0f) {
            boss.state = 1;
            boss.timer = 0.0f;
        }
    } else if (boss.state == 1) {
        boss.x += (224.0f - boss.x) * 4.0f * dt;
        boss.y += (58.0f - boss.y) * 4.0f * dt;
        if (boss.timer >= 0.85f) {
            for (int k = -2; k <= 2; ++k) {
                spawnBossProj(projectiles, false, 6, boss.x + 14.0f, boss.y + 14.0f,
                              k * 48.0f, 138.0f, 2.8f);
            }
            int activeHelpers = 0;
            for (const auto& h : level.enemies) {
                if (h.alive && !isBossEnemy(h.kind) && h.kind != EnemyKind::ICICLE_DROP &&
                    h.kind != EnemyKind::SPIN_SAW && h.kind != EnemyKind::FLAME_JET) activeHelpers++;
            }
            if (activeHelpers < 2) {
                EnemyObj m;
                m.kind = (boss.hp <= 15) ? EnemyKind::ICE_MAGE : EnemyKind::SPOOKY_GHOST;
                m.x = (player.x < 240.0f) ? 380.0f : 64.0f;
                m.y = 76.0f;
                m.startX = m.x; m.startY = m.y;
                m.patrolMinX = 32.0f; m.patrolMaxX = 432.0f;
                m.vx = -48.0f; m.vy = 0.0f;
                m.hp = 2; m.maxHp = 2;
                m.facing = -1; m.state = 0; m.timer = 0.4f; m.shootTimer = 1.4f;
                m.animTime = 0.0f; m.hurtFlash = 0.0f; m.alive = true;
                level.enemies.push_back(m);
            }
            boss.state = 2;
            boss.timer = 0.0f;
            boss.startY = clampf(player.y, 64.0f, 192.0f);
            boss.vx = (player.x >= boss.x) ? 225.0f : -225.0f;
        }
    } else {
        boss.y += (boss.startY - boss.y) * 4.0f * dt;
        boss.x += boss.vx * dt;
        if (boss.x <= 28.0f) boss.vx = std::fabs(boss.vx);
        if (boss.x >= 420.0f) boss.vx = -std::fabs(boss.vx);
        boss.facing = (boss.vx >= 0.0f) ? 1 : -1;
        if (boss.timer >= 2.2f) {
            boss.state = 0;
            boss.timer = 0.0f;
        }
    }

    if (aabbOverlap(player.x + 3.0f, player.y + 2.0f, 10.0f, 13.0f, boss.x + 4.0f, boss.y + 4.0f, 28.0f, 28.0f)) {
        bool stomping = (player.vy > 30.0f) && (player.y + 8.0f <= boss.y + 10.0f);
        if (player.starTimer > 0.0f || player.dashTimer > 0.0f || stomping) {
            if (boss.hurtFlash <= 0.0f) {
                boss.hp--;
                boss.hurtFlash = 0.35f;
                assets.playSfx(SfxId::ENEMY_HIT, saveData.sfxVol);
                triggerShake(0.18f, 3.5f);
                spawnSparkles(boss.x + 16.0f, boss.y + 16.0f, 12, SDL_Color{150, 235, 255, 255});
                if (stomping) player.vy = -290.0f;
                if (boss.hp <= 0) {
                    boss.alive = false;
                    score += 2600;
                    spawnExplosion(boss.x + 16.0f, boss.y + 16.0f, 7);
                }
            }
        } else {
            hurtPlayer(1, (player.x < boss.x + 16.0f) ? -1.0f : 1.0f);
        }
    }
}

void Game::updateWonderBoss(EnemyObj& boss, float dt) {
    boss.timer += dt;
    boss.shootTimer -= dt;
    float rage = (boss.hp <= 16) ? 1.25f : 1.0f;

    if (boss.state == 0) {
        boss.x += boss.facing * 105.0f * rage * dt;
        boss.y = 54.0f + std::sin(boss.animTime * 4.2f) * 20.0f;
        if (boss.x <= 36.0f) boss.facing = 1;
        if (boss.x >= 412.0f) boss.facing = -1;
        if (boss.shootTimer <= 0.0f) {
            boss.shootTimer = (boss.hp <= 16) ? 0.85f : 1.15f;
            float ang = std::atan2((player.y + 8.0f) - (boss.y + 16.0f), (player.x + 8.0f) - (boss.x + 16.0f));
            for (int off : {-1, 1}) {
                spawnBossProj(projectiles, false, 6, boss.x + 12.0f, boss.y + 14.0f,
                              std::cos(ang + off * 0.16f) * 165.0f, std::sin(ang + off * 0.16f) * 165.0f, 2.8f);
            }
            assets.playSfx(SfxId::THROW, saveData.sfxVol);
        }
        if (boss.timer >= 4.2f) {
            boss.state = 1;
            boss.timer = 0.0f;
        }
    } else if (boss.state == 1) {
        boss.x += (224.0f - boss.x) * 4.5f * dt;
        boss.y += (64.0f - boss.y) * 4.5f * dt;
        if (boss.timer >= 0.82f) {
            for (int s = 0; s < 3; ++s) {
                float sx = clampf(96.0f + s * 136.0f + (std::rand() % 32 - 16), 36.0f, 428.0f);
                spawnBossProj(projectiles, false, 8, sx, 13.0f * TILE_SIZE, 0.0f, 0.0f, 1.25f);
            }
            int activeHelpers = 0;
            for (const auto& h : level.enemies) {
                if (h.alive && !isBossEnemy(h.kind) && h.kind != EnemyKind::ICICLE_DROP &&
                    h.kind != EnemyKind::SPIN_SAW && h.kind != EnemyKind::FLAME_JET) activeHelpers++;
            }
            if (activeHelpers < 2) {
                EnemyObj m;
                m.kind = (boss.hp <= 16) ? EnemyKind::SNOW_GOBLIN : EnemyKind::FROST_WRAITH;
                m.x = (player.x < 240.0f) ? 380.0f : 68.0f;
                m.y = (m.kind == EnemyKind::FROST_WRAITH) ? 88.0f : 13.0f * TILE_SIZE;
                m.startX = m.x; m.startY = m.y;
                m.patrolMinX = 32.0f; m.patrolMaxX = 432.0f;
                m.vx = -60.0f; m.vy = 0.0f;
                m.hp = 2; m.maxHp = 2;
                m.facing = -1; m.state = 0; m.timer = 0.4f; m.shootTimer = 1.1f;
                m.animTime = 0.0f; m.hurtFlash = 0.0f; m.alive = true;
                level.enemies.push_back(m);
            }
            assets.playSfx(SfxId::THROW, saveData.sfxVol);
            boss.state = 2;
            boss.timer = 0.0f;
        }
    } else {
        float ang = boss.timer * 3.4f;
        boss.x = 224.0f + std::cos(ang) * 150.0f;
        boss.y = 128.0f + std::sin(ang * 2.0f) * 32.0f;
        if (boss.shootTimer <= 0.0f) {
            boss.shootTimer = 0.65f;
            float ringA = boss.animTime * 2.5f;
            for (int k = 0; k < 6; ++k) {
                float a = ringA + k * 1.0472f;
                spawnBossProj(projectiles, false, 1, boss.x + 14.0f, boss.y + 14.0f,
                              std::cos(a) * 128.0f, std::sin(a) * 128.0f, 2.5f);
            }
        }
        if (boss.timer >= 2.8f) {
            boss.state = 0;
            boss.timer = 0.0f;
        }
    }

    if (aabbOverlap(player.x + 3.0f, player.y + 2.0f, 10.0f, 13.0f, boss.x + 4.0f, boss.y + 4.0f, 28.0f, 28.0f)) {
        bool stomping = (player.vy > 30.0f) && (player.y + 8.0f <= boss.y + 10.0f);
        if (player.starTimer > 0.0f || player.dashTimer > 0.0f || stomping) {
            if (boss.hurtFlash <= 0.0f) {
                boss.hp--;
                boss.hurtFlash = 0.35f;
                assets.playSfx(SfxId::ENEMY_HIT, saveData.sfxVol);
                triggerShake(0.18f, 3.5f);
                spawnSparkles(boss.x + 16.0f, boss.y + 16.0f, 12, SDL_Color{185, 245, 255, 255});
                if (stomping) player.vy = -290.0f;
                if (boss.hp <= 0) {
                    boss.alive = false;
                    score += 3000;
                    spawnExplosion(boss.x + 16.0f, boss.y + 16.0f, 7);
                }
            }
        } else {
            hurtPlayer(1, (player.x < boss.x + 16.0f) ? -1.0f : 1.0f);
        }
    }
}

void Game::updateAerialBoss(EnemyObj& boss, float dt) {
    boss.timer += dt;
    boss.shootTimer -= dt;
    boss.facing = -1;

    if (boss.state == 0) {
        boss.x += (392.0f + std::cos(boss.animTime * 1.4f) * 34.0f - boss.x) * std::min(1.0f, 4.0f * dt);
        boss.y = 104.0f + std::sin(boss.animTime * 2.4f) * 62.0f;
        if (boss.shootTimer <= 0.0f) {
            boss.shootTimer = (boss.hp <= 12) ? 1.0f : 1.4f;
            float vys[3] = {-40.0f, 0.0f, 40.0f};
            int count = (boss.hp <= 12) ? 3 : 2;
            for (int i = 0; i < count; ++i) {
                spawnBossProj(projectiles, false, 1, boss.x - 4.0f, boss.y + 14.0f,
                              -162.0f, vys[(count == 2) ? (i * 2) : i], 3.2f);
            }
            assets.playSfx(SfxId::THROW, saveData.sfxVol);
        }
        if (boss.timer >= 5.0f) {
            boss.state = 1;
            boss.timer = 0.0f;
            boss.startY = clampf(player.y, 44.0f, 168.0f);
        }
    } else if (boss.state == 1) {
        boss.y += (boss.startY - boss.y) * std::min(1.0f, 6.0f * dt);
        if (boss.timer >= 0.65f) {
            boss.state = 2;
            boss.timer = 0.0f;
            boss.vx = -238.0f;
            boss.vy = (boss.hp <= 12) ? ((player.y < boss.y) ? -55.0f : 55.0f) : 0.0f;
        }
    } else {
        boss.x += boss.vx * dt;
        boss.y = clampf(boss.y + boss.vy * dt, 38.0f, 178.0f);
        if (boss.x <= 150.0f) {
            boss.vx = 215.0f;
            boss.vy = -boss.vy;
        }
        if (boss.vx > 0.0f && boss.x >= 390.0f) {
            boss.state = 0;
            boss.timer = 0.0f;
            boss.vy = 0.0f;
        }
    }

    if (aabbOverlap(player.x + 4.0f, player.y + 3.0f, 38.0f, 14.0f, boss.x + 2.0f, boss.y + 2.0f, 30.0f, 30.0f)) {
        if (player.starTimer > 0.0f || player.dashTimer > 0.0f) {
            if (boss.hurtFlash <= 0.0f) {
                boss.hp--;
                boss.hurtFlash = 0.35f;
                assets.playSfx(SfxId::ENEMY_HIT, saveData.sfxVol);
                triggerShake(0.18f, 3.5f);
                spawnSparkles(boss.x + 16.0f, boss.y + 16.0f, 12, SDL_Color{180, 245, 255, 255});
                if (boss.hp <= 0) {
                    boss.alive = false;
                    score += 2000;
                    spawnExplosion(boss.x + 16.0f, boss.y + 16.0f, 6);
                }
            }
        } else {
            hurtPlayer(1, -1.0f);
        }
    }
}

void Game::updateOverlordBoss(EnemyObj& boss, float dt) {
    boss.timer += dt;
    boss.shootTimer -= dt;
    bool phase2 = (boss.hp <= boss.maxHp / 2);

    if (boss.state == 0) {
        boss.facing = (player.x >= boss.x) ? 1 : -1;
        boss.y = 74.0f + std::sin(boss.animTime * 3.4f) * 16.0f;
        if (boss.shootTimer <= 0.0f) {
            boss.shootTimer = phase2 ? 0.92f : 1.25f;
            spawnSparkles(boss.x + 16.0f, boss.y + 16.0f, 10, SDL_Color{130, 195, 255, 255});
            boss.x = (player.x < 240.0f) ? 384.0f : 64.0f;
            boss.facing = (player.x >= boss.x) ? 1 : -1;
            spawnSparkles(boss.x + 16.0f, boss.y + 16.0f, 12, SDL_Color{210, 150, 255, 255});
            float ang = std::atan2((player.y + 8.0f) - (boss.y + 16.0f), (player.x + 8.0f) - (boss.x + 16.0f));
            int spread = phase2 ? 3 : 2;
            for (int i = 0; i < spread; ++i) {
                float off = (spread == 3) ? ((i - 1) * 0.22f) : ((i == 0) ? -0.14f : 0.14f);
                spawnBossProj(projectiles, false, 5, boss.x + 14.0f, boss.y + 16.0f,
                              std::cos(ang + off) * 188.0f, std::sin(ang + off) * 188.0f, 2.8f);
            }
            assets.playSfx(SfxId::THROW, saveData.sfxVol);
        }
        if (boss.timer >= 3.8f) {
            boss.state = 1;
            boss.timer = 0.0f;
            boss.vy = 0.0f;
            spawnSparkles(boss.x + 16.0f, boss.y + 16.0f, 12, SDL_Color{150, 235, 255, 255});
            boss.x = clampf(player.x - 10.0f, 44.0f, 404.0f);
            boss.y = 42.0f;
        }
    } else if (boss.state == 1) {
        if (boss.timer < 0.58f) {
            boss.x += (clampf(player.x - 10.0f, 44.0f, 404.0f) - boss.x) * 3.5f * dt;
            boss.facing = (player.x >= boss.x) ? 1 : -1;
        } else {
            boss.vy = 320.0f;
            boss.y += boss.vy * dt;
            if (boss.y >= 172.0f) {
                boss.y = 172.0f;
                boss.vy = 0.0f;
                triggerShake(0.28f, 5.5f);
                assets.playSfx(SfxId::ENEMY_HIT, saveData.sfxVol);
                spawnExplosion(boss.x + 16.0f, boss.y + 28.0f, 5);
                for (int off : {-48, 0, 48}) {
                    float sx = clampf(boss.x + 8.0f + static_cast<float>(off), 32.0f, 432.0f);
                    spawnBossProj(projectiles, false, 8, sx, 13.0f * TILE_SIZE, 0.0f, 0.0f, 1.25f);
                }
                boss.state = 2;
                boss.timer = 0.0f;
            }
        }
    } else {
        boss.x += (224.0f - boss.x) * 4.5f * dt;
        boss.y += (64.0f - boss.y) * 4.5f * dt;
        boss.facing = (player.x >= boss.x) ? 1 : -1;
        if (boss.timer >= 0.78f) {
            int ringN = phase2 ? 8 : 6;
            for (int k = 0; k < ringN; ++k) {
                float a = static_cast<float>(k) * (6.28318f / static_cast<float>(ringN)) + boss.animTime;
                spawnBossProj(projectiles, false, 6, boss.x + 14.0f, boss.y + 14.0f,
                              std::cos(a) * 145.0f, std::sin(a) * 145.0f, 3.0f);
            }
            for (int dir : {-1, 1}) {
                spawnBossProj(projectiles, false, 7, boss.x + 8.0f, 12.5f * TILE_SIZE,
                              dir * (phase2 ? 148.0f : 126.0f), 0.0f, 2.8f);
            }
            int activeHelpers = 0;
            for (const auto& other : level.enemies) {
                if (other.alive && !isBossEnemy(other.kind) && other.kind != EnemyKind::ICICLE_DROP &&
                    other.kind != EnemyKind::SPIN_SAW && other.kind != EnemyKind::FLAME_JET) {
                    activeHelpers++;
                }
            }
            if (activeHelpers < (phase2 ? 3 : 2)) {
                EnemyObj w;
                w.kind = (phase2 && (boss.hp % 2 == 0)) ? EnemyKind::ICE_MAGE : EnemyKind::ELF_COMMANDO;
                w.x = (player.x < 240.0f) ? 384.0f : 64.0f;
                w.y = (w.kind == EnemyKind::ICE_MAGE) ? 84.0f : 13.0f * TILE_SIZE;
                w.startX = w.x;
                w.startY = w.y;
                w.patrolMinX = 32.0f;
                w.patrolMaxX = 432.0f;
                w.vx = -60.0f;
                w.vy = 0.0f;
                w.hp = 2;
                w.maxHp = 2;
                w.facing = -1;
                w.state = 0;
                w.timer = 0.4f;
                w.shootTimer = 1.4f;
                w.animTime = 0.0f;
                w.hurtFlash = 0.0f;
                w.alive = true;
                level.enemies.push_back(w);
                spawnSparkles(w.x + 8.0f, w.y + 8.0f, 12, SDL_Color{220, 120, 255, 255});
            }
            assets.playSfx(SfxId::THROW, saveData.sfxVol);
            boss.state = 0;
            boss.timer = 0.0f;
        }
    }

    if (aabbOverlap(player.x + 3.0f, player.y + 2.0f, 10.0f, 13.0f, boss.x + 2.0f, boss.y + 4.0f, 32.0f, 34.0f)) {
        bool stomping = (player.vy > 30.0f) && (player.y + 8.0f <= boss.y + 10.0f);
        if (player.starTimer > 0.0f || player.dashTimer > 0.0f || stomping) {
            if (boss.hurtFlash <= 0.0f) {
                int contactDmg = (player.starTimer > 0.0f) ? 3 : 2;
                boss.hp = std::max(0, boss.hp - contactDmg);
                boss.hurtFlash = 0.30f;
                player.bellCharge = std::min(100, player.bellCharge + 10);
                assets.playSfx(SfxId::ENEMY_HIT, saveData.sfxVol);
                triggerShake(0.20f, 4.0f);
                spawnSparkles(boss.x + 16.0f, boss.y + 16.0f, 16, SDL_Color{220, 150, 255, 255});
                if (player.starTimer > 0.0f) {
                    addFloatingText("STAR SMASH -3!", boss.x, boss.y - 8.0f, SDL_Color{255, 240, 105, 255});
                }
                if (stomping) player.vy = -295.0f;
                if (boss.hp <= 0) {
                    boss.alive = false;
                    score += 4000;
                    spawnExplosion(boss.x + 16.0f, boss.y + 16.0f, 8);
                }
            }
        } else {
            hurtPlayer(1, (player.x < boss.x + 16.0f) ? -1.0f : 1.0f);
        }
    }
}

void Game::updateProjectiles(float dt) {
    for (auto& pr : projectiles) {
        if (!pr.active) continue;
        pr.life -= dt;
        if (pr.life <= 0.0f) {
            pr.active = false;
            continue;
        }

        if (pr.kind == 8) {
            bool sleighHitbox = (level.mode == LevelMode::SLEIGH || level.mode == LevelMode::ENDLESS_SLEIGH);
            float pW = sleighHitbox ? 38.0f : 10.0f;
            if (pr.life > 0.27f && pr.life < 0.87f &&
                aabbOverlap(pr.x, pr.y - 4.0f, 16.0f, 20.0f, player.x + 3.0f, player.y + 2.0f, pW, 13.0f)) {
                hurtPlayer(1, (player.x < pr.x + 8.0f) ? -1.0f : 1.0f);
            }
            continue;
        }

        if (pr.kind == 0 || pr.kind == 1 || pr.kind == 9) {
            pr.vy += (pr.kind == 9 ? 55.0f : 120.0f) * dt;
        } else if (pr.kind == 2) {
            pr.vy += 420.0f * dt;
        } else if (pr.kind == 4) {
            pr.vy += 200.0f * dt;
        }

        pr.x += pr.vx * dt;
        pr.y += pr.vy * dt;

        if (pr.kind == 2) {
            for (auto& ch : level.chimneys) {
                if (!ch.delivered && aabbOverlap(pr.x, pr.y, 12, 12, ch.x - 4.0f, ch.y - 6.0f, static_cast<float>(ch.width + 8), 22.0f)) {
                    ch.delivered = true;
                    ch.animTimer = 1.0f;
                    chimneysLit++;
                    saveData.totalChimneysLifetime++;
                    comboCount++;
                    comboTimer = 2.8f;
                    player.bellCharge = std::min(100, player.bellCharge + 18);
                    int pts = 350 + std::min(comboCount - 1, 6) * 35;
                    score += pts;
                    pr.active = false;
                    assets.playSfx(SfxId::CHIMNEY, saveData.sfxVol);
                    spawnSmoke(ch.x + 16.0f, ch.y, 5);
                    spawnSparkles(ch.x + 16.0f, ch.y, 14, SDL_Color{255, 230, 80, 255});
                    addFloatingText("DELIVERED! +" + std::to_string(pts), ch.x - 16.0f, ch.y - 12.0f, SDL_Color{255, 235, 110, 255});
                    if (saveData.totalChimneysLifetime >= 30) {
                        unlockAchievement(1, "CHIMNEY MASTER");
                    }
                    break;
                }
            }
            if (!pr.active) continue;
        }

        int tx = static_cast<int>((pr.x + 4.0f) / TILE_SIZE);
        int ty = static_cast<int>((pr.y + 4.0f) / TILE_SIZE);
        if (getTileSolid(tx, ty) == TILE_SOLID || getTileSolid(tx, ty) == TILE_ICE_SLIP) {
            pr.active = false;
            spawnSparkles(pr.x + 4.0f, pr.y + 4.0f, 4, SDL_Color{225, 245, 255, 255});
            continue;
        }

        if (pr.fromPlayer) {
            for (auto& e : level.enemies) {
                if (!e.alive) continue;
                if (e.kind == EnemyKind::ICICLE_DROP && e.state == 3) continue;
                if (e.kind == EnemyKind::AMBUSH_IMP && e.state == 0) continue;
                if (e.kind == EnemyKind::CLOWN_BOX && e.state == 2) continue;
                float ew = isBossEnemy(e.kind) ? 32.0f : ((e.kind == EnemyKind::SNOWFLAKE_FLY) ? 24.0f : 16.0f);
                float eh = isBossEnemy(e.kind) ? 32.0f : ((e.kind == EnemyKind::SNOWFLAKE_FLY) ? 24.0f : ((e.kind == EnemyKind::FLAME_JET) ? 32.0f : 16.0f));
                float eyOff = (e.kind == EnemyKind::FLAME_JET) ? (e.y - 16.0f) : e.y;
                if (aabbOverlap(pr.x, pr.y, 10.0f, 10.0f, e.x, eyOff, ew, eh)) {
                    pr.active = false;
                    if (e.kind == EnemyKind::SPIN_SAW || e.kind == EnemyKind::FLAME_JET) {
                        assets.playSfx(SfxId::MENU_MOVE, saveData.sfxVol);
                        spawnSparkles(pr.x + 4.0f, pr.y + 4.0f, 6, SDL_Color{255, 225, 110, 255});
                        break;
                    }
                    if (e.kind == EnemyKind::ICICLE_DROP) {
                        e.state = 3;
                        e.timer = 2.6f;
                        e.vy = 0.0f;
                        score += 75;
                        player.bellCharge = std::min(100, player.bellCharge + 10);
                        assets.playSfx(SfxId::ENEMY_HIT, saveData.sfxVol);
                        spawnSparkles(e.x + 8.0f, e.y + 8.0f, 10, SDL_Color{165, 240, 255, 255});
                        addFloatingText("+75", e.x, e.y - 6.0f, SDL_Color{165, 240, 255, 255});
                        break;
                    }
                    int shotDmg = (pr.kind == 9) ? 2 : 1;
                    e.hp = std::max(0, e.hp - shotDmg);
                    e.hurtFlash = 0.22f;
                    if (isBossEnemy(e.kind)) {
                        player.bellCharge = std::min(100, player.bellCharge + 4);
                    }
                    assets.playSfx(SfxId::ENEMY_HIT, saveData.sfxVol);
                    SDL_Color hitCol = (pr.kind == 9) ? SDL_Color{255, 240, 95, 255} : SDL_Color{200, 245, 255, 255};
                    spawnSparkles(pr.x + 4.0f, pr.y + 4.0f, 8, hitCol);
                    if (e.hp <= 0) {
                        e.alive = false;
                        int pts = isBossEnemy(e.kind) ? 2500 : ((e.kind == EnemyKind::BOMB_PRESENT) ? 175 :
                                  ((e.kind == EnemyKind::ICE_MAGE) ? 275 :
                                  ((e.kind == EnemyKind::CRAZY_DOLL || e.kind == EnemyKind::FROST_WRAITH || e.kind == EnemyKind::SPOOKY_GHOST ||
                                    e.kind == EnemyKind::ELF_COMMANDO || e.kind == EnemyKind::CLOWN_BOX) ? 250 :
                                  ((e.kind == EnemyKind::EMBER_WHEEL || e.kind == EnemyKind::ELF_GUNNER ||
                                    e.kind == EnemyKind::FROST_ZOMBIE || e.kind == EnemyKind::NAUGHTY_KID ||
                                    e.kind == EnemyKind::AMBUSH_IMP || e.kind == EnemyKind::SNOW_GOBLIN) ? 225 : 150))));
                        score += pts;
                        player.bellCharge = std::min(100, player.bellCharge + 15);
                        if (isBossEnemy(e.kind)) {
                            spawnExplosion(e.x + 16.0f, e.y + 16.0f, 6);
                        } else if (e.kind == EnemyKind::BOMB_PRESENT || e.kind == EnemyKind::EMBER_WHEEL || e.kind == EnemyKind::CLOWN_BOX) {
                            spawnExplosion(e.x + 8.0f, e.y + 8.0f, 5);
                        } else {
                            spawnSmoke(e.x + 8.0f, e.y + 8.0f, 4);
                        }
                        addFloatingText("+" + std::to_string(pts), e.x, e.y - 6.0f, SDL_Color{255, 240, 120, 255});
                    }
                    break;
                }
            }
        } else {
            bool sleighHitbox = (level.mode == LevelMode::SLEIGH || level.mode == LevelMode::ENDLESS_SLEIGH);
            float pW = sleighHitbox ? 38.0f : 10.0f;
            float hx = (pr.kind == 7) ? pr.x : ((pr.kind == 5 || pr.kind == 6) ? pr.x : (pr.x + 2.0f));
            float hy = (pr.kind == 7) ? pr.y : ((pr.kind == 5 || pr.kind == 6) ? pr.y : (pr.y + 2.0f));
            float hw = (pr.kind == 7) ? 16.0f : ((pr.kind == 5 || pr.kind == 6) ? 12.0f : 8.0f);
            float hh = (pr.kind == 7) ? 20.0f : ((pr.kind == 5 || pr.kind == 6) ? 12.0f : 8.0f);
            if (aabbOverlap(hx, hy, hw, hh, player.x + 3.0f, player.y + 2.0f, pW, 13.0f)) {
                pr.active = false;
                hurtPlayer(1, (pr.vx >= 0.0f) ? 1.0f : -1.0f);
            }
        }
    }
    projectiles.erase(
        std::remove_if(projectiles.begin(), projectiles.end(), [](const Projectile& p) { return !p.active; }),
        projectiles.end()
    );
}

void Game::updatePickups(float dt) {
    bool sleighShape = (level.mode == LevelMode::SLEIGH || level.mode == LevelMode::ENDLESS_SLEIGH);
    float pw = sleighShape ? 44.0f : 14.0f;
    float ph = sleighShape ? 18.0f : 16.0f;
    float pCx = player.x + pw * 0.5f;
    float pCy = player.y + ph * 0.5f;

    for (auto& pk : level.pickups) {
        if (pk.collected) continue;
        pk.phase += dt * 3.5f;
        if (player.magnetTimer > 0.0f && pk.kind == PickupKind::PRESENT) {
            float dx = pCx - (pk.x + 8.0f);
            float dy = pCy - (pk.y + 8.0f);
            float dist = std::sqrt(dx * dx + dy * dy);
            if (dist > 1.0f && dist < 115.0f) {
                pk.x += (dx / dist) * 245.0f * dt;
                pk.baseY += (dy / dist) * 245.0f * dt;
            }
        }
        pk.y = pk.baseY + std::sin(pk.phase) * 2.5f;

        if (aabbOverlap(player.x + 1.0f, player.y, pw, ph, pk.x + 1.0f, pk.y + 1.0f, 14.0f, 14.0f)) {
            pk.collected = true;
            if (pk.kind == PickupKind::PRESENT) {
                presentsCollected++;
                comboCount++;
                comboTimer = 2.5f;
                player.bellCharge = std::min(100, player.bellCharge + 8);
                int pts = 100 + std::min(comboCount - 1, 8) * 25;
                score += pts;
                assets.playSfx(SfxId::PRESENT, saveData.sfxVol);
                spawnSparkles(pk.x + 8.0f, pk.y + 8.0f, 8, SDL_Color{255, 230, 120, 255});
                addFloatingText("+" + std::to_string(pts), pk.x, pk.y - 6.0f, SDL_Color{255, 240, 140, 255});
                if (comboCount >= 10) {
                    unlockAchievement(7, "COMBO MASTER");
                }
            } else if (pk.kind == PickupKind::COCOA) {
                assets.playSfx(SfxId::POWERUP, saveData.sfxVol);
                if (player.hp < player.maxHp) {
                    player.hp++;
                    addFloatingText("COCOA +1 HP!", pk.x - 10.0f, pk.y - 8.0f, SDL_Color{255, 175, 195, 255});
                } else {
                    player.cocoaReserve++;
                    score += 200;
                    addFloatingText("COCOA SAVED!", pk.x - 10.0f, pk.y - 8.0f, SDL_Color{255, 210, 140, 255});
                }
                spawnSparkles(pk.x + 8.0f, pk.y + 8.0f, 10, SDL_Color{255, 165, 180, 255});
            } else if (pk.kind == PickupKind::STAR) {
                player.starTimer = isBossStage(level.id) ? 5.0f : 6.5f;
                score += 300;
                assets.playSfx(SfxId::POWERUP, saveData.sfxVol);
                spawnSparkles(pk.x + 8.0f, pk.y + 8.0f, 16, SDL_Color{255, 245, 90, 255});
                addFloatingText("STARLIGHT POWER!", pk.x - 16.0f, pk.y - 10.0f, SDL_Color{255, 250, 110, 255});
            } else if (pk.kind == PickupKind::MAGNET_BELL) {
                score += 250;
                assets.playSfx(SfxId::POWERUP, saveData.sfxVol);
                if (isBossStage(level.id)) {
                    player.bellCharge = 100;
                    player.shieldHits = std::min(2, player.shieldHits + 1);
                    spawnSparkles(pk.x + 8.0f, pk.y + 8.0f, 18, SDL_Color{130, 240, 255, 255});
                    addFloatingText("BELL SHIELD + NOVA!", pk.x - 20.0f, pk.y - 10.0f, SDL_Color{140, 245, 255, 255});
                } else {
                    player.magnetTimer = 11.0f;
                    spawnSparkles(pk.x + 8.0f, pk.y + 8.0f, 14, SDL_Color{255, 130, 130, 255});
                    addFloatingText("MAGNET BELL!", pk.x - 14.0f, pk.y - 10.0f, SDL_Color{255, 150, 150, 255});
                }
            } else if (pk.kind == PickupKind::TRIPLE_SHOT) {
                player.tripleTimer = 11.0f;
                score += 250;
                assets.playSfx(SfxId::POWERUP, saveData.sfxVol);
                spawnSparkles(pk.x + 8.0f, pk.y + 8.0f, 14, SDL_Color{120, 230, 255, 255});
                addFloatingText("TRIPLE SNOWBALL!", pk.x - 18.0f, pk.y - 10.0f, SDL_Color{140, 235, 255, 255});
            } else if (pk.kind == PickupKind::WREATH_CHECKPOINT) {
                player.spawnX = pk.x;
                player.spawnY = pk.y;
                player.safeX = pk.x;
                player.safeY = pk.y;
                score += 150;
                assets.playSfx(SfxId::BELL, saveData.sfxVol);
                spawnSparkles(pk.x + 8.0f, pk.y + 8.0f, 12, SDL_Color{120, 255, 145, 255});
                addFloatingText("CHECKPOINT!", pk.x - 12.0f, pk.y - 10.0f, SDL_Color{140, 255, 160, 255});
            }
        }
    }
}

void Game::updateChimneys(float dt) {
    if (level.mode == LevelMode::SLEIGH || level.mode == LevelMode::ENDLESS_SLEIGH) return;
    for (auto& ch : level.chimneys) {
        if (ch.delivered) {
            ch.animTimer += dt;
            continue;
        }
        if (aabbOverlap(player.x, player.y, 16.0f, 18.0f, ch.x - 2.0f, ch.y - 6.0f, static_cast<float>(ch.width + 4), 14.0f)) {
            ch.delivered = true;
            ch.animTimer = 0.0f;
            chimneysLit++;
            saveData.totalChimneysLifetime++;
            comboCount++;
            comboTimer = 2.8f;
            player.bellCharge = std::min(100, player.bellCharge + 18);
            int pts = 300 + std::min(comboCount - 1, 6) * 35;
            score += pts;
            assets.playSfx(SfxId::CHIMNEY, saveData.sfxVol);
            spawnSmoke(ch.x + 16.0f, ch.y, 5);
            spawnSparkles(ch.x + 16.0f, ch.y, 14, SDL_Color{255, 230, 85, 255});
            addFloatingText("GIFT DELIVERED! +" + std::to_string(pts), ch.x - 24.0f, ch.y - 12.0f, SDL_Color{255, 238, 120, 255});
            if (saveData.totalChimneysLifetime >= 30) {
                unlockAchievement(1, "CHIMNEY MASTER");
            }
        }
    }
}

void Game::updateParticles(float dt) {
    for (auto& p : particles) {
        p.life -= dt;
        p.x += p.vx * dt;
        p.y += p.vy * dt;
        if (p.kind == 0) {
            p.vy += 45.0f * dt;
        }
    }
    particles.erase(
        std::remove_if(particles.begin(), particles.end(), [](const Particle& p) { return p.life <= 0.0f; }),
        particles.end()
    );

    for (auto& ft : floatingTexts) {
        ft.life -= dt;
        ft.y += ft.vy * dt;
    }
    floatingTexts.erase(
        std::remove_if(floatingTexts.begin(), floatingTexts.end(), [](const FloatingText& f) { return f.life <= 0.0f; }),
        floatingTexts.end()
    );
}

void Game::updateCamera(float dt) {
    float maxCamX = std::max(0.0f, static_cast<float>(level.width * TILE_SIZE - VIRTUAL_W));
    float maxCamY = std::max(0.0f, static_cast<float>(level.height * TILE_SIZE - VIRTUAL_H));

    if (level.mode == LevelMode::ENDLESS_SLEIGH || level.mode == LevelMode::BOSS || level.id == 11) {
        camX = 0.0f;
        camY = 0.0f;
    } else if (level.mode == LevelMode::SLEIGH) {
        camX = clampf(camX + level.scrollSpeed * dt, 0.0f, maxCamX);
        if (player.x - camX > VIRTUAL_W * 0.65f) {
            camX = clampf(player.x - VIRTUAL_W * 0.65f, 0.0f, maxCamX);
        }
        camY = 0.0f;
    } else {
        float targetX = player.x + 8.0f + player.facing * 42.0f - VIRTUAL_W * 0.45f;
        float targetY = player.y + 8.0f - VIRTUAL_H * 0.56f;
        targetX = clampf(targetX, 0.0f, maxCamX);
        targetY = clampf(targetY, 0.0f, maxCamY);
        camX += (targetX - camX) * std::min(1.0f, 7.5f * dt);
        camY += (targetY - camY) * std::min(1.0f, 7.5f * dt);
    }
}

void Game::render(SDL_Renderer* r) {
    SDL_SetRenderDrawColor(r, 20, 26, 52, 255);
    SDL_RenderClear(r);

    switch (state) {
        case GameState::TITLE:
            renderTitle(r);
            if (versionNoticeOpen) renderVersionNotice(r);
            break;
        case GameState::LEVEL_SELECT: renderLevelSelect(r); break;
        case GameState::ACHIEVEMENTS: renderAchievements(r); break;
        case GameState::OPTIONS:
            renderOptions(r);
            if (versionNoticeOpen) renderVersionNotice(r);
            break;
        case GameState::CREDITS: renderCredits(r); break;
        case GameState::LEVEL_INTRO:
            renderBackground(r);
            renderSnow(r);
            renderTilesAndDecors(r);
            renderChimneys(r);
            renderPlatforms(r);
            renderPickups(r);
            renderEnemies(r);
            renderPlayer(r);
            renderLevelIntro(r);
            break;
        case GameState::PLAYING:
        case GameState::PAUSED:
        case GameState::LEVEL_CLEAR:
        case GameState::GAME_OVER:
            renderBackground(r);
            renderSnow(r);
            renderTilesAndDecors(r);
            renderChimneys(r);
            renderPlatforms(r);
            renderPickups(r);
            renderEnemies(r);
            renderPlayer(r);
            renderProjectiles(r);
            renderParticles(r);
            if (novaFlashTimer > 0.0f) {
                SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
                uint8_t a = static_cast<uint8_t>((novaFlashTimer / 0.45f) * 140.0f);
                SDL_SetRenderDrawColor(r, 255, 245, 170, a);
                SDL_RenderFillRect(r, nullptr);
            }
            renderHUD(r);
            if (dialogueActive && dialogueIdx < static_cast<int>(dialogueQueue.size())) {
                const auto& dl = dialogueQueue[dialogueIdx];
                drawPanel(r, 24, VIRTUAL_H - 78, VIRTUAL_W - 48, 66, SDL_Color{16, 22, 48, 242}, SDL_Color{245, 205, 85, 255});
                SDL_Rect pDst{36, VIRTUAL_H - 64, 32, 32};
                if (dl.speaker == 0) {
                    SDL_Rect pSrc{120, 56, 40, 40};
                    SDL_Rect sDst{34, VIRTUAL_H - 68, 36, 36};
                    SDL_RenderCopy(r, assets.santaCute, &pSrc, &sDst);
                } else if (dl.speaker == 1) {
                    SDL_Rect pSrc{0, 32, 16, 16};
                    SDL_RenderCopy(r, assets.enemiesExtra, &pSrc, &pDst);
                } else if (dl.speaker == 2) {
                    SDL_Rect pSrc{0, 16, 16, 16};
                    SDL_RenderCopy(r, assets.enemiesExtra, &pSrc, &pDst);
                } else if (dl.speaker == 4) {
                    SDL_Rect pSrc{dialogueVictoryPending ? 320 : 0, 0, 64, 64};
                    SDL_RenderCopy(r, assets.bossOverlord, &pSrc, &pDst);
                } else {
                    SDL_Rect pSrc{0, 64, 32, 32};
                    SDL_RenderCopy(r, assets.enemySnowflake, &pSrc, &pDst);
                }
                std::vector<std::string> wrappedLines;
                auto appendWrapped = [&](const std::string& raw) {
                    std::string rem = raw;
                    while (!rem.empty()) {
                        if (assets.measureTextWidth(0, rem) <= 368) {
                            wrappedLines.push_back(rem);
                            break;
                        }
                        size_t cut = rem.size();
                        while (cut > 1 && assets.measureTextWidth(0, rem.substr(0, cut)) > 368) {
                            cut--;
                        }
                        size_t sp = rem.rfind(' ', cut);
                        if (sp != std::string::npos && sp > 0) cut = sp;
                        wrappedLines.push_back(rem.substr(0, cut));
                        size_t nextStart = (cut < rem.size() && rem[cut] == ' ') ? (cut + 1) : cut;
                        rem = rem.substr(nextStart);
                    }
                };
                appendWrapped(dl.text1);
                appendWrapped(dl.text2);
                assets.drawText(r, 0, dl.name + ":", 78, VIRTUAL_H - 70, SDL_Color{255, 235, 95, 255}, false, true);
                for (size_t li = 0; li < wrappedLines.size() && li < 3; ++li) {
                    SDL_Color lc = (li == 0) ? SDL_Color{245, 248, 255, 255} : SDL_Color{180, 235, 255, 255};
                    assets.drawText(r, 0, wrappedLines[li], 78, VIRTUAL_H - 57 + static_cast<int>(li) * 11, lc, false, true);
                }
                assets.drawText(r, 0, "X: CONTINUE", VIRTUAL_W - 118, VIRTUAL_H - 23, SDL_Color{255, 235, 110, 255}, false, true);
            }
            if (state == GameState::PAUSED) renderPaused(r);
            else if (state == GameState::LEVEL_CLEAR) renderLevelClear(r);
            else if (state == GameState::GAME_OVER) renderGameOver(r);
            break;
        case GameState::ENDING:
            renderEnding(r);
            break;
    }

    if (statusBannerTimer > 0.0f && !statusBannerText.empty()) {
        int tw = assets.measureTextWidth(0, statusBannerText);
        int bw = std::max(140, tw + 24);
        int bx = (VIRTUAL_W - bw) / 2;
        int by = 24;
        uint8_t bgA = static_cast<uint8_t>(std::min(1.0f, statusBannerTimer / 0.35f) * 235.0f);
        drawPanel(r, bx, by, bw, 18, SDL_Color{16, 26, 58, bgA}, statusBannerColor);
        assets.drawText(r, 0, statusBannerText, VIRTUAL_W / 2, by + 5, statusBannerColor, true, true);
    }

    SDL_RenderPresent(r);
}

static void drawTiledBg(SDL_Renderer* r, SDL_Texture* tex, int texW, int texH, float scrollX, float factor, int destY, int destW, int destH) {
    if (!tex) return;
    int offset = static_cast<int>(scrollX * factor) % destW;
    if (offset < 0) offset += destW;
    for (int x = -offset; x < VIRTUAL_W; x += destW) {
        SDL_Rect src{0, 0, texW, texH};
        SDL_Rect dst{x, destY, destW, destH};
        SDL_RenderCopy(r, tex, &src, &dst);
    }
}

static void drawTiledSubBg(SDL_Renderer* r, SDL_Texture* tex, int srcY, int texW, int srcH, float scrollX, float factor, int destY, int destW, int destH) {
    if (!tex) return;
    int offset = static_cast<int>(scrollX * factor) % destW;
    if (offset < 0) offset += destW;
    for (int x = -offset; x < VIRTUAL_W; x += destW) {
        SDL_Rect src{0, srcY, texW, srcH};
        SDL_Rect dst{x, destY, destW, destH};
        SDL_RenderCopy(r, tex, &src, &dst);
    }
}

void Game::renderBackground(SDL_Renderer* r) {
    float bgScroll = (level.mode == LevelMode::ENDLESS_SLEIGH) ? endlessDistPx : ((level.id == 11) ? (globalTimer * level.scrollSpeed) : camX);
    if (level.biome == BiomeId::ROOFTOP) {
        drawTiledBg(r, assets.parallaxSky, 320, 180, bgScroll, 0.05f, 0, 480, 272);
        drawTiledBg(r, assets.parallaxCity, 320, 180, bgScroll, 0.22f, 0, 480, 272);
        drawTiledBg(r, assets.parallaxHouses, 320, 180, bgScroll, 0.45f, 0, 480, 272);
    } else if (level.biome == BiomeId::VILLAGE) {
        SDL_SetRenderDrawColor(r, 238, 224, 242, 255);
        SDL_RenderFillRect(r, nullptr);
        drawTiledBg(r, assets.bgMountains, 288, 208, bgScroll, 0.20f, 0, 384, 272);
    } else if (level.biome == BiomeId::ICE) {
        SDL_SetRenderDrawColor(r, 56, 46, 86, 255);
        SDL_RenderFillRect(r, nullptr);
        drawTiledBg(r, assets.bgStarrySnow, 160, 144, bgScroll, 0.25f, 0, 302, 272);
    } else if (level.biome == BiomeId::CITADEL) {
        drawTiledBg(r, assets.bgCitadel, 480, 272, bgScroll, 0.22f, 0, 480, 272);
    } else if (level.biome == BiomeId::WONDERLAND) {
        SDL_SetRenderDrawColor(r, 18, 28, 56, 255);
        SDL_RenderFillRect(r, nullptr);
        drawTiledSubBg(r, assets.bgWonderSky, 0, 960, 112, bgScroll, 0.06f, 0, 960, 112);
        drawTiledSubBg(r, assets.bgWonderHills, 8, 960, 68, bgScroll, 0.14f, 96, 960, 68);
        drawTiledSubBg(r, assets.bgWonderVillage, 8, 960, 64, bgScroll, 0.24f, 152, 960, 62);
        drawTiledSubBg(r, assets.bgWonderTrees, 8, 960, 64, bgScroll, 0.36f, 204, 960, 68);
    } else if (level.biome == BiomeId::OBSIDIAN) {
        drawTiledBg(r, assets.bgObsSky, 960, 272, bgScroll, 0.05f, 0, 960, 272);
        drawTiledBg(r, assets.bgObsPeaks, 960, 272, bgScroll, 0.14f, 0, 960, 272);
        drawTiledBg(r, assets.bgObsCitadel, 960, 272, bgScroll, 0.24f, 0, 960, 272);
        drawTiledBg(r, assets.bgObsArch, 960, 272, bgScroll, 0.36f, 0, 960, 272);
    } else {
        drawTiledBg(r, assets.bgAurora, 480, 272, bgScroll, 0.18f, 0, 480, 272);
    }
}

void Game::renderSnow(SDL_Renderer* r) {
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    for (const auto& s : snowBg) {
        SDL_SetRenderDrawColor(r, 255, 255, 255, s.alpha);
        SDL_Rect rect{static_cast<int>(s.x), static_cast<int>(s.y), s.size, s.size};
        SDL_RenderFillRect(r, &rect);
    }
}

static SDL_Rect getTileSrcRect(uint8_t vis, float timer, SDL_Texture*& outTex, AssetManager& a) {
    outTex = a.tilesBiomes;
    switch (vis) {
        case VIS_BRICK_TOP: outTex = a.holidaySheet; return {176, 0, 16, 16};
        case VIS_BRICK_MID: outTex = a.holidaySheet; return {192, 0, 16, 16};
        case VIS_CHIMNEY_TOP: outTex = a.holidaySheet; return {208, 0, 16, 16};
        case VIS_CHIMNEY_DARK: outTex = a.holidaySheet; return {240, 0, 16, 16};
        case VIS_FIRE_ANIM: {
            outTex = a.holidaySheet;
            int f = static_cast<int>(timer * 8.0f) % 4;
            return {f * 16, 48, 16, 16};
        }
        case VIS_MERRY_M: outTex = a.holidaySheet; return {176, 80, 16, 16};
        case VIS_MERRY_E: outTex = a.holidaySheet; return {192, 80, 16, 16};
        case VIS_MERRY_R: outTex = a.holidaySheet; return {208, 80, 16, 16};
        case VIS_MERRY_Y: outTex = a.holidaySheet; return {240, 80, 16, 16};
        case VIS_MERRY_X: outTex = a.holidaySheet; return {184, 96, 16, 16};
        case VIS_MERRY_A: outTex = a.holidaySheet; return {216, 96, 16, 16};
        case VIS_MERRY_S: outTex = a.holidaySheet; return {232, 96, 16, 16};
        case VIS_SNOW_TOP_L: return {0, 0, 16, 16};
        case VIS_SNOW_TOP_M: return {16, 0, 16, 16};
        case VIS_SNOW_TOP_R: return {32, 0, 16, 16};
        case VIS_SNOW_MID_L: return {0, 16, 16, 16};
        case VIS_SNOW_MID_M: return {16, 16, 16, 16};
        case VIS_SNOW_MID_R: return {32, 16, 16, 16};
        case VIS_SNOW_BOT_L: return {0, 32, 16, 16};
        case VIS_SNOW_BOT_M: return {16, 32, 16, 16};
        case VIS_SNOW_BOT_R: return {32, 32, 16, 16};
        case VIS_SNOW_BRIDGE_L: return {48, 0, 16, 16};
        case VIS_SNOW_BRIDGE_M: return {64, 0, 16, 16};
        case VIS_SNOW_BRIDGE_R: return {80, 0, 16, 16};
        case VIS_ICE_TOP_L: return {96, 0, 16, 16};
        case VIS_ICE_TOP_M: return {112, 0, 16, 16};
        case VIS_ICE_TOP_R: return {128, 0, 16, 16};
        case VIS_ICE_MID_L: return {96, 16, 16, 16};
        case VIS_ICE_MID_M: return {112, 16, 16, 16};
        case VIS_ICE_MID_R: return {128, 16, 16, 16};
        case VIS_FACTORY_STONE: return {0, 48, 16, 16};
        case VIS_FACTORY_RIVET: return {32, 48, 16, 16};
        case VIS_FACTORY_ICE_BOX: return {48, 48, 16, 16};
        case VIS_FACTORY_CRATE: return {32, 64, 16, 16};
        case VIS_FACTORY_BLUE: return {0, 64, 16, 16};
        case VIS_FACTORY_RED: return {0, 96, 16, 16};
        case VIS_FACTORY_GREEN: return {32, 96, 16, 16};
        case VIS_FACTORY_METAL: return {48, 96, 16, 16};
        case VIS_FACTORY_GIRDER_L: return {64, 48, 16, 16};
        case VIS_FACTORY_GIRDER_M: return {80, 48, 16, 16};
        case VIS_FACTORY_GIRDER_R: return {96, 48, 16, 16};
        case VIS_CITADEL_TOP_L: outTex = a.tilesCitadel; return {0, 0, 16, 16};
        case VIS_CITADEL_TOP_M: outTex = a.tilesCitadel; return {16, 0, 16, 16};
        case VIS_CITADEL_TOP_R: outTex = a.tilesCitadel; return {32, 0, 16, 16};
        case VIS_CITADEL_MID_L: outTex = a.tilesCitadel; return {0, 16, 16, 16};
        case VIS_CITADEL_MID_M: outTex = a.tilesCitadel; return {16, 16, 16, 16};
        case VIS_CITADEL_MID_R: outTex = a.tilesCitadel; return {32, 16, 16, 16};
        case VIS_CITADEL_GIRDER_L: outTex = a.tilesCitadel; return {48, 0, 16, 16};
        case VIS_CITADEL_GIRDER_M: outTex = a.tilesCitadel; return {64, 0, 16, 16};
        case VIS_CITADEL_GIRDER_R: outTex = a.tilesCitadel; return {80, 0, 16, 16};
        case VIS_CITADEL_PILLAR: outTex = a.tilesCitadel; return {96, 0, 16, 16};
        case VIS_WONDER_COBBLE_TOP: outTex = a.tilesWonderland; return {0, 0, 16, 16};
        case VIS_WONDER_COBBLE_MID: outTex = a.tilesWonderland; return {128, 16, 16, 16};
        case VIS_WONDER_BRICK_TOP: outTex = a.tilesWonderland; return {32, 16, 16, 16};
        case VIS_WONDER_BRICK_MID: outTex = a.tilesWonderland; return {176, 16, 16, 16};
        case VIS_WONDER_BRIDGE_L: outTex = a.tilesWonderland; return {48, 0, 16, 16};
        case VIS_WONDER_BRIDGE_M: outTex = a.tilesWonderland; return {64, 0, 16, 16};
        case VIS_WONDER_BRIDGE_R: outTex = a.tilesWonderland; return {80, 0, 16, 16};
        case VIS_WONDER_ICE_TOP: outTex = a.tilesWonderland; return {96, 0, 16, 16};
        case VIS_WONDER_ICE_CRACK: outTex = a.tilesWonderland; return {64, 64, 16, 16};
        case VIS_WONDER_CONV_R: outTex = a.tilesWonderland; return {144, 0, 16, 16};
        case VIS_WONDER_CONV_L: outTex = a.tilesWonderland; return {144, 16, 16, 16};
        case VIS_WONDER_GEAR_TOP: outTex = a.tilesWonderland; return {176, 0, 16, 16};
        case VIS_WONDER_GEAR_MID: outTex = a.tilesWonderland; return {176, 16, 16, 16};
        case VIS_OBS_ROCK_TOP: outTex = a.tilesObsidian; return {0, 0, 16, 16};
        case VIS_OBS_ROCK_MID: outTex = a.tilesObsidian; return {0, 16, 16, 16};
        case VIS_OBS_GOLD_TOP: outTex = a.tilesObsidian; return {32, 0, 16, 16};
        case VIS_OBS_GOLD_MID: outTex = a.tilesObsidian; return {32, 16, 16, 16};
        case VIS_OBS_CONV_R: outTex = a.tilesObsidian; return {48, 0, 16, 16};
        case VIS_OBS_CONV_L: outTex = a.tilesObsidian; return {48, 16, 16, 16};
        case VIS_OBS_BRICK_TOP: outTex = a.tilesObsidian; return {0, 32, 16, 16};
        case VIS_OBS_BRICK_MID: outTex = a.tilesObsidian; return {0, 48, 16, 16};
        case VIS_OBS_RUNE: outTex = a.tilesObsidian; return {32, 32, 16, 16};
        case VIS_OBS_SCAFFOLD: outTex = a.tilesObsidian; return {32, 48, 16, 16};
        case VIS_OBS_ISLAND_L: outTex = a.tilesObsidian; return {0, 64, 16, 16};
        case VIS_OBS_ISLAND_M: outTex = a.tilesObsidian; return {16, 64, 16, 16};
        case VIS_OBS_ISLAND_R: outTex = a.tilesObsidian; return {32, 64, 16, 16};
        case VIS_OBS_SPIKE: outTex = a.tilesObsidian; return {144, 32, 16, 16};
        case VIS_OBS_ICICLE: outTex = a.tilesObsidian; return {160, 32, 16, 16};
        case VIS_POP_SPIKE: {
            outTex = a.trapsMore;
            float ph = std::fmod(timer, 3.0f);
            int f = (ph < 1.35f) ? 0 : ((ph < 1.85f) ? 1 : ((static_cast<int>(timer * 10.0f) % 2 == 0) ? 2 : 3));
            return {f * 16, 16, 16, 16};
        }
        case VIS_SPIKE_ICE: return {112, 48, 16, 16};
        case VIS_SPRING_CANDY: return {128, 48, 16, 16};
        default: return {0, 0, 16, 16};
    }
}

void Game::renderTilesAndDecors(SDL_Renderer* r) {
    float sx = (shakeTimer > 0.0f) ? static_cast<float>((std::rand() % 5) - 2) * (shakeStrength * 0.4f) : 0.0f;
    float sy = (shakeTimer > 0.0f) ? static_cast<float>((std::rand() % 5) - 2) * (shakeStrength * 0.4f) : 0.0f;
    int ox = static_cast<int>(camX + sx);
    int oy = static_cast<int>(camY + sy);

    for (const auto& d : level.decors) {
        int dx = static_cast<int>(d.x) - ox;
        int dy = static_cast<int>(d.y) - oy;
        if (dx < -96 || dx > VIRTUAL_W + 32 || dy < -96 || dy > VIRTUAL_H + 32) continue;

        SDL_Texture* tex = assets.tilesBiomes;
        SDL_Rect src{0, 0, 16, 16};
        SDL_Rect dst{dx, dy, 16, 16};

        switch (d.kind) {
            case DecorKind::TREE_XMAS_SMALL: {
                tex = assets.holidaySheet;
                int f = static_cast<int>(globalTimer * 4.0f) % 4;
                src = {112 + f * 16, 96, 16, 16};
                dst = {dx, dy, 16, 16};
                break;
            }
            case DecorKind::TREE_SNOW_PINE:
                src = {0, 112, 48, 48};
                dst = {dx, dy, 48, 48};
                break;
            case DecorKind::TREE_DARK_PINE:
                src = {48, 112, 48, 48};
                dst = {dx, dy, 48, 48};
                break;
            case DecorKind::TREE_FROST_PINE:
                src = {96, 112, 32, 32};
                dst = {dx, dy, 32, 32};
                break;
            case DecorKind::TREE_MAIN_VILLAGE:
                src = {128, 112, 48, 64};
                dst = {dx, dy, 48, 64};
                break;
            case DecorKind::COTTAGE:
                src = {176, 112, 80, 48};
                dst = {dx, dy, 80, 48};
                break;
            case DecorKind::LAMP_POST:
                src = {224, 160, 16, 32};
                dst = {dx, dy, 16, 32};
                break;
            case DecorKind::SNOWMAN_PROP:
                src = {176, 176, 16, 16};
                dst = {dx, dy, 16, 16};
                break;
            case DecorKind::SIGN_POST:
                src = {192, 176, 16, 16};
                dst = {dx, dy, 16, 16};
                break;
            case DecorKind::FENCE_SNOW:
                src = {48, 16, 32, 16};
                dst = {dx, dy, 32, 16};
                break;
            case DecorKind::FENCE_ICE:
                src = {144, 0, 48, 16};
                dst = {dx, dy, 48, 16};
                break;
            case DecorKind::CHAINLINK:
                src = {64, 64, 32, 32};
                dst = {dx, dy, 32, 32};
                break;
            case DecorKind::STRING_LIGHTS: {
                int f = static_cast<int>(globalTimer * 5.0f) % 4;
                src = {64 + f * 16, 176, 16, 16};
                dst = {dx, dy, 16, 16};
                break;
            }
            case DecorKind::FIREPLACE: {
                int f = static_cast<int>(globalTimer * 6.0f) % 4;
                src = {f * 16, 176, 16, 16};
                dst = {dx, dy, 16, 16};
                break;
            }
            case DecorKind::SNOW_BUSH:
                src = {48, 32, 16, 16};
                dst = {dx, dy, 16, 16};
                break;
            case DecorKind::MERRY_SIGN:
                tex = assets.holidaySheet;
                src = {176, 80, 80, 16};
                dst = {dx, dy, 80, 16};
                break;
            case DecorKind::WONDER_FENCE:
                tex = assets.tilesWonderland;
                src = {48, 32, 32, 16};
                dst = {dx, dy, 32, 16};
                break;
            case DecorKind::WONDER_LANTERN:
                tex = assets.tilesWonderland;
                src = {80, 32, 16, 32};
                dst = {dx, dy - 16, 16, 32};
                break;
            case DecorKind::WONDER_LIGHTS:
                tex = assets.tilesWonderland;
                src = {0, 64, 48, 16};
                dst = {dx, dy, 48, 16};
                break;
            case DecorKind::WONDER_CRATE:
                tex = assets.tilesWonderland;
                src = {96, 32, 16, 16};
                dst = {dx, dy, 16, 16};
                break;
            case DecorKind::WONDER_STOCKING:
                tex = assets.tilesWonderland;
                src = {112, 32, 16, 16};
                dst = {dx, dy, 16, 16};
                break;
            case DecorKind::WONDER_SIGN:
                tex = assets.tilesWonderland;
                src = {80, 64, 16, 16};
                dst = {dx, dy, 16, 16};
                break;
            case DecorKind::WONDER_SNOWMAN: {
                tex = assets.tilesWonderland;
                int f = (static_cast<int>(globalTimer * 3.0f) + static_cast<int>(d.x)) % 3;
                src = {128 + f * 16, 64, 16, 16};
                dst = {dx, dy, 16, 16};
                break;
            }
            case DecorKind::OBS_BATTLEMENT:
                tex = assets.tilesObsidian;
                src = {48, 64, 48, 16};
                dst = {dx, dy, 48, 16};
                break;
            case DecorKind::OBS_GATE:
                tex = assets.tilesObsidian;
                src = {80, 0, 48, 64};
                dst = {dx, dy - 48, 48, 64};
                break;
            case DecorKind::OBS_LANTERN:
                tex = assets.tilesObsidian;
                src = {128, 0, 16, 32};
                dst = {dx, dy - 16, 16, 32};
                break;
            case DecorKind::OBS_CHAIN:
                tex = assets.tilesObsidian;
                src = {144, 0, 16, 32};
                dst = {dx, dy, 16, 32};
                break;
            case DecorKind::OBS_LADDER:
                tex = assets.tilesObsidian;
                src = {160, 0, 16, 32};
                dst = {dx, dy - 16, 16, 32};
                break;
            case DecorKind::OBS_CRATES:
                tex = assets.tilesObsidian;
                src = {176, 0, 32, 32};
                dst = {dx, dy - 16, 32, 32};
                break;
            case DecorKind::OBS_CRYSTAL:
                tex = assets.tilesObsidian;
                src = {128, 32, 16, 16};
                dst = {dx, dy, 16, 16};
                break;
            case DecorKind::OBS_STAR:
                tex = assets.tilesObsidian;
                src = {176, 32, 16, 16};
                dst = {dx, dy, 16, 16};
                break;
        }
        SDL_RenderCopy(r, tex, &src, &dst);
    }

    int startTx = std::max(0, ox / TILE_SIZE);
    int endTx = std::min(level.width - 1, (ox + VIRTUAL_W) / TILE_SIZE + 1);
    int startTy = std::max(0, oy / TILE_SIZE);
    int endTy = std::min(level.height - 1, (oy + VIRTUAL_H) / TILE_SIZE + 1);

    for (int ty = startTy; ty <= endTy; ++ty) {
        for (int tx = startTx; tx <= endTx; ++tx) {
            uint8_t vis = level.visual[ty * level.width + tx];
            if (vis == VIS_NONE) continue;

            if (level.solid[ty * level.width + tx] == TILE_CRUMBLE) {
                bool visible = true;
                int shake = 0;
                for (const auto& ct : level.crumbles) {
                    if (ct.tx == tx && ct.ty == ty) {
                        if (ct.state == 2) visible = false;
                        else if (ct.state == 1) shake = (static_cast<int>(globalTimer * 40.0f) % 2) * 2 - 1;
                        break;
                    }
                }
                if (!visible) continue;
                SDL_Texture* tex = nullptr;
                SDL_Rect src = getTileSrcRect(vis, globalTimer, tex, assets);
                SDL_Rect dst{tx * TILE_SIZE - ox + shake, ty * TILE_SIZE - oy, TILE_SIZE, TILE_SIZE};
                SDL_RenderCopy(r, tex, &src, &dst);
                continue;
            }

            SDL_Texture* tex = nullptr;
            SDL_Rect src = getTileSrcRect(vis, globalTimer, tex, assets);
            int scrollShift = ((level.mode == LevelMode::ENDLESS_SLEIGH || level.id == 11) && ty >= 14) ? (static_cast<int>((level.mode == LevelMode::ENDLESS_SLEIGH ? endlessDistPx : globalTimer * level.scrollSpeed)) % TILE_SIZE) : 0;
            SDL_Rect dst{tx * TILE_SIZE - ox - scrollShift, ty * TILE_SIZE - oy, TILE_SIZE, TILE_SIZE};
            SDL_RenderCopy(r, tex, &src, &dst);
        }
    }

    if ((level.mode == LevelMode::PLATFORM || level.mode == LevelMode::SLEIGH) && level.id != 11) {
        int gx = static_cast<int>(level.exitX) - ox;
        int gy = static_cast<int>(level.exitY) - oy;
        if (gx > -64 && gx < VIRTUAL_W + 64) {
            if (level.mode == LevelMode::PLATFORM) {
                SDL_Rect sleighSrc{0, 0, 24, 16};
                SDL_Rect sleighDst{gx, gy, 24, 16};
                SDL_RenderCopy(r, assets.holidaySheet, &sleighSrc, &sleighDst);
                SDL_Rect rudSrc{32, 0, 16, 16};
                SDL_Rect rudDst{gx + 22, gy, 16, 16};
                SDL_RenderCopyEx(r, assets.holidaySheet, &rudSrc, &rudDst, 0.0, nullptr, SDL_FLIP_HORIZONTAL);
            } else {
                SDL_Rect stSrc{16, 0, 16, 16};
                SDL_Rect stDst{gx, gy, 24, 24};
                SDL_RenderCopy(r, assets.extraHoliday, &stSrc, &stDst);
            }
            int spF = static_cast<int>(globalTimer * 6.0f) % 2;
            SDL_Rect spSrc{256, 48 + spF * 16, 16, 16};
            SDL_Rect spDst{gx + 6, gy - 16 + static_cast<int>(std::sin(globalTimer * 5.0f) * 3.0f), 16, 16};
            SDL_RenderCopy(r, assets.holidaySheet, &spSrc, &spDst);
            assets.drawText(r, 0, "GOAL", gx + 14, gy - 26, SDL_Color{255, 235, 110, 255}, true, true);
        }
    }
}

void Game::renderChimneys(SDL_Renderer* r) {
    int ox = static_cast<int>(camX);
    int oy = static_cast<int>(camY);
    for (const auto& ch : level.chimneys) {
        int x = static_cast<int>(ch.x) - ox;
        int y = static_cast<int>(ch.y) - oy;
        if (x < -48 || x > VIRTUAL_W + 48) continue;
        if (level.mode == LevelMode::ENDLESS_SLEIGH) {
            for (int row = 0; row < 3; ++row) {
                SDL_Rect cSrc = (row == 0) ? SDL_Rect{208, 0, 16, 16} : SDL_Rect{240, 0, 16, 16};
                SDL_Rect d0{x, y + row * 16, 16, 16};
                SDL_Rect d1{x + 16, y + row * 16, 16, 16};
                SDL_RenderCopy(r, assets.holidaySheet, &cSrc, &d0);
                SDL_RenderCopy(r, assets.holidaySheet, &cSrc, &d1);
            }
        }
        if (!ch.delivered) {
            int bob = static_cast<int>(std::sin(globalTimer * 5.0f) * 3.0f);
            SDL_Rect prSrc{64, 0, 16, 16};
            SDL_Rect prDst{x + 8, y - 20 + bob, 16, 16};
            SDL_SetTextureAlphaMod(assets.holidaySheet, 210);
            SDL_RenderCopy(r, assets.holidaySheet, &prSrc, &prDst);
            SDL_SetTextureAlphaMod(assets.holidaySheet, 255);
        } else {
            int sf = static_cast<int>(globalTimer * 6.0f) % 5;
            SDL_Rect smSrc{sf * 16, 80, 16, 16};
            SDL_Rect smDst{x + 8, y - 16 - static_cast<int>(std::fmod(globalTimer * 18.0f, 12.0f)), 16, 16};
            SDL_RenderCopy(r, assets.holidaySheet, &smSrc, &smDst);
        }
    }
}

void Game::renderPlatforms(SDL_Renderer* r) {
    int ox = static_cast<int>(camX);
    int oy = static_cast<int>(camY);
    for (const auto& mp : level.platforms) {
        int px = static_cast<int>(mp.x) - ox;
        int py = static_cast<int>(mp.y) - oy;
        for (int i = 0; i < mp.widthTiles; ++i) {
            SDL_Rect src;
            if (level.biome == BiomeId::CITADEL) {
                src = (i == 0) ? SDL_Rect{48, 0, 16, 16} : ((i == mp.widthTiles - 1) ? SDL_Rect{80, 0, 16, 16} : SDL_Rect{64, 0, 16, 16});
                SDL_Rect dst{px + i * TILE_SIZE, py, TILE_SIZE, TILE_SIZE};
                SDL_RenderCopy(r, assets.tilesCitadel, &src, &dst);
                continue;
            } else if (level.biome == BiomeId::WONDERLAND) {
                src = (i == 0) ? SDL_Rect{48, 0, 16, 16} : ((i == mp.widthTiles - 1) ? SDL_Rect{80, 0, 16, 16} : SDL_Rect{64, 0, 16, 16});
                SDL_Rect dst{px + i * TILE_SIZE, py, TILE_SIZE, TILE_SIZE};
                SDL_RenderCopy(r, assets.tilesWonderland, &src, &dst);
                continue;
            } else if (level.biome == BiomeId::OBSIDIAN) {
                src = (i == 0) ? SDL_Rect{0, 64, 16, 16} : ((i == mp.widthTiles - 1) ? SDL_Rect{32, 64, 16, 16} : SDL_Rect{16, 64, 16, 16});
                SDL_Rect dst{px + i * TILE_SIZE, py, TILE_SIZE, TILE_SIZE};
                SDL_RenderCopy(r, assets.tilesObsidian, &src, &dst);
                continue;
            } else if (level.biome == BiomeId::WORKSHOP) {
                src = (i == 0) ? SDL_Rect{64, 48, 16, 16} : ((i == mp.widthTiles - 1) ? SDL_Rect{96, 48, 16, 16} : SDL_Rect{80, 48, 16, 16});
            } else {
                src = (i == 0) ? SDL_Rect{48, 0, 16, 16} : ((i == mp.widthTiles - 1) ? SDL_Rect{80, 0, 16, 16} : SDL_Rect{64, 0, 16, 16});
            }
            SDL_Rect dst{px + i * TILE_SIZE, py, TILE_SIZE, TILE_SIZE};
            SDL_RenderCopy(r, assets.tilesBiomes, &src, &dst);
        }
    }
}

void Game::renderPickups(SDL_Renderer* r) {
    int ox = static_cast<int>(camX);
    int oy = static_cast<int>(camY);
    for (const auto& pk : level.pickups) {
        if (pk.collected) continue;
        int x = static_cast<int>(pk.x) - ox;
        int y = static_cast<int>(pk.y) - oy;
        if (x < -24 || x > VIRTUAL_W + 24 || y < -24 || y > VIRTUAL_H + 24) continue;

        SDL_Texture* tex = assets.holidaySheet;
        SDL_Rect src{64, 0, 16, 16};
        if (pk.kind == PickupKind::PRESENT) {
            src = {64 + (pk.colorVariant % 7) * 16, 0, 16, 16};
        } else if (pk.kind == PickupKind::COCOA) {
            tex = assets.extraHoliday;
            src = {0, 16, 16, 16};
        } else if (pk.kind == PickupKind::STAR) {
            tex = assets.extraHoliday;
            src = {16, 0, 16, 16};
        } else if (pk.kind == PickupKind::WREATH_CHECKPOINT) {
            tex = assets.extraHoliday;
            src = {0, 32, 16, 16};
        } else if (pk.kind == PickupKind::MAGNET_BELL) {
            tex = assets.powerupsExtra;
            src = {0, 0, 16, 16};
        } else if (pk.kind == PickupKind::TRIPLE_SHOT) {
            tex = assets.powerupsExtra;
            src = {16, 0, 16, 16};
        }
        SDL_Rect dst{x, y, 16, 16};
        SDL_RenderCopy(r, tex, &src, &dst);
    }
}

void Game::renderEnemies(SDL_Renderer* r) {
    int ox = static_cast<int>(camX);
    int oy = static_cast<int>(camY);
    for (const auto& e : level.enemies) {
        if (!e.alive) continue;
        int x = static_cast<int>(e.x) - ox;
        int y = static_cast<int>(e.y) - oy;
        if (x < -64 || x > VIRTUAL_W + 64) continue;

        if (e.hurtFlash > 0.0f && static_cast<int>(e.hurtFlash * 30.0f) % 2 == 0) {
            SDL_SetTextureColorMod(assets.enemySnowflake, 255, 120, 120);
            SDL_SetTextureColorMod(assets.enemySnowman, 255, 120, 120);
            SDL_SetTextureColorMod(assets.enemyPenguin, 255, 120, 120);
            SDL_SetTextureColorMod(assets.enemiesExtra, 255, 120, 120);
            SDL_SetTextureColorMod(assets.toysHazards, 255, 120, 120);
            SDL_SetTextureColorMod(assets.enemiesMore, 255, 120, 120);
            SDL_SetTextureColorMod(assets.enemiesNightmare, 255, 120, 120);
            SDL_SetTextureColorMod(assets.enemiesObsidian, 255, 120, 120);
            SDL_SetTextureColorMod(assets.bossOverlord, 255, 120, 120);
            SDL_SetTextureColorMod(assets.trapsMore, 255, 120, 120);
        }

        if (e.kind == EnemyKind::SPIN_SAW) {
            int f = (e.timer > 0.0f) ? 0 : (static_cast<int>(globalTimer * 20.0f) % 4);
            if (e.timer > 0.0f) SDL_SetTextureAlphaMod(assets.trapsMore, 115);
            SDL_Rect src{f * 16, 0, 16, 16};
            SDL_Rect dst{x, y, 16, 16};
            SDL_RenderCopy(r, assets.trapsMore, &src, &dst);
        } else if (e.kind == EnemyKind::FLAME_JET) {
            int f = getFlameJetFrame(e);
            if (e.timer > 0.0f) SDL_SetTextureAlphaMod(assets.trapsMore, 115);
            SDL_Rect src{f * 16, 32, 16, 32};
            SDL_Rect dst{x, y - 16, 16, 32};
            SDL_RenderCopy(r, assets.trapsMore, &src, &dst);
        } else if (e.kind == EnemyKind::EMBER_WHEEL) {
            int f = static_cast<int>(e.animTime * 11.0f) % 4;
            SDL_Rect src{f * 32, 128, 32, 32};
            SDL_Rect dst{x - 4, y - 8, 24, 24};
            SDL_RendererFlip flip = (e.facing < 0) ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE;
            SDL_RenderCopyEx(r, assets.enemiesNightmare, &src, &dst, 0.0, nullptr, flip);
        } else if (e.kind == EnemyKind::AMBUSH_IMP) {
            int f = (e.state == 0) ? 0 : (1 + (static_cast<int>(e.animTime * 8.0f) % 5));
            SDL_Rect src{f * 16, 16, 16, 16};
            SDL_Rect dst{x, y, 16, 16};
            SDL_RendererFlip flip = (e.facing > 0) ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE;
            SDL_RenderCopyEx(r, assets.enemiesMore, &src, &dst, 0.0, nullptr, flip);
        } else if (e.kind == EnemyKind::ELF_GUNNER) {
            int f = (e.state == 1) ? (6 + (static_cast<int>(e.animTime * 10.0f) % 2)) : (static_cast<int>(e.animTime * 10.0f) % 6);
            SDL_Rect src{f * 16, 32, 16, 16};
            SDL_Rect dst{x, y, 16, 16};
            SDL_RendererFlip flip = (e.facing > 0) ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE;
            SDL_RenderCopyEx(r, assets.enemiesMore, &src, &dst, 0.0, nullptr, flip);
        } else if (e.kind == EnemyKind::FROST_WRAITH) {
            int f = static_cast<int>(e.animTime * 8.0f) % 4;
            SDL_SetTextureAlphaMod(assets.enemiesMore, 215);
            SDL_Rect src{f * 16, 48, 16, 16};
            SDL_Rect dst{x, y, 16, 16};
            SDL_RendererFlip flip = (e.facing > 0) ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE;
            SDL_RenderCopyEx(r, assets.enemiesMore, &src, &dst, 0.0, nullptr, flip);
        } else if (e.kind == EnemyKind::FROST_ZOMBIE) {
            int f = (e.hurtFlash > 0.0f) ? 3 : ((e.state == 1) ? 2 : (static_cast<int>(e.animTime * 5.0f) % 2));
            SDL_Rect src{f * 32, 0, 32, 32};
            SDL_Rect dst{x - 4, y - 8, 24, 24};
            SDL_RendererFlip flip = (e.facing < 0) ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE;
            SDL_RenderCopyEx(r, assets.enemiesNightmare, &src, &dst, 0.0, nullptr, flip);
        } else if (e.kind == EnemyKind::NAUGHTY_KID) {
            int f = (e.hurtFlash > 0.0f) ? 3 : ((e.state == 1) ? ((e.timer > 0.12f) ? 1 : 2) : (static_cast<int>(e.animTime * 5.0f) % 2));
            SDL_Rect src{f * 32, 64, 32, 32};
            SDL_Rect dst{x - 4, y - 8, 24, 24};
            SDL_RendererFlip flip = (e.facing < 0) ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE;
            SDL_RenderCopyEx(r, assets.enemiesNightmare, &src, &dst, 0.0, nullptr, flip);
        } else if (e.kind == EnemyKind::CRAZY_DOLL) {
            int f = (e.hurtFlash > 0.0f) ? 3 : ((e.state == 1) ? 2 : (static_cast<int>(e.animTime * 6.0f) % 2));
            SDL_Rect src{f * 32, 32, 32, 32};
            SDL_Rect dst{x - 4, y - 8, 24, 24};
            SDL_RendererFlip flip = (e.facing < 0) ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE;
            SDL_RenderCopyEx(r, assets.enemiesNightmare, &src, &dst, 0.0, nullptr, flip);
        } else if (e.kind == EnemyKind::SPOOKY_GHOST) {
            int f = (e.state == 1) ? 3 : (static_cast<int>(e.animTime * 5.0f) % 3);
            SDL_SetTextureAlphaMod(assets.enemiesNightmare, (e.state == 1) ? 160 : 225);
            SDL_Rect src{f * 32, 96, 32, 32};
            SDL_Rect dst{x - 4, y - 8, 24, 24};
            SDL_RendererFlip flip = (e.facing < 0) ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE;
            SDL_RenderCopyEx(r, assets.enemiesNightmare, &src, &dst, 0.0, nullptr, flip);
        } else if (e.kind == EnemyKind::ELF_COMMANDO) {
            int f = (e.hurtFlash > 0.0f) ? 3 : ((e.state == 1) ? 2 : (static_cast<int>(e.animTime * 7.0f) % 2));
            SDL_Rect src{f * 32, 0, 32, 32};
            SDL_Rect dst{x - 4, y - 8, 24, 24};
            SDL_RendererFlip flip = (e.facing < 0) ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE;
            SDL_RenderCopyEx(r, assets.enemiesObsidian, &src, &dst, 0.0, nullptr, flip);
        } else if (e.kind == EnemyKind::ICE_MAGE) {
            int f = (e.hurtFlash > 0.0f) ? 2 : ((e.state == 1) ? 1 : 0);
            SDL_Rect src{f * 32, 32, 32, 32};
            SDL_Rect dst{x - 4, y - 8, 24, 24};
            SDL_RendererFlip flip = (e.facing < 0) ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE;
            SDL_RenderCopyEx(r, assets.enemiesObsidian, &src, &dst, 0.0, nullptr, flip);
        } else if (e.kind == EnemyKind::SNOW_GOBLIN) {
            int f = (e.hurtFlash > 0.0f) ? 2 : ((e.state == 1) ? 1 : 0);
            SDL_Rect src{f * 32, 64, 32, 32};
            SDL_Rect dst{x - 4, y - 8, 24, 24};
            SDL_RendererFlip flip = (e.facing < 0) ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE;
            SDL_RenderCopyEx(r, assets.enemiesObsidian, &src, &dst, 0.0, nullptr, flip);
        } else if (e.kind == EnemyKind::CLOWN_BOX) {
            int f = (e.hurtFlash > 0.0f) ? 3 : ((e.state == 2) ? 2 : ((e.state == 1) ? 1 : 0));
            SDL_Rect src{f * 32, 96, 32, 32};
            SDL_Rect dst{x - 4, y - 8, 24, 24};
            SDL_RendererFlip flip = (e.facing < 0) ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE;
            SDL_RenderCopyEx(r, assets.enemiesObsidian, &src, &dst, 0.0, nullptr, flip);
        } else if (e.kind == EnemyKind::BOSS_OVERLORD) {
            int f = 0;
            if (e.hurtFlash > 0.0f) f = 4;
            else if (e.state == 2) f = 3;
            else if (e.state == 1) f = (e.timer < 0.58f) ? 3 : 2;
            else if (e.shootTimer > 0.72f) f = 1;
            SDL_Rect src{f * 64, 0, 64, 64};
            SDL_Rect dst{x - 10, y - 6, 56, 56};
            SDL_RendererFlip flip = (e.facing < 0) ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE;
            SDL_RenderCopyEx(r, assets.bossOverlord, &src, &dst, 0.0, nullptr, flip);
            int sfBase = static_cast<int>(e.animTime * 10.0f) % 5;
            for (int orb = 0; orb < 4; ++orb) {
                float ang = e.animTime * 3.8f + orb * 1.5708f;
                int oxp = x + 11 + static_cast<int>(std::cos(ang) * 28.0f);
                int oyp = y + 14 + static_cast<int>(std::sin(ang) * 28.0f);
                SDL_Rect oSrc{((sfBase + orb) % 5) * 32, 64, 32, 32};
                SDL_Rect oDst{oxp, oyp, 14, 14};
                SDL_RenderCopy(r, assets.bossOverlord, &oSrc, &oDst);
            }
        } else if (e.kind == EnemyKind::ICICLE_DROP) {
            if (e.state != 3) {
                int sx = (e.state == 1) ? ((static_cast<int>(globalTimer * 40.0f) % 2) * 2 - 1) : 0;
                SDL_Texture* icTex = (level.biome == BiomeId::OBSIDIAN) ? assets.tilesObsidian : assets.tilesBiomes;
                SDL_Rect src = (level.biome == BiomeId::OBSIDIAN) ? SDL_Rect{160, 32, 16, 16} : SDL_Rect{144, 48, 16, 16};
                SDL_Rect dst{x + sx, y, 16, 16};
                SDL_RenderCopy(r, icTex, &src, &dst);
            }
        } else if (e.kind == EnemyKind::JACK_TOY) {
            int f = (e.state == 0) ? ((e.timer < 0.18f) ? 1 : 0) : (2 + (static_cast<int>(e.animTime * 10.0f) % 2));
            SDL_Rect src{f * 16, 0, 16, 16};
            SDL_Rect dst{x, y, 16, 16};
            SDL_RendererFlip flip = (e.facing > 0) ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE;
            SDL_RenderCopyEx(r, assets.toysHazards, &src, &dst, 0.0, nullptr, flip);
        } else if (e.kind == EnemyKind::BOMB_PRESENT) {
            int f = (e.state == 1) ? (2 + (static_cast<int>(globalTimer * 16.0f) % 2)) : (static_cast<int>(e.animTime * 6.0f) % 2);
            int jitter = (e.state == 1) ? ((static_cast<int>(globalTimer * 44.0f) % 2) * 2 - 1) : 0;
            SDL_Rect src{f * 16, 16, 16, 16};
            SDL_Rect dst{x + jitter, y, 16, 16};
            SDL_RenderCopy(r, assets.toysHazards, &src, &dst);
        } else if (e.kind == EnemyKind::FROST_HOPPER) {
            int f = (e.state == 1) ? (3 + (static_cast<int>(e.animTime * 8.0f) % 3)) : (static_cast<int>(e.animTime * 6.0f) % 3);
            SDL_Rect src{f * 16, 0, 16, 16};
            SDL_Rect dst{x, y, 16, 16};
            SDL_RendererFlip flip = (e.facing > 0) ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE;
            SDL_RenderCopyEx(r, assets.enemiesExtra, &src, &dst, 0.0, nullptr, flip);
        } else if (e.kind == EnemyKind::NIGHT_BIRD) {
            int f = static_cast<int>(e.animTime * 11.0f) % 7;
            SDL_Rect src{f * 16, 16, 16, 16};
            SDL_Rect dst{x, y, 18, 18};
            SDL_RendererFlip flip = (e.facing > 0) ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE;
            SDL_RenderCopyEx(r, assets.enemiesExtra, &src, &dst, 0.0, nullptr, flip);
        } else if (e.kind == EnemyKind::TOY_BOT_RED || e.kind == EnemyKind::TOY_BOT_BLUE) {
            int rowY = (e.kind == EnemyKind::TOY_BOT_RED) ? 32 : 48;
            int f = static_cast<int>(e.animTime * 10.0f) % 6;
            SDL_Rect src{f * 16, rowY, 16, 16};
            SDL_Rect dst{x, y, 16, 16};
            SDL_RendererFlip flip = (e.facing > 0) ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE;
            SDL_RenderCopyEx(r, assets.enemiesExtra, &src, &dst, 0.0, nullptr, flip);
        } else if (e.kind == EnemyKind::PENGUIN_WALK || e.kind == EnemyKind::PENGUIN_SLIDE) {
            SDL_Rect src;
            if (e.kind == EnemyKind::PENGUIN_SLIDE && e.state == 1) {
                int f = static_cast<int>(e.animTime * 10.0f) % 3;
                src = {f * 32, 192, 32, 32};
            } else {
                int f = static_cast<int>(e.animTime * 9.0f) % 8;
                src = {f * 32, 0, 32, 32};
            }
            SDL_Rect dst{x - 8, y - 16, 32, 32};
            SDL_RendererFlip flip = (e.facing < 0) ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE;
            SDL_RenderCopyEx(r, assets.enemyPenguin, &src, &dst, 0.0, nullptr, flip);
        } else if (e.kind == EnemyKind::SNOWMAN_THROW) {
            int f = (e.state == 1) ? (4 + (static_cast<int>(e.animTime * 6.0f) % 2)) : (static_cast<int>(e.animTime * 6.0f) % 4);
            SDL_Rect src{f * 16, 0, 16, 16};
            SDL_Rect dst{x, y, 16, 16};
            SDL_RendererFlip flip = (e.facing < 0) ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE;
            SDL_RenderCopyEx(r, assets.enemySnowman, &src, &dst, 0.0, nullptr, flip);
        } else if (e.kind == EnemyKind::SNOWFLAKE_FLY) {
            int f = static_cast<int>(e.animTime * 8.0f) % 3;
            SDL_Rect src{f * 32, 64, 32, 32};
            SDL_Rect dst{x, y, 24, 24};
            SDL_RenderCopy(r, assets.enemySnowflake, &src, &dst);
        } else if (e.kind == EnemyKind::BOSS_BLIZZARD) {
            int f = static_cast<int>(e.animTime * 8.0f) % 3;
            SDL_Rect src{f * 32, 64, 32, 32};
            SDL_Rect dst{x, y, 36, 36};
            SDL_RenderCopy(r, assets.enemySnowflake, &src, &dst);
            for (int orb = 0; orb < 4; ++orb) {
                float ang = e.animTime * 3.2f + orb * 1.5708f;
                int oxp = x + 10 + static_cast<int>(std::cos(ang) * 24.0f);
                int oyp = y + 10 + static_cast<int>(std::sin(ang) * 24.0f);
                SDL_Rect oSrc{0, 0, 32, 32};
                SDL_Rect oDst{oxp, oyp, 14, 14};
                SDL_RenderCopy(r, assets.enemySnowflake, &oSrc, &oDst);
            }
        } else if (e.kind == EnemyKind::BOSS_MECH) {
            int f = static_cast<int>(e.animTime * 9.0f) % 6;
            SDL_Rect src{f * 16, 32, 16, 16};
            SDL_Rect dst{x, y, 32, 32};
            SDL_RendererFlip flip = (e.facing > 0) ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE;
            SDL_RenderCopyEx(r, assets.enemiesExtra, &src, &dst, 0.0, nullptr, flip);
            for (int orb = 0; orb < 2; ++orb) {
                float ang = e.animTime * 4.0f + orb * 3.14159f;
                int oxp = x + 10 + static_cast<int>(std::cos(ang) * 20.0f);
                int oyp = y + 10 + static_cast<int>(std::sin(ang) * 16.0f);
                SDL_Rect oSrc{0, 48, 16, 16};
                SDL_Rect oDst{oxp, oyp, 12, 12};
                SDL_RenderCopy(r, assets.enemiesExtra, &oSrc, &oDst);
            }
        } else if (e.kind == EnemyKind::BOSS_SKY_WYVERN) {
            int f = static_cast<int>(e.animTime * 12.0f) % 7;
            SDL_Rect src{f * 16, 16, 16, 16};
            SDL_Rect dst{x, y, 36, 36};
            if (e.hurtFlash <= 0.0f) SDL_SetTextureColorMod(assets.enemiesExtra, 175, 240, 255);
            SDL_RenderCopyEx(r, assets.enemiesExtra, &src, &dst, 0.0, nullptr, SDL_FLIP_NONE);
            for (int orb = 0; orb < 3; ++orb) {
                float ang = e.animTime * 3.8f + orb * 2.094f;
                int oxp = x + 12 + static_cast<int>(std::cos(ang) * 22.0f);
                int oyp = y + 12 + static_cast<int>(std::sin(ang) * 22.0f);
                SDL_Rect oSrc{0, 64, 32, 32};
                SDL_Rect oDst{oxp, oyp, 12, 12};
                SDL_RenderCopy(r, assets.enemySnowflake, &oSrc, &oDst);
            }
        }

        SDL_SetTextureColorMod(assets.enemySnowflake, 255, 255, 255);
        SDL_SetTextureColorMod(assets.enemySnowman, 255, 255, 255);
        SDL_SetTextureColorMod(assets.enemyPenguin, 255, 255, 255);
        SDL_SetTextureColorMod(assets.enemiesExtra, 255, 255, 255);
        SDL_SetTextureColorMod(assets.toysHazards, 255, 255, 255);
        SDL_SetTextureColorMod(assets.enemiesMore, 255, 255, 255);
        SDL_SetTextureColorMod(assets.enemiesNightmare, 255, 255, 255);
        SDL_SetTextureColorMod(assets.enemiesObsidian, 255, 255, 255);
        SDL_SetTextureColorMod(assets.bossOverlord, 255, 255, 255);
        SDL_SetTextureColorMod(assets.trapsMore, 255, 255, 255);
        SDL_SetTextureAlphaMod(assets.enemiesMore, 255);
        SDL_SetTextureAlphaMod(assets.enemiesNightmare, 255);
        SDL_SetTextureAlphaMod(assets.trapsMore, 255);
    }
}

void Game::renderPlayer(SDL_Renderer* r) {
    if (!player.alive) return;
    if (player.invulnTimer > 0.0f && static_cast<int>(player.invulnTimer * 20.0f) % 2 == 0) {
        return;
    }

    int ox = static_cast<int>(camX);
    int oy = static_cast<int>(camY);
    int px = static_cast<int>(player.x) - ox;
    int py = static_cast<int>(player.y) - oy;

    Uint8 mr = 255, mg = 255, mb = 255;
    if (player.starTimer > 0.0f) {
        int colMod = static_cast<int>(globalTimer * 18.0f) % 3;
        if (colMod == 0) { mr = 255; mg = 240; mb = 120; }
        else if (colMod == 1) { mr = 140; mg = 245; mb = 255; }
        else { mr = 255; mg = 160; mb = 220; }
    } else if (saveData.selectedSkin == 1) {
        mr = 255; mg = 228; mb = 115;
    } else if (saveData.selectedSkin == 2) {
        mr = 145; mg = 235; mb = 255;
    }

    if (level.mode == LevelMode::SLEIGH || level.mode == LevelMode::ENDLESS_SLEIGH) {
        SDL_SetTextureColorMod(assets.holidaySheet, mr, mg, mb);
        int f = static_cast<int>(player.animTimer * 12.0f) % 8;
        int row = f / 4;
        int col = f % 4;
        SDL_Rect src{64 + col * 48, 28 + row * 32, 48, 20};
        SDL_Rect dst{px, py, 48, 20};
        SDL_RenderCopy(r, assets.holidaySheet, &src, &dst);
        SDL_SetTextureColorMod(assets.holidaySheet, 255, 255, 255);
    } else {
        SDL_SetTextureColorMod(assets.santaCute, mr, mg, mb);
        SDL_Rect src{0, 0, 28, 28};
        if (player.dashTimer > 0.0f) {
            int f = static_cast<int>(player.animTimer * 14.0f) % 2;
            src = {(4 + f) * 28, 0, 28, 28};
        } else if (!player.onGround) {
            int f = (player.vy < 0.0f) ? (static_cast<int>(player.animTimer * 8.0f) % 2) : (2 + (static_cast<int>(player.animTimer * 8.0f) % 2));
            src = {f * 28, 56, 28, 28};
        } else if (std::fabs(player.vx) > 8.0f) {
            int f = static_cast<int>(player.animTimer * 14.0f) % 6;
            src = {f * 28, 28, 28, 28};
        } else {
            int f = static_cast<int>(player.animTimer * 6.0f) % 4;
            src = {f * 28, 0, 28, 28};
        }
        SDL_Rect dst{px - 6, py - 12, 28, 28};
        SDL_RendererFlip flip = (player.facing < 0) ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE;
        SDL_RenderCopyEx(r, assets.santaCute, &src, &dst, 0.0, nullptr, flip);
        SDL_SetTextureColorMod(assets.santaCute, 255, 255, 255);
    }

    if (player.shieldHits > 0) {
        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
        Uint8 pulse = static_cast<Uint8>(155 + 70 * std::sin(globalTimer * 7.0f));
        SDL_SetRenderDrawColor(r, 120, 240, 255, pulse);
        SDL_Rect shRect{px - 3, py - 3, (level.mode == LevelMode::SLEIGH || level.mode == LevelMode::ENDLESS_SLEIGH) ? 54 : 22, 22};
        SDL_RenderDrawRect(r, &shRect);
    }
}

void Game::renderProjectiles(SDL_Renderer* r) {
    int ox = static_cast<int>(camX);
    int oy = static_cast<int>(camY);
    for (const auto& pr : projectiles) {
        if (!pr.active) continue;
        int x = static_cast<int>(pr.x) - ox;
        int y = static_cast<int>(pr.y) - oy;
        if (pr.kind == 2) {
            SDL_Rect src{80, 0, 16, 16};
            SDL_Rect dst{x, y, 12, 12};
            SDL_RenderCopy(r, assets.holidaySheet, &src, &dst);
        } else if (pr.kind == 5) {
            int f = static_cast<int>(globalTimer * 14.0f) % 5;
            SDL_Rect src{(5 + f) * 32, 64, 32, 32};
            SDL_Rect dst{x - 6, y - 6, 24, 24};
            double deg = std::atan2(static_cast<double>(pr.vy), static_cast<double>(pr.vx)) * 57.29578;
            SDL_RenderCopyEx(r, assets.bossOverlord, &src, &dst, deg, nullptr, SDL_FLIP_NONE);
        } else if (pr.kind == 6) {
            int f = static_cast<int>(globalTimer * 12.0f) % 5;
            SDL_Rect src{f * 32, 64, 32, 32};
            SDL_Rect dst{x - 4, y - 4, 20, 20};
            SDL_RenderCopy(r, assets.bossOverlord, &src, &dst);
        } else if (pr.kind == 7) {
            int f = static_cast<int>(globalTimer * 14.0f) % 5;
            SDL_Rect src{f * 32, 96, 32, 32};
            SDL_Rect dst{x - 4, y - 2, 24, 26};
            SDL_RenderCopy(r, assets.bossOverlord, &src, &dst);
        } else if (pr.kind == 8) {
            float elapsed = clampf(1.25f - pr.life, 0.0f, 1.249f);
            int f = (elapsed < 0.38f) ? 0 : ((elapsed < 0.50f) ? 1 : ((elapsed < 0.72f) ? 2 : ((elapsed < 0.98f) ? 3 : 4)));
            SDL_Rect src{(5 + f) * 32, 96, 32, 32};
            SDL_Rect dst{x - 4, y - 8, 24, 24};
            SDL_RenderCopy(r, assets.bossOverlord, &src, &dst);
        } else {
            int f = static_cast<int>(globalTimer * 14.0f) % 4;
            SDL_Rect src{f * 16, 0, 16, 16};
            SDL_Rect dst{x, y, pr.kind == 9 ? 14 : 12, pr.kind == 9 ? 14 : 12};
            if (pr.kind == 9) SDL_SetTextureColorMod(assets.snowballTex, 255, 240, 85);
            else if (pr.kind == 3) SDL_SetTextureColorMod(assets.snowballTex, 210, 125, 255);
            else if (pr.kind == 4) SDL_SetTextureColorMod(assets.snowballTex, 255, 115, 55);
            else if (!pr.fromPlayer) SDL_SetTextureColorMod(assets.snowballTex, 130, 215, 255);
            SDL_RenderCopy(r, assets.snowballTex, &src, &dst);
            SDL_SetTextureColorMod(assets.snowballTex, 255, 255, 255);
        }
    }
}

void Game::renderParticles(SDL_Renderer* r) {
    int ox = static_cast<int>(camX);
    int oy = static_cast<int>(camY);
    for (const auto& p : particles) {
        int x = static_cast<int>(p.x) - ox;
        int y = static_cast<int>(p.y) - oy;
        float t = clampf(1.0f - (p.life / p.maxLife), 0.0f, 0.99f);
        if (p.kind == 1) {
            int f = static_cast<int>(t * 5.0f);
            SDL_Rect src{32 + f * 16, 96, 16, 16};
            SDL_Rect dst{x - 8, y - 8, 16, 16};
            SDL_RenderCopy(r, assets.holidaySheet, &src, &dst);
        } else if (p.kind == 2) {
            int f = static_cast<int>(t * 5.0f);
            SDL_Rect src{f * 16, 80, 16, 16};
            SDL_Rect dst{x - 8, y - 8, 16, 16};
            SDL_RenderCopy(r, assets.holidaySheet, &src, &dst);
        } else {
            SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
            uint8_t a = static_cast<uint8_t>((p.life / p.maxLife) * 255.0f);
            SDL_SetRenderDrawColor(r, p.color.r, p.color.g, p.color.b, a);
            SDL_Rect dst{x, y, p.size, p.size};
            SDL_RenderFillRect(r, &dst);
        }
    }

    for (const auto& ft : floatingTexts) {
        int x = static_cast<int>(ft.x) - ox;
        int y = static_cast<int>(ft.y) - oy;
        assets.drawText(r, 0, ft.text, x, y, ft.color, false, true);
    }
}

void Game::drawPanel(SDL_Renderer* r, int x, int y, int w, int h, SDL_Color fill, SDL_Color border) {
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(r, fill.r, fill.g, fill.b, fill.a);
    SDL_Rect bg{x, y, w, h};
    SDL_RenderFillRect(r, &bg);
    SDL_SetRenderDrawColor(r, border.r, border.g, border.b, border.a);
    SDL_RenderDrawRect(r, &bg);
    SDL_Rect inner{x + 2, y + 2, w - 4, h - 4};
    SDL_RenderDrawRect(r, &inner);
}

void Game::renderHUD(SDL_Renderer* r) {
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(r, 12, 16, 36, 175);
    SDL_Rect bar{0, 0, VIRTUAL_W, 24};
    SDL_RenderFillRect(r, &bar);

    SDL_Rect lifeSrc{120, 56, 40, 40};
    SDL_Rect lifeDst{4, 3, 16, 16};
    SDL_RenderCopy(r, assets.santaCute, &lifeSrc, &lifeDst);
    std::string lifeStr = infiniteLives ? "INF" : ("x" + std::to_string(player.lives));
    SDL_Color lifeCol = infiniteLives ? SDL_Color{120, 245, 255, 255} : SDL_Color{255, 235, 110, 255};
    assets.drawText(r, 0, lifeStr, 21, 7, lifeCol, false, true);

    for (int i = 0; i < player.maxHp; ++i) {
        SDL_Rect src{0, 16, 16, 16};
        SDL_Rect dst{42 + i * 12, 5, 12, 12};
        if (i >= player.hp) SDL_SetTextureAlphaMod(assets.extraHoliday, 65);
        SDL_RenderCopy(r, assets.extraHoliday, &src, &dst);
        SDL_SetTextureAlphaMod(assets.extraHoliday, 255);
    }

    SDL_Rect prSrc{64, 0, 16, 16};
    SDL_Rect prDst{96, 4, 14, 14};
    SDL_RenderCopy(r, assets.holidaySheet, &prSrc, &prDst);
    assets.drawText(r, 0, std::to_string(presentsCollected) + "/" + std::to_string(totalPresents), 112, 7, SDL_Color{255, 240, 150, 255}, false, true);

    if (totalChimneys > 0) {
        SDL_Rect chSrc{208, 0, 16, 16};
        SDL_Rect chDst{154, 4, 14, 14};
        SDL_RenderCopy(r, assets.holidaySheet, &chSrc, &chDst);
        assets.drawText(r, 0, std::to_string(chimneysLit) + "/" + std::to_string(totalChimneys), 170, 7, SDL_Color{255, 210, 130, 255}, false, true);
    }

    if (level.mode == LevelMode::ENDLESS_SLEIGH) {
        int distM = static_cast<int>(endlessDistPx / 12.0f);
        assets.drawText(r, 0, "DIST " + std::to_string(distM) + "m", 294, 7, SDL_Color{185, 235, 255, 255}, true, true);
        assets.drawText(r, 0, "BEST " + std::to_string(saveData.endlessBestDist) + "m", VIRTUAL_W / 2, VIRTUAL_H - 14, SDL_Color{165, 230, 255, 255}, true, true);
    } else {
        assets.drawText(r, 0, level.levelName, 294, 7, SDL_Color{185, 235, 255, 255}, true, true);
    }

    char scoreBuf[32];
    std::snprintf(scoreBuf, sizeof(scoreBuf), "SCORE %05d", score);
    assets.drawText(r, 0, scoreBuf, VIRTUAL_W - 96, 7, SDL_Color{255, 255, 255, 255}, false, true);

    int badgeY = 28;
    if (player.shieldHits > 0) {
        SDL_Rect shSrc{32, 0, 16, 16};
        SDL_Rect shDst{8, badgeY, 14, 14};
        SDL_RenderCopy(r, assets.powerupsExtra, &shSrc, &shDst);
        assets.drawText(r, 0, "SHIELD x" + std::to_string(player.shieldHits), 24, badgeY + 3, SDL_Color{135, 245, 255, 255}, false, true);
        badgeY += 16;
    }
    if (player.starTimer > 0.0f) {
        SDL_Rect stSrc{16, 0, 16, 16};
        SDL_Rect stDst{8, badgeY, 14, 14};
        SDL_RenderCopy(r, assets.extraHoliday, &stSrc, &stDst);
        assets.drawText(r, 0, "STAR OVERDRIVE " + std::to_string(static_cast<int>(std::ceil(player.starTimer))) + "s", 24, badgeY + 3, SDL_Color{255, 245, 95, 255}, false, true);
        badgeY += 16;
    }
    if (player.magnetTimer > 0.0f) {
        SDL_Rect mgSrc{0, 0, 16, 16};
        SDL_Rect mgDst{8, badgeY, 14, 14};
        SDL_RenderCopy(r, assets.powerupsExtra, &mgSrc, &mgDst);
        assets.drawText(r, 0, "MAGNET " + std::to_string(static_cast<int>(std::ceil(player.magnetTimer))) + "s", 24, badgeY + 3, SDL_Color{255, 160, 160, 255}, false, true);
        badgeY += 16;
    }
    if (player.tripleTimer > 0.0f) {
        SDL_Rect trSrc{16, 0, 16, 16};
        SDL_Rect trDst{8, badgeY, 14, 14};
        SDL_RenderCopy(r, assets.powerupsExtra, &trSrc, &trDst);
        assets.drawText(r, 0, "TRIPLE " + std::to_string(static_cast<int>(std::ceil(player.tripleTimer))) + "s", 24, badgeY + 3, SDL_Color{140, 235, 255, 255}, false, true);
    }

    if (comboCount >= 2 && comboTimer > 0.0f) {
        SDL_Color cCol = (static_cast<int>(globalTimer * 12.0f) % 2 == 0) ? SDL_Color{255, 235, 95, 255} : SDL_Color{255, 165, 210, 255};
        assets.drawText(r, 0, "COMBO x" + std::to_string(comboCount) + "!", VIRTUAL_W - 96, 28, cCol, false, true);
    } else if (std::fabs(windStrength) > 16.0f) {
        const char* gustTxt = (windStrength > 0.0f) ? ">> WIND GUST >>" : "<< WIND GUST <<";
        assets.drawText(r, 0, gustTxt, VIRTUAL_W - 108, 28, SDL_Color{150, 225, 255, 255}, false, true);
    }

    if (player.cocoaReserve > 0) {
        assets.drawText(r, 0, "TRIANGLE: HEAL (" + std::to_string(player.cocoaReserve) + ")", 8, VIRTUAL_H - 14, SDL_Color{255, 190, 200, 255}, false, true);
    }

    SDL_Rect bellSrc{32, 0, 16, 16};
    SDL_Rect bellDst{VIRTUAL_W - 116, VIRTUAL_H - 19, 14, 14};
    SDL_RenderCopy(r, assets.powerupsExtra, &bellSrc, &bellDst);
    if (player.bellCharge >= 100) {
        SDL_Color nCol = (static_cast<int>(globalTimer * 10.0f) % 2 == 0) ? SDL_Color{255, 240, 90, 255} : SDL_Color{255, 190, 80, 255};
        assets.drawText(r, 0, "L/R/TAP: NOVA!", VIRTUAL_W - 98, VIRTUAL_H - 15, nCol, false, true);
    } else {
        SDL_Rect gBg{VIRTUAL_W - 98, VIRTUAL_H - 14, 88, 6};
        SDL_SetRenderDrawColor(r, 20, 24, 48, 220);
        SDL_RenderFillRect(r, &gBg);
        SDL_SetRenderDrawColor(r, 200, 210, 240, 200);
        SDL_RenderDrawRect(r, &gBg);
        int fillW = (86 * player.bellCharge) / 100;
        SDL_SetRenderDrawColor(r, 255, 210, 65, 255);
        SDL_Rect gFill{VIRTUAL_W - 97, VIRTUAL_H - 13, fillW, 4};
        SDL_RenderFillRect(r, &gFill);
    }

    for (const auto& e : level.enemies) {
        if (isBossEnemy(e.kind) && e.alive) {
            const char* bossName = (e.kind == EnemyKind::BOSS_OVERLORD) ? "POLAR OVERLORD" :
                                   ((e.kind == EnemyKind::BOSS_MECH) ? ((level.id == 19) ? "CLOCKWORK KRAMPUS" : "FROSTBOT TITAN") :
                                   ((e.kind == EnemyKind::BOSS_SKY_WYVERN) ? "BLIZZARD WYVERN" :
                                   ((level.id == 27) ? "FROST EMPRESS" :
                                   ((level.id == 23) ? "ARCH BLIZZARD" : "EMPEROR BLIZZARD"))));
            assets.drawText(r, 0, bossName, VIRTUAL_W / 2, VIRTUAL_H - 22, SDL_Color{160, 235, 255, 255}, true, true);
            int bw = 160;
            int bx = (VIRTUAL_W - bw) / 2;
            int by = VIRTUAL_H - 11;
            SDL_SetRenderDrawColor(r, 20, 24, 48, 220);
            SDL_Rect bg{bx - 2, by - 2, bw + 4, 8};
            SDL_RenderFillRect(r, &bg);
            SDL_SetRenderDrawColor(r, 255, 255, 255, 220);
            SDL_RenderDrawRect(r, &bg);
            int fillW = (bw * e.hp) / std::max(1, e.maxHp);
            SDL_SetRenderDrawColor(r, 85, 205, 255, 255);
            SDL_Rect fill{bx, by, fillW, 4};
            SDL_RenderFillRect(r, &fill);
            break;
        }
    }
}

void Game::renderTitle(SDL_Renderer* r) {
    float bgScroll = globalTimer * 24.0f;
    drawTiledBg(r, assets.parallaxSky, 320, 180, bgScroll, 0.2f, 0, 480, 272);
    drawTiledBg(r, assets.parallaxCity, 320, 180, bgScroll, 0.6f, 0, 480, 272);
    drawTiledBg(r, assets.parallaxHouses, 320, 180, bgScroll, 1.0f, 0, 480, 272);
    renderSnow(r);

    for (int x = 0; x < VIRTUAL_W; x += 16) {
        SDL_Rect topSrc{176, 0, 16, 16};
        SDL_Rect midSrc{192, 0, 16, 16};
        SDL_Rect dst1{x, VIRTUAL_H - 32, 16, 16};
        SDL_Rect dst2{x, VIRTUAL_H - 16, 16, 16};
        SDL_RenderCopy(r, assets.holidaySheet, &topSrc, &dst1);
        SDL_RenderCopy(r, assets.holidaySheet, &midSrc, &dst2);
    }

    int sleighX = static_cast<int>(std::fmod(globalTimer * 72.0f, VIRTUAL_W + 96.0f)) - 64;
    int sleighY = 26 + static_cast<int>(std::sin(globalTimer * 2.5f) * 6.0f);
    int slF = static_cast<int>(globalTimer * 10.0f) % 8;
    SDL_Rect slSrc{64 + (slF % 4) * 48, 28 + (slF / 4) * 32, 48, 20};
    SDL_Rect slDst{sleighX, sleighY, 48, 20};
    SDL_RenderCopy(r, assets.holidaySheet, &slSrc, &slDst);

    int trF = static_cast<int>(globalTimer * 4.0f) % 4;
    SDL_Rect trSrc{112 + trF * 16, 96, 16, 16};
    SDL_Rect trDst1{36, VIRTUAL_H - 48, 16, 16};
    SDL_Rect trDst2{428, VIRTUAL_H - 48, 16, 16};
    SDL_RenderCopy(r, assets.holidaySheet, &trSrc, &trDst1);
    SDL_RenderCopy(r, assets.holidaySheet, &trSrc, &trDst2);

    int santaX = static_cast<int>(std::fmod(globalTimer * 56.0f, VIRTUAL_W + 40.0f)) - 28;
    int saF = static_cast<int>(globalTimer * 12.0f) % 6;
    SDL_Rect saSrc{saF * 28, 28, 28, 28};
    SDL_Rect saDst{santaX, VIRTUAL_H - 60, 28, 28};
    SDL_RenderCopy(r, assets.santaCute, &saSrc, &saDst);
    renderParticles(r);

    drawPanel(r, 64, 48, 352, 54, SDL_Color{148, 22, 36, 228}, SDL_Color{245, 205, 85, 255});
    assets.drawText(r, 2, "SANTA'S", VIRTUAL_W / 2, 56, SDL_Color{255, 232, 95, 255}, true, true);
    assets.drawText(r, 2, "STARLIGHT DASH", VIRTUAL_W / 2, 78, SDL_Color{255, 255, 255, 255}, true, true);

    drawPanel(r, 142, 108, 196, 130, SDL_Color{18, 26, 56, 225}, SDL_Color{235, 195, 80, 255});
    const char* items[] = {
        "PLAY ADVENTURE",
        "LEVEL SELECT",
        "ENDLESS SLEIGH",
        "ACHIEVEMENTS",
        "OPTIONS",
        "CREDITS",
        "QUIT GAME"
    };
    for (int i = 0; i < 7; ++i) {
        bool sel = (titleCursor == i);
        SDL_Color col = sel ? SDL_Color{255, 235, 95, 255} : SDL_Color{215, 225, 245, 255};
        int iy = 117 + i * 16;
        if (sel) {
            SDL_Rect gift{64 + (i % 7) * 16, 0, 16, 16};
            SDL_Rect gDst{152, iy - 3, 13, 13};
            SDL_RenderCopy(r, assets.holidaySheet, &gift, &gDst);
        }
        assets.drawText(r, 0, items[i], VIRTUAL_W / 2 + 4, iy, col, true, true);
    }

    bool hasRemoteUpdate = (onlineCheckState.load() == 2);
    std::string rTagCopy;
    if (updateMutex) SDL_LockMutex(updateMutex);
    rTagCopy = onlineRemoteTag;
    if (updateMutex) SDL_UnlockMutex(updateMutex);

    std::string verTag = hasRemoteUpdate
        ? ("UPDATE " + (rTagCopy.empty() ? std::string("NEW") : rTagCopy) + " AVAILABLE!")
        : std::string("v1.02");
    SDL_Color verCol = hasRemoteUpdate
        ? ((static_cast<int>(globalTimer * 8.0f) % 2 == 0) ? SDL_Color{130, 255, 165, 255} : SDL_Color{255, 235, 95, 255})
        : SDL_Color{170, 235, 255, 255};
    assets.drawText(r, 0, verTag, VIRTUAL_W - 8 - assets.measureTextWidth(0, verTag), 8, verCol, false, true);
    assets.drawText(r, 0, "X: JUMP/SELECT  []: SNOWBALL  O: DASH  L/R: NOVA", VIRTUAL_W / 2, VIRTUAL_H - 13, SDL_Color{230, 240, 255, 255}, true, true);
}

void Game::renderVersionNotice(SDL_Renderer* r) {
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(r, 8, 12, 28, 165);
    SDL_RenderFillRect(r, nullptr);

    drawPanel(r, 34, 28, 412, 216, SDL_Color{16, 24, 54, 244}, SDL_Color{255, 215, 85, 255});

    int oState = onlineCheckState.load();
    std::string rTag;
    if (updateMutex) SDL_LockMutex(updateMutex);
    rTag = onlineRemoteTag;
    if (updateMutex) SDL_UnlockMutex(updateMutex);

    if (oState == 2) {
        std::string headTag = rTag.empty() ? "NEW" : rTag;
        if (headTag[0] != 'v' && headTag[0] != 'V') headTag = "v" + headTag;
        assets.drawText(r, 1, "UPDATE " + headTag + " AVAILABLE!", VIRTUAL_W / 2, 40, SDL_Color{130, 255, 165, 255}, true, true);
        assets.drawText(r, 0, "NEW RELEASE FOUND ON GITHUB (CURRENT: v1.02)", VIRTUAL_W / 2, 60, SDL_Color{160, 235, 255, 255}, true, true);
        assets.drawText(r, 0, "DOWNLOAD THE LATEST .VPK FROM GITHUB:", 48, 82, SDL_Color{240, 246, 255, 255}, false, true);
        assets.drawText(r, 0, "github.com/theheroGAC/Santa-s-Starlight-Dash", 48, 98, SDL_Color{255, 235, 105, 255}, false, true);
        assets.drawText(r, 0, "- SECTION: RELEASES / LATEST", 48, 120, SDL_Color{225, 238, 255, 255}, false, true);
        assets.drawText(r, 0, "- INSTALL WITH VITASHELL OVER CURRENT APP", 48, 138, SDL_Color{225, 238, 255, 255}, false, true);
        assets.drawText(r, 0, "- ALL SAVES & UNLOCKS ARE KEPT SAFE!", 48, 156, SDL_Color{225, 238, 255, 255}, false, true);
        assets.drawText(r, 0, "GITHUB STATUS: NEW VERSION READY!", VIRTUAL_W / 2, 188, SDL_Color{130, 255, 165, 255}, true, true);
    } else {
        std::string heading = (upgradedFromVersion >= 100) ? "NEW VERSION INSTALLED!" : "NEW VERSION v1.02!";
        std::string subheading;
        if (upgradedFromVersion >= 100) {
            int minor = upgradedFromVersion % 100;
            char buf[64];
            std::snprintf(buf, sizeof(buf), "UPDATED v1.%02d -> v1.02 (SAVE MIGRATED)", minor);
            subheading = buf;
        } else {
            subheading = "SANTA'S STARLIGHT DASH - WHAT'S NEW";
        }

        assets.drawText(r, 1, heading, VIRTUAL_W / 2, 40, SDL_Color{255, 235, 95, 255}, true, true);
        assets.drawText(r, 0, subheading, VIRTUAL_W / 2, 60, SDL_Color{140, 245, 255, 255}, true, true);

        const char* notes[] = {
            "- WORLD 8: OBSIDIAN BASTION (32 STAGES TOTAL)",
            "- 4 NEW ENEMIES: COMMANDO, MAGE, GOBLIN, CLOWN",
            "- EVERY STAGE & ALL 7 BOSSES HAVE UNIQUE LOGIC",
            "- FINAL BOSS ARENAS SPAWN INVINCIBILITY STARS",
            "- WRAPPED DIALOG TEXT & ATTACHED STALACTITES",
            "- AUTO GITHUB RELEASE UPDATE CHECK VIA WI-FI"
        };
        for (int i = 0; i < 6; ++i) {
            assets.drawText(r, 0, notes[i], 48, 79 + i * 17, SDL_Color{238, 244, 255, 255}, false, true);
        }

        std::string netLine = "GITHUB CHECK: CHECKING...";
        SDL_Color netCol = SDL_Color{255, 235, 130, 255};
        if (oState == 1) {
            netLine = "GITHUB STATUS: UP TO DATE (REPO: " + (rTag.empty() ? std::string("OK") : rTag) + ")";
            netCol = SDL_Color{135, 255, 170, 255};
        } else if (oState == 3) {
            netLine = "GITHUB STATUS: OFFLINE (TRIANGLE: RETRY)";
            netCol = SDL_Color{255, 185, 135, 255};
        }
        assets.drawText(r, 0, netLine, VIRTUAL_W / 2, 192, netCol, true, true);
    }

    SDL_Color pCol = (static_cast<int>(globalTimer * 6.0f) % 2 == 0) ? SDL_Color{255, 235, 110, 255} : SDL_Color{180, 245, 255, 255};
    assets.drawText(r, 0, "PRESS X, O OR START TO CONTINUE", VIRTUAL_W / 2, 222, pCol, true, true);
}

void Game::renderLevelSelect(SDL_Renderer* r) {
    drawTiledBg(r, assets.parallaxSky, 320, 180, globalTimer * 10.0f, 1.0f, 0, 480, 272);
    renderSnow(r);

    int page = levelSelectCursor / 8;
    const char* pageTitles[4] = {"SELECT STAGE (1/4)", "SELECT STAGE (2/4)", "SELECT STAGE (3/4)", "SELECT STAGE (4/4)"};
    assets.drawText(r, 2, pageTitles[page], VIRTUAL_W / 2, 10, SDL_Color{255, 230, 95, 255}, true, true);

    drawPanel(r, 16, 34, 448, 206, SDL_Color{18, 24, 52, 230}, SDL_Color{235, 195, 80, 255});

    const char* colLeftTitle[4] = {"WORLD 1: ROOFTOPS", "WORLD 3: ICE PALACE", "WORLD 5: STARLIGHT MINES", "WORLD 7: WONDERLAND"};
    const char* colRightTitle[4] = {"WORLD 2: ALPINE VILLAGE", "WORLD 4: WORKSHOP", "WORLD 6: POLAR CITADEL", "WORLD 8: OBSIDIAN BASTION"};
    assets.drawText(r, 0, colLeftTitle[page], 131, 40, SDL_Color{165, 230, 255, 255}, true, true);
    assets.drawText(r, 0, colRightTitle[page], 349, 40, SDL_Color{165, 230, 255, 255}, true, true);

    static const char* names[NUM_LEVELS] = {
        "1-1 Frosty Rooftops",
        "1-2 Chimney Blitz",
        "1-3 Sleigh Run",
        "2-1 Snowy Pine Trail",
        "2-2 Light Festival",
        "2-3 Glacier Run",
        "2-4 Alpine Sleigh",
        "2-5 Frostbot Titan",
        "3-1 Aurora Caverns",
        "3-2 Starlight Spire",
        "3-3 Crystal Sleigh",
        "3-4 Blizzard Wyvern",
        "4-1 Toy Workshop",
        "4-2 Factory Sleigh",
        "4-3 Blizzard Sleigh",
        "4-4 Frost Showdown",
        "5-1 Starlit Mines",
        "5-2 Clockwork Gauntlet",
        "5-3 Meteor Sleigh",
        "5-4 Clockwork Krampus",
        "6-1 Frozen Ruins",
        "6-2 Skyward Spire II",
        "6-3 Warp Storm Sleigh",
        "6-4 Citadel Showdown",
        "7-1 Frosted Cottages",
        "7-2 Crystal & Clockwork",
        "7-3 Aurora Express",
        "7-4 Frost Empress",
        "8-1 Obsidian Caverns",
        "8-2 Bastion Battlements",
        "8-3 Obsidian Sleigh",
        "8-4 Crown of Winter"
    };

    int startIdx = page * 8;
    int endIdx = std::min(NUM_LEVELS, startIdx + 8);
    int leftLimit = (page == 0) ? 3 : 4;

    for (int i = startIdx; i < endIdx; ++i) {
        int localIdx = i - startIdx;
        int colIdx = (localIdx < leftLimit) ? 0 : 1;
        int rowIdx = (localIdx < leftLimit) ? localIdx : (localIdx - leftLimit);
        int x = 28 + colIdx * 218;
        int y = 50 + rowIdx * 37;

        bool unlocked = allUnlockedPractice || saveData.levels[i].unlocked;
        bool sel = (levelSelectCursor == i);

        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(r, sel ? 150 : 32, sel ? 26 : 42, sel ? 42 : 76, 220);
        SDL_Rect box{x, y, 206, 33};
        SDL_RenderFillRect(r, &box);
        SDL_SetRenderDrawColor(r, sel ? 255 : 110, sel ? 220 : 140, sel ? 95 : 190, 255);
        SDL_RenderDrawRect(r, &box);

        SDL_Color txtCol = !unlocked ? SDL_Color{130, 135, 155, 255} : (sel ? SDL_Color{255, 240, 120, 255} : SDL_Color{240, 245, 255, 255});
        std::string label = unlocked ? names[i] : (std::string(names[i]).substr(0, 4) + "[LOCKED]");
        assets.drawText(r, 0, label, x + 6, y + 5, txtCol, false, true);

        for (int s = 0; s < 3; ++s) {
            SDL_Rect stSrc{16, 0, 16, 16};
            SDL_Rect stDst{x + 6 + s * 13, y + 18, 11, 11};
            if (s >= saveData.levels[i].stars) SDL_SetTextureAlphaMod(assets.extraHoliday, 50);
            SDL_RenderCopy(r, assets.extraHoliday, &stSrc, &stDst);
            SDL_SetTextureAlphaMod(assets.extraHoliday, 255);
        }
        if (saveData.levels[i].bestScore > 0) {
            assets.drawText(r, 0, "BEST " + std::to_string(saveData.levels[i].bestScore), x + 54, y + 19, SDL_Color{185, 235, 255, 255}, false, true);
        }
    }

    std::string hint = allUnlockedPractice ? "PRACTICE: ALL UNLOCKED (SELECT TO TOGGLE)" : "X: PLAY  L/R: PAGE  SELECT: UNLOCK  O: BACK";
    assets.drawText(r, 0, hint, VIRTUAL_W / 2, VIRTUAL_H - 22, SDL_Color{185, 235, 255, 255}, true, true);
}

void Game::renderAchievements(SDL_Renderer* r) {
    drawTiledBg(r, assets.parallaxSky, 320, 180, globalTimer * 10.0f, 1.0f, 0, 480, 272);
    renderSnow(r);

    assets.drawText(r, 2, "BADGES & RECORDS", VIRTUAL_W / 2, 10, SDL_Color{255, 230, 95, 255}, true, true);
    drawPanel(r, 14, 34, 452, 206, SDL_Color{18, 24, 52, 230}, SDL_Color{235, 195, 80, 255});

    int unlockedCount = 0;
    for (int i = 0; i < NUM_ACHIEVEMENTS; ++i) {
        if ((saveData.achievementsMask & (1u << i)) != 0) unlockedCount++;
    }
    std::string topStats = "BADGES: " + std::to_string(unlockedCount) + "/12   ENDLESS BEST: " +
                           std::to_string(saveData.endlessBestDist) + "m (" + std::to_string(saveData.endlessBestScore) + ")";
    assets.drawText(r, 0, topStats, VIRTUAL_W / 2, 41, SDL_Color{165, 235, 255, 255}, true, true);

    static const char* achTitles[NUM_ACHIEVEMENTS] = {
        "FIRST DELIVERY",
        "CHIMNEY MASTER",
        "SLEIGH ACE",
        "TITAN SLAYER",
        "WYVERN RIDER",
        "CHRISTMAS HERO",
        "UNTOUCHABLE",
        "COMBO MASTER",
        "ENDLESS MARATHON",
        "STAR COLLECTOR",
        "OVERLORD BANE",
        "WINTER SAVIOR"
    };
    static const char* achDescs[NUM_ACHIEVEMENTS] = {
        "Clear Stage 1-1",
        "Light 30 chimneys",
        "Clear all 9 Sleighs",
        "Beat Frostbot Titan",
        "Beat Blizzard Wyvern",
        "Beat Emperor Blizzard",
        "Boss with 0 damage",
        "Reach 10x Combo",
        "800m Endless Sleigh",
        "Collect 72+ Stars",
        "Beat Clockwork Krampus",
        "Beat Polar Overlord"
    };

    for (int i = 0; i < NUM_ACHIEVEMENTS; ++i) {
        int col = i / 6;
        int row = i % 6;
        int x = 24 + col * 220;
        int y = 53 + row * 30;
        bool has = (saveData.achievementsMask & (1u << i)) != 0;

        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(r, has ? 48 : 26, has ? 64 : 32, has ? 96 : 58, 220);
        SDL_Rect box{x, y, 212, 27};
        SDL_RenderFillRect(r, &box);
        SDL_SetRenderDrawColor(r, has ? 255 : 95, has ? 215 : 115, has ? 85 : 150, 255);
        SDL_RenderDrawRect(r, &box);

        SDL_Rect tSrc{48, 0, 16, 16};
        SDL_Rect tDst{x + 5, y + 6, 16, 16};
        if (!has) SDL_SetTextureAlphaMod(assets.powerupsExtra, 55);
        SDL_RenderCopy(r, assets.powerupsExtra, &tSrc, &tDst);
        SDL_SetTextureAlphaMod(assets.powerupsExtra, 255);

        SDL_Color c1 = has ? SDL_Color{255, 235, 100, 255} : SDL_Color{150, 160, 180, 255};
        SDL_Color c2 = has ? SDL_Color{225, 240, 255, 255} : SDL_Color{110, 120, 145, 255};
        assets.drawText(r, 0, achTitles[i], x + 26, y + 4, c1, false, true);
        assets.drawText(r, 0, achDescs[i], x + 26, y + 15, c2, false, true);
    }

    assets.drawText(r, 0, "TOTAL STARS: " + std::to_string(getTotalStars()) + " / " + std::to_string(NUM_LEVELS * 3) + "   PRESS X OR O TO RETURN",
                    VIRTUAL_W / 2, VIRTUAL_H - 22, SDL_Color{185, 235, 255, 255}, true, true);
}

void Game::renderOptions(SDL_Renderer* r) {
    drawTiledBg(r, assets.parallaxSky, 320, 180, globalTimer * 10.0f, 1.0f, 0, 480, 272);
    renderSnow(r);

    assets.drawText(r, 2, "OPTIONS", VIRTUAL_W / 2, 16, SDL_Color{255, 230, 95, 255}, true, true);
    drawPanel(r, 56, 42, 368, 196, SDL_Color{18, 24, 52, 230}, SDL_Color{235, 195, 80, 255});

    bool hasRemoteUpdate = (onlineCheckState.load() == 2);
    std::string rTag;
    if (updateMutex) SDL_LockMutex(updateMutex);
    rTag = onlineRemoteTag;
    if (updateMutex) SDL_UnlockMutex(updateMutex);

    static const char* skinNames[3] = {"CLASSIC RED", "GOLDEN SLEIGH", "STARLIGHT FROST"};
    std::string l0 = "MUSIC VOLUME: < " + std::to_string(saveData.musicVol) + "% >";
    std::string l1 = "SFX VOLUME:   < " + std::to_string(saveData.sfxVol) + "% >";
    std::string l2 = std::string("UNLOCK ALL STAGES: ") + (allUnlockedPractice ? "ON" : "OFF");
    std::string l3 = std::string("SANTA SKIN: < ") + skinNames[saveData.selectedSkin] + " >";
    std::string l4 = hasRemoteUpdate
        ? ("NEW UPDATE " + (rTag.empty() ? std::string("FOUND") : rTag) + "! >")
        : "VERSION & UPDATES (v1.02) >";
    std::string l5 = "BACK TO TITLE";

    const std::string lines[] = {l0, l1, l2, l3, l4, l5};
    for (int i = 0; i < 6; ++i) {
        SDL_Color c = (optionsCursor == i)
            ? SDL_Color{255, 235, 95, 255}
            : ((i == 4 && hasRemoteUpdate) ? SDL_Color{130, 255, 165, 255} : SDL_Color{230, 238, 255, 255});
        assets.drawText(r, 0, lines[i], VIRTUAL_W / 2, 56 + i * 24, c, true, true);
    }

    assets.drawText(r, 0, "18 STARS: GOLDEN SKIN   32 STARS: FROST SKIN", VIRTUAL_W / 2, 212, SDL_Color{165, 235, 255, 255}, true, true);
    assets.drawText(r, 0, "LEFT/RIGHT TO ADJUST   O/X TO RETURN", VIRTUAL_W / 2, VIRTUAL_H - 22, SDL_Color{180, 235, 255, 255}, true, true);
}

void Game::renderCredits(SDL_Renderer* r) {
    drawTiledBg(r, assets.parallaxSky, 320, 180, globalTimer * 10.0f, 1.0f, 0, 480, 272);
    renderSnow(r);

    drawPanel(r, 28, 18, 424, 236, SDL_Color{18, 24, 52, 235}, SDL_Color{235, 195, 80, 255});
    assets.drawText(r, 2, "CREDITS & ASSETS", VIRTUAL_W / 2, 30, SDL_Color{255, 230, 95, 255}, true, true);

    const char* lines[] = {
        "Santa's Starlight Dash v1.02 - PS Vita",
        "Created by TheHeroGac",
        "Built with SDL2 & VitaSDK",
        "Special thanks to all VitaSDK developers!",
        "",
        "CC0 Art & Sprites (OpenGameArt):",
        "- Holiday Expansion Set (ZomBCool / jhanson9012)",
        "- Christmas Village & Winter Tilesets",
        "- Penguin, Snowman & Crystal Snowflake Sprites",
        "",
        "CC0 Music & SFX (OpenGameArt):",
        "- Jingle Bells, Christmas Synths, Merry X-Mas",
        "- 512 Retro SFX Collection (Juhani Junkala)",
        "- Public Pixel Font (GGBotNet)"
    };
    for (int i = 0; i < 14; ++i) {
        SDL_Color col = {225, 235, 255, 255};
        if (i == 1) col = SDL_Color{255, 235, 105, 255};
        else if (i == 3) col = SDL_Color{170, 238, 255, 255};
        assets.drawText(r, 0, lines[i], VIRTUAL_W / 2, 58 + i * 12, col, true, true);
    }
    assets.drawText(r, 0, "PRESS X OR O TO RETURN", VIRTUAL_W / 2, 234, SDL_Color{255, 235, 110, 255}, true, true);
}

void Game::renderLevelIntro(SDL_Renderer* r) {
    drawPanel(r, 24, 86, 432, 96, SDL_Color{18, 24, 52, 235}, SDL_Color{245, 205, 85, 255});
    assets.drawText(r, 0, level.worldName, VIRTUAL_W / 2, 98, SDL_Color{165, 230, 255, 255}, true, true);
    assets.drawText(r, 1, level.levelName, VIRTUAL_W / 2, 118, SDL_Color{255, 235, 95, 255}, true, true);
    assets.drawText(r, 0, level.subtitle, VIRTUAL_W / 2, 146, SDL_Color{255, 255, 255, 255}, true, true);
    assets.drawText(r, 0, "GET READY!", VIRTUAL_W / 2, 164, SDL_Color{255, 180, 180, 255}, true, true);
}

void Game::renderPaused(SDL_Renderer* r) {
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(r, 0, 0, 0, 140);
    SDL_RenderFillRect(r, nullptr);

    drawPanel(r, 140, 68, 200, 136, SDL_Color{20, 26, 56, 240}, SDL_Color{245, 205, 85, 255});
    assets.drawText(r, 2, "PAUSED", VIRTUAL_W / 2, 82, SDL_Color{255, 235, 95, 255}, true, true);
    const char* items[] = {"RESUME", "RESTART LEVEL", "LEVEL SELECT", "QUIT TO TITLE"};
    for (int i = 0; i < 4; ++i) {
        SDL_Color c = (pauseCursor == i) ? SDL_Color{255, 235, 95, 255} : SDL_Color{230, 238, 255, 255};
        assets.drawText(r, 0, items[i], VIRTUAL_W / 2, 116 + i * 20, c, true, true);
    }
}

void Game::renderLevelClear(SDL_Renderer* r) {
    drawPanel(r, 84, 52, 312, 168, SDL_Color{18, 28, 60, 238}, SDL_Color{245, 205, 85, 255});
    assets.drawText(r, 2, "STAGE CLEAR!", VIRTUAL_W / 2, 66, SDL_Color{255, 235, 95, 255}, true, true);

    int stars = saveData.levels[currentLevelIdx].stars;
    for (int s = 0; s < 3; ++s) {
        SDL_Rect src{16, 0, 16, 16};
        SDL_Rect dst{VIRTUAL_W / 2 - 38 + s * 28, 94, 20, 20};
        if (s >= stars) SDL_SetTextureAlphaMod(assets.extraHoliday, 55);
        SDL_RenderCopy(r, assets.extraHoliday, &src, &dst);
        SDL_SetTextureAlphaMod(assets.extraHoliday, 255);
    }

    assets.drawText(r, 0, "PRESENTS: " + std::to_string(presentsCollected) + " / " + std::to_string(totalPresents), VIRTUAL_W / 2, 128, SDL_Color{255, 255, 255, 255}, true, true);
    assets.drawText(r, 0, "CHIMNEYS: " + std::to_string(chimneysLit) + " / " + std::to_string(totalChimneys), VIRTUAL_W / 2, 144, SDL_Color{255, 215, 130, 255}, true, true);
    assets.drawText(r, 0, "TOTAL SCORE: " + std::to_string(score), VIRTUAL_W / 2, 162, SDL_Color{165, 245, 255, 255}, true, true);

    const char* nextTxt = (currentLevelIdx + 1 < NUM_LEVELS) ? "X: NEXT STAGE   O: STAGE LIST" : "X: GRAND CHRISTMAS FINALE!";
    assets.drawText(r, 0, nextTxt, VIRTUAL_W / 2, 192, SDL_Color{255, 235, 110, 255}, true, true);
}

void Game::renderGameOver(SDL_Renderer* r) {
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(r, 20, 8, 16, 175);
    SDL_RenderFillRect(r, nullptr);

    drawPanel(r, 120, 68, 240, 134, SDL_Color{34, 18, 36, 240}, SDL_Color{255, 120, 120, 255});
    assets.drawText(r, 2, "OH NO, SANTA!", VIRTUAL_W / 2, 80, SDL_Color{255, 135, 135, 255}, true, true);
    if (level.mode == LevelMode::ENDLESS_SLEIGH) {
        int distM = static_cast<int>(endlessDistPx / 12.0f);
        assets.drawText(r, 0, "DIST: " + std::to_string(distM) + "m   BEST: " + std::to_string(saveData.endlessBestDist) + "m",
                        VIRTUAL_W / 2, 104, SDL_Color{170, 235, 255, 255}, true, true);
    } else {
        assets.drawText(r, 0, "The presents still wait!", VIRTUAL_W / 2, 104, SDL_Color{235, 235, 250, 255}, true, true);
    }

    const char* items[] = {"TRY AGAIN", "STAGE SELECT", "TITLE SCREEN"};
    for (int i = 0; i < 3; ++i) {
        SDL_Color c = (gameOverCursor == i) ? SDL_Color{255, 235, 95, 255} : SDL_Color{230, 238, 255, 255};
        assets.drawText(r, 0, items[i], VIRTUAL_W / 2, 130 + i * 20, c, true, true);
    }
}

void Game::renderEnding(SDL_Renderer* r) {
    float bgScroll = globalTimer * 28.0f;
    drawTiledBg(r, assets.parallaxSky, 320, 180, bgScroll, 0.25f, 0, 480, 272);
    drawTiledBg(r, assets.parallaxCity, 320, 180, bgScroll, 0.6f, 0, 480, 272);
    drawTiledBg(r, assets.parallaxHouses, 320, 180, bgScroll, 1.0f, 0, 480, 272);
    renderSnow(r);

    for (int x = 0; x < VIRTUAL_W; x += 16) {
        SDL_Rect topSrc{176, 0, 16, 16};
        SDL_Rect midSrc{192, 0, 16, 16};
        SDL_Rect dst1{x, VIRTUAL_H - 32, 16, 16};
        SDL_Rect dst2{x, VIRTUAL_H - 16, 16, 16};
        SDL_RenderCopy(r, assets.holidaySheet, &topSrc, &dst1);
        SDL_RenderCopy(r, assets.holidaySheet, &midSrc, &dst2);
    }

    SDL_Rect cottageSrc{176, 112, 80, 48};
    SDL_Rect cottageDst{24, VIRTUAL_H - 80, 80, 48};
    SDL_RenderCopy(r, assets.tilesBiomes, &cottageSrc, &cottageDst);

    SDL_Rect bigTreeSrc{128, 112, 48, 64};
    SDL_Rect bigTreeDst{406, VIRTUAL_H - 96, 48, 64};
    SDL_RenderCopy(r, assets.tilesBiomes, &bigTreeSrc, &bigTreeDst);

    int trF = static_cast<int>(globalTimer * 4.0f) % 4;
    SDL_Rect smTr{112 + trF * 16, 96, 16, 16};
    SDL_Rect smDst{118, VIRTUAL_H - 48, 16, 16};
    SDL_RenderCopy(r, assets.holidaySheet, &smTr, &smDst);

    for (int i = 0; i < 5; ++i) {
        SDL_Rect gift{64 + i * 16, 0, 16, 16};
        SDL_Rect gDst{144 + i * 18, VIRTUAL_H - 48, 16, 16};
        SDL_RenderCopy(r, assets.holidaySheet, &gift, &gDst);
    }

    int sleighX = static_cast<int>(std::fmod(globalTimer * 85.0f, VIRTUAL_W + 96.0f)) - 64;
    int sleighY = 30 + static_cast<int>(std::sin(globalTimer * 3.0f) * 7.0f);
    int slF = static_cast<int>(globalTimer * 12.0f) % 8;
    SDL_Rect slSrc{64 + (slF % 4) * 48, 28 + (slF / 4) * 32, 48, 20};
    SDL_Rect slDst{sleighX, sleighY, 48, 20};
    SDL_RenderCopy(r, assets.holidaySheet, &slSrc, &slDst);

    renderParticles(r);

    const SDL_Rect merrySrc[5] = {{176,80,16,16},{192,80,16,16},{208,80,16,16},{224,80,16,16},{240,80,16,16}};
    const SDL_Rect xmasSrc[4] = {{184,96,16,16},{200,96,16,16},{216,96,16,16},{232,96,16,16}};
    for (int i = 0; i < 5; ++i) {
        SDL_Rect dst{152 + i * 18, 54, 16, 16};
        SDL_RenderCopy(r, assets.holidaySheet, &merrySrc[i], &dst);
    }
    for (int i = 0; i < 4; ++i) {
        SDL_Rect dst{256 + i * 18, 54, 16, 16};
        SDL_RenderCopy(r, assets.holidaySheet, &xmasSrc[i], &dst);
    }

    drawPanel(r, 36, 76, 408, 148, SDL_Color{18, 26, 56, 224}, SDL_Color{245, 205, 85, 255});
    assets.drawText(r, 1, "MISSION COMPLETE!", VIRTUAL_W / 2, 84, SDL_Color{255, 235, 95, 255}, true, true);
    assets.drawText(r, 0, "Every chimney glows with joy tonight!", VIRTUAL_W / 2, 106, SDL_Color{255, 255, 255, 255}, true, true);
    assets.drawText(r, 0, "Wishing you and all your loved ones", VIRTUAL_W / 2, 120, SDL_Color{170, 240, 255, 255}, true, true);
    assets.drawText(r, 1, "MERRY CHRISTMAS!", VIRTUAL_W / 2, 134, SDL_Color{255, 130, 140, 255}, true, true);
    assets.drawText(r, 0, "& A BRIGHT, HAPPY NEW YEAR!", VIRTUAL_W / 2, 152, SDL_Color{255, 210, 145, 255}, true, true);

    int totalStars = 0;
    int totalBest = 0;
    for (int i = 0; i < NUM_LEVELS; ++i) {
        totalStars += saveData.levels[i].stars;
        totalBest += saveData.levels[i].bestScore;
    }
    assets.drawText(r, 0, "TOTAL STARS: " + std::to_string(totalStars) + " / " + std::to_string(NUM_LEVELS * 3) + "   BEST SCORE: " + std::to_string(totalBest),
                    VIRTUAL_W / 2, 174, SDL_Color{255, 235, 120, 255}, true, true);

    assets.drawText(r, 0, "X: TITLE SCREEN    []: PLAY AGAIN FROM 1-1", VIRTUAL_W / 2, 202, SDL_Color{180, 255, 195, 255}, true, true);
}
