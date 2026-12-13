#pragma once

#include "assets.hpp"
#include "types.hpp"
#include <SDL.h>
#include <atomic>
#include <vector>

class Game {
public:
    bool init(SDL_Renderer* renderer);
    void shutdown();
    void handleEvent(const SDL_Event& ev);
    void update(float dt);
    void render(SDL_Renderer* renderer);
    bool shouldQuit() const { return quitRequested; }

private:
    SDL_Renderer* renderer = nullptr;
    AssetManager assets;
    SDL_GameController* controller = nullptr;
    SDL_Joystick* joystick = nullptr;

    GameState state = GameState::TITLE;
    SaveData saveData;
    bool allUnlockedPractice = false;

    int titleCursor = 0;
    int levelSelectCursor = 0;
    int optionsCursor = 0;
    int pauseCursor = 0;
    int gameOverCursor = 0;

    int currentLevelIdx = 0;
    LevelDef level;
    PlayerState player;

    std::vector<Projectile> projectiles;
    std::vector<Particle> particles;
    std::vector<FloatingText> floatingTexts;
    std::vector<SnowParticle> snowBg;

    float camX = 0.0f;
    float camY = 0.0f;
    float shakeTimer = 0.0f;
    float shakeStrength = 0.0f;
    float globalTimer = 0.0f;
    float stateTimer = 0.0f;

    int score = 0;
    int presentsCollected = 0;
    int totalPresents = 0;
    int chimneysLit = 0;
    int totalChimneys = 0;
    int damageTaken = 0;
    int comboCount = 0;
    float comboTimer = 0.0f;
    float bossSupplyTimer = 8.0f;
    float endingFireworkTimer = 0.5f;
    float novaFlashTimer = 0.0f;
    float windGustTimer = 0.0f;
    float windStrength = 0.0f;
    float endlessDistPx = 0.0f;
    float endlessSpawnDist = 0.0f;
    int endlessWaveCount = 0;
    bool dialogueActive = false;
    bool dialogueVictoryPending = false;
    std::vector<DialogueLine> dialogueQueue;
    int dialogueIdx = 0;
    int achievementsScroll = 0;
    bool touchPressed = false;

    InputState input;
    bool prevJump = false;
    bool prevAction = false;
    bool prevDash = false;
    bool prevHeal = false;
    bool prevStart = false;
    bool prevSelect = false;
    bool prevL = false;
    bool prevR = false;
    bool prevUp = false;
    bool prevDown = false;
    bool prevLeft = false;
    bool prevRight = false;
    bool menuUpPressed = false;
    bool menuDownPressed = false;
    bool menuLeftPressed = false;
    bool menuRightPressed = false;
    bool quitRequested = false;
    bool infiniteLives = false;
    int secretComboStep = 0;
    float secretComboTimer = 0.0f;
    float secretComboTotalTimer = 0.0f;
    bool versionNoticeOpen = false;
    int upgradedFromVersion = 0;
    float statusBannerTimer = 0.0f;
    std::string statusBannerText;
    SDL_Color statusBannerColor{120, 245, 255, 255};
    SDL_Thread* updateThread = nullptr;
    SDL_mutex* updateMutex = nullptr;
    std::atomic<int> onlineCheckState{0};
    std::atomic<bool> updateCancelRequested{false};
    int activeHttpReqId = 0;
    int onlineRemoteVersion = 0;
    std::string onlineRemoteTag;
    bool onlineUpdateNotified = false;

    void pollInput();
    void startOnlineUpdateCheck();
    static int SDLCALL onlineUpdateWorker(void* userdata);
    void runOnlineUpdateCheck();
    void updateSecretCombo(float dt);
    void loadSave();
    void writeSave();
    void startLevel(int idx);
    void startEndlessSleigh();
    void restartCurrentLevel();
    void hurtPlayer(int dmg, float knockDirX);
    void loseLife();
    void respawnAtCheckpoint();
    void triggerBellNova();
    void triggerBossDialogue(int levelIdx, bool victory);
    void unlockAchievement(int bitIdx, const char* titleText);
    void snapIciclesToCeiling();
    int getTotalStars() const;
    bool isSkinUnlocked(int skinId) const;
    bool isBossEnemy(EnemyKind k) const;
    bool isBossStage(int id) const;
    bool isPopSpikeActive() const;
    int getPopSpikeFrame() const;
    bool isFlameJetActive(const EnemyObj& e) const;
    int getFlameJetFrame(const EnemyObj& e) const;
    float getDifficultyScale() const;
    void spawnSparkles(float x, float y, int count, SDL_Color col);
    void spawnExplosion(float x, float y, int count);
    void spawnSmoke(float x, float y, int count);
    void addFloatingText(const std::string& txt, float x, float y, SDL_Color col);
    void triggerShake(float duration, float strength);

    void updateSnow(float dt);
    void updateTitle(float dt);
    void updateLevelSelect(float dt);
    void updateAchievements(float dt);
    void updateOptions(float dt);
    void updateCredits(float dt);
    void updateLevelIntro(float dt);
    void updatePlaying(float dt);
    void updatePaused(float dt);
    void updateLevelClear(float dt);
    void updateGameOver(float dt);
    void updateEnding(float dt);

    void updatePlatformPlayer(float dt);
    void updateSleighPlayer(float dt);
    void updateEndlessSleigh(float dt);
    void updatePlatforms(float dt);
    void updateCrumbles(float dt);
    void updateEnemies(float dt);
    void updateBoss(EnemyObj& boss, float dt);
    void updateMechTitanBoss(EnemyObj& boss, float dt);
    void updateKrampusBoss(EnemyObj& boss, float dt);
    void updateArchBlizzardBoss(EnemyObj& boss, float dt);
    void updateWonderBoss(EnemyObj& boss, float dt);
    void updateAerialBoss(EnemyObj& boss, float dt);
    void updateOverlordBoss(EnemyObj& boss, float dt);
    void updateProjectiles(float dt);
    void updatePickups(float dt);
    void updateChimneys(float dt);
    void updateParticles(float dt);
    void updateCamera(float dt);
    void completeLevel();

    uint8_t getTileSolid(int tx, int ty) const;
    bool isTileSolidForBody(int tx, int ty, bool includeOneWay, float prevBottom, bool dropThrough) const;
    bool querySleighTiles(float x, float y, bool& outHazard) const;
    void resolveMapCollisionX(float& x, float& y, float w, float h, float& vx);
    void resolveMapCollisionY(float& x, float& y, float w, float h, float prevBottom, float& vy, bool& onGround,
                              bool& onIce, bool& onOneWay, bool dropThrough, int& conveyorDir,
                              bool& hitSpring, bool& hitHazard);

    void renderBackground(SDL_Renderer* r);
    void renderTilesAndDecors(SDL_Renderer* r);
    void renderChimneys(SDL_Renderer* r);
    void renderPlatforms(SDL_Renderer* r);
    void renderPickups(SDL_Renderer* r);
    void renderEnemies(SDL_Renderer* r);
    void renderPlayer(SDL_Renderer* r);
    void renderProjectiles(SDL_Renderer* r);
    void renderParticles(SDL_Renderer* r);
    void renderSnow(SDL_Renderer* r);
    void renderHUD(SDL_Renderer* r);
    void renderTitle(SDL_Renderer* r);
    void renderLevelSelect(SDL_Renderer* r);
    void renderAchievements(SDL_Renderer* r);
    void renderOptions(SDL_Renderer* r);
    void renderCredits(SDL_Renderer* r);
    void renderVersionNotice(SDL_Renderer* r);
    void renderLevelIntro(SDL_Renderer* r);
    void renderPaused(SDL_Renderer* r);
    void renderLevelClear(SDL_Renderer* r);
    void renderGameOver(SDL_Renderer* r);
    void renderEnding(SDL_Renderer* r);
    void drawPanel(SDL_Renderer* r, int x, int y, int w, int h, SDL_Color fill, SDL_Color border);
};
