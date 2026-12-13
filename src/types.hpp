#pragma once

#include <SDL.h>
#include <cstdint>
#include <string>
#include <vector>

constexpr int VIRTUAL_W = 480;
constexpr int VIRTUAL_H = 272;
constexpr int TILE_SIZE = 16;
constexpr int NUM_LEVELS = 32;
constexpr int NUM_ACHIEVEMENTS = 12;
constexpr int CURRENT_GAME_VERSION = 102;

enum class GameState {
    TITLE,
    LEVEL_SELECT,
    ACHIEVEMENTS,
    OPTIONS,
    CREDITS,
    LEVEL_INTRO,
    PLAYING,
    PAUSED,
    LEVEL_CLEAR,
    GAME_OVER,
    ENDING
};

enum class LevelMode {
    PLATFORM,
    SLEIGH,
    BOSS,
    ENDLESS_SLEIGH
};

enum class BiomeId {
    ROOFTOP,
    VILLAGE,
    ICE,
    WORKSHOP,
    CITADEL,
    WONDERLAND,
    OBSIDIAN
};

enum TileKind : uint8_t {
    TILE_EMPTY = 0,
    TILE_SOLID = 1,
    TILE_ONEWAY = 2,
    TILE_SPIKE = 3,
    TILE_SPRING = 4,
    TILE_ICE_SLIP = 5,
    TILE_CONVEYOR_R = 6,
    TILE_CONVEYOR_L = 7,
    TILE_CRUMBLE = 8,
    TILE_FIRE = 9,
    TILE_POP_SPIKE = 10
};

enum TileVisual : uint8_t {
    VIS_NONE = 0,
    VIS_BRICK_TOP,
    VIS_BRICK_MID,
    VIS_CHIMNEY_DARK,
    VIS_CHIMNEY_TOP,
    VIS_SNOW_TOP_L,
    VIS_SNOW_TOP_M,
    VIS_SNOW_TOP_R,
    VIS_SNOW_MID_L,
    VIS_SNOW_MID_M,
    VIS_SNOW_MID_R,
    VIS_SNOW_BOT_L,
    VIS_SNOW_BOT_M,
    VIS_SNOW_BOT_R,
    VIS_SNOW_BRIDGE_L,
    VIS_SNOW_BRIDGE_M,
    VIS_SNOW_BRIDGE_R,
    VIS_ICE_TOP_L,
    VIS_ICE_TOP_M,
    VIS_ICE_TOP_R,
    VIS_ICE_MID_L,
    VIS_ICE_MID_M,
    VIS_ICE_MID_R,
    VIS_FACTORY_STONE,
    VIS_FACTORY_RIVET,
    VIS_FACTORY_ICE_BOX,
    VIS_FACTORY_CRATE,
    VIS_FACTORY_BLUE,
    VIS_FACTORY_RED,
    VIS_FACTORY_GREEN,
    VIS_FACTORY_METAL,
    VIS_FACTORY_GIRDER_L,
    VIS_FACTORY_GIRDER_M,
    VIS_FACTORY_GIRDER_R,
    VIS_CITADEL_TOP_L,
    VIS_CITADEL_TOP_M,
    VIS_CITADEL_TOP_R,
    VIS_CITADEL_MID_L,
    VIS_CITADEL_MID_M,
    VIS_CITADEL_MID_R,
    VIS_CITADEL_GIRDER_L,
    VIS_CITADEL_GIRDER_M,
    VIS_CITADEL_GIRDER_R,
    VIS_CITADEL_PILLAR,
    VIS_WONDER_COBBLE_TOP,
    VIS_WONDER_COBBLE_MID,
    VIS_WONDER_BRICK_TOP,
    VIS_WONDER_BRICK_MID,
    VIS_WONDER_BRIDGE_L,
    VIS_WONDER_BRIDGE_M,
    VIS_WONDER_BRIDGE_R,
    VIS_WONDER_ICE_TOP,
    VIS_WONDER_ICE_CRACK,
    VIS_WONDER_CONV_R,
    VIS_WONDER_CONV_L,
    VIS_WONDER_GEAR_TOP,
    VIS_WONDER_GEAR_MID,
    VIS_OBS_ROCK_TOP,
    VIS_OBS_ROCK_MID,
    VIS_OBS_GOLD_TOP,
    VIS_OBS_GOLD_MID,
    VIS_OBS_CONV_R,
    VIS_OBS_CONV_L,
    VIS_OBS_BRICK_TOP,
    VIS_OBS_BRICK_MID,
    VIS_OBS_RUNE,
    VIS_OBS_SCAFFOLD,
    VIS_OBS_ISLAND_L,
    VIS_OBS_ISLAND_M,
    VIS_OBS_ISLAND_R,
    VIS_OBS_SPIKE,
    VIS_OBS_ICICLE,
    VIS_POP_SPIKE,
    VIS_SPIKE_ICE,
    VIS_SPRING_CANDY,
    VIS_FIRE_ANIM,
    VIS_MERRY_M,
    VIS_MERRY_E,
    VIS_MERRY_R,
    VIS_MERRY_Y,
    VIS_MERRY_X,
    VIS_MERRY_A,
    VIS_MERRY_S
};

enum class DecorKind : uint8_t {
    TREE_XMAS_SMALL = 0,
    TREE_SNOW_PINE,
    TREE_DARK_PINE,
    TREE_FROST_PINE,
    TREE_MAIN_VILLAGE,
    COTTAGE,
    LAMP_POST,
    SNOWMAN_PROP,
    SIGN_POST,
    FENCE_SNOW,
    FENCE_ICE,
    CHAINLINK,
    STRING_LIGHTS,
    FIREPLACE,
    SNOW_BUSH,
    MERRY_SIGN,
    WONDER_FENCE,
    WONDER_LANTERN,
    WONDER_LIGHTS,
    WONDER_CRATE,
    WONDER_STOCKING,
    WONDER_SIGN,
    WONDER_SNOWMAN,
    OBS_BATTLEMENT,
    OBS_GATE,
    OBS_LANTERN,
    OBS_CHAIN,
    OBS_LADDER,
    OBS_CRATES,
    OBS_CRYSTAL,
    OBS_STAR
};

enum class EnemyKind : uint8_t {
    PENGUIN_WALK = 0,
    PENGUIN_SLIDE,
    SNOWMAN_THROW,
    SNOWFLAKE_FLY,
    BOSS_BLIZZARD,
    ICICLE_DROP,
    FROST_HOPPER,
    NIGHT_BIRD,
    TOY_BOT_RED,
    TOY_BOT_BLUE,
    BOSS_MECH,
    BOSS_SKY_WYVERN,
    JACK_TOY,
    BOMB_PRESENT,
    EMBER_WHEEL,
    AMBUSH_IMP,
    ELF_GUNNER,
    FROST_WRAITH,
    SPIN_SAW,
    FLAME_JET,
    FROST_ZOMBIE,
    NAUGHTY_KID,
    CRAZY_DOLL,
    BOSS_OVERLORD,
    SPOOKY_GHOST,
    ELF_COMMANDO,
    ICE_MAGE,
    SNOW_GOBLIN,
    CLOWN_BOX
};

enum class PickupKind : uint8_t {
    PRESENT = 0,
    COCOA,
    STAR,
    WREATH_CHECKPOINT,
    MAGNET_BELL,
    TRIPLE_SHOT
};

enum class SfxId {
    JUMP = 0,
    PRESENT,
    CHIMNEY,
    BELL,
    POWERUP,
    THROW,
    HURT,
    ENEMY_HIT,
    SPRING,
    DASH,
    MENU_MOVE,
    MENU_SELECT,
    WIN,
    PAUSE,
    COUNT
};

enum class BgmId {
    MENU = 0,
    ROOFTOPS,
    VILLAGE,
    WORKSHOP,
    FINALE,
    COUNT
};

struct InputState {
    bool left = false;
    bool right = false;
    bool up = false;
    bool down = false;
    bool jump = false;
    bool jumpPressed = false;
    bool jumpReleased = false;
    bool action = false;
    bool actionPressed = false;
    bool dash = false;
    bool dashPressed = false;
    bool healPressed = false;
    bool startPressed = false;
    bool selectPressed = false;
    bool lPressed = false;
    bool rPressed = false;
    bool touchNovaPressed = false;
    float analogX = 0.0f;
    float analogY = 0.0f;
};

struct DialogueLine {
    int speaker = 0;
    std::string name;
    std::string text1;
    std::string text2;
};

struct DecorObj {
    DecorKind kind;
    float x;
    float y;
};

struct ChimneyObj {
    float x;
    float y;
    int width;
    bool delivered;
    float animTimer;
};

struct MovingPlatform {
    float x;
    float y;
    float startX;
    float startY;
    float endX;
    float endY;
    float speed;
    float t;
    int dir;
    int widthTiles;
    float dx;
    float dy;
};

struct CrumbleTile {
    int tx;
    int ty;
    int state;
    float timer;
};

struct PickupObj {
    PickupKind kind;
    int colorVariant;
    float x;
    float y;
    float baseY;
    float phase;
    bool collected;
};

struct EnemyObj {
    EnemyKind kind;
    float x;
    float y;
    float vx;
    float vy;
    float startX;
    float startY;
    float patrolMinX;
    float patrolMaxX;
    int hp;
    int maxHp;
    int facing;
    int state;
    float timer;
    float shootTimer;
    float animTime;
    float hurtFlash;
    bool alive;
};

struct Projectile {
    bool fromPlayer;
    int kind;
    float x;
    float y;
    float vx;
    float vy;
    float life;
    bool active;
};

struct Particle {
    int kind;
    float x;
    float y;
    float vx;
    float vy;
    float life;
    float maxLife;
    SDL_Color color;
    int size;
    int frameOffset;
};

struct FloatingText {
    std::string text;
    float x;
    float y;
    float vy;
    float life;
    SDL_Color color;
};

struct SnowParticle {
    float x;
    float y;
    float vx;
    float vy;
    int size;
    uint8_t alpha;
};

struct PlayerState {
    float x = 32.0f;
    float y = 128.0f;
    float vx = 0.0f;
    float vy = 0.0f;
    int facing = 1;
    bool onGround = false;
    bool onIce = false;
    bool onOneWay = false;
    int standingPlatform = -1;
    float coyoteTimer = 0.0f;
    float jumpBufferTimer = 0.0f;
    float dashTimer = 0.0f;
    float dashCooldown = 0.0f;
    float throwCooldown = 0.0f;
    float invulnTimer = 0.0f;
    float starTimer = 0.0f;
    float magnetTimer = 0.0f;
    float tripleTimer = 0.0f;
    int bellCharge = 0;
    int shieldHits = 0;
    float animTimer = 0.0f;
    int hp = 4;
    int maxHp = 4;
    int lives = 3;
    int cocoaReserve = 0;
    float spawnX = 32.0f;
    float spawnY = 128.0f;
    float safeX = 32.0f;
    float safeY = 128.0f;
    bool dropThrough = false;
    float dropThroughTimer = 0.0f;
    bool alive = true;
};

struct LevelDef {
    int id = 0;
    std::string worldName;
    std::string levelName;
    std::string subtitle;
    BiomeId biome = BiomeId::ROOFTOP;
    LevelMode mode = LevelMode::PLATFORM;
    BgmId bgm = BgmId::ROOFTOPS;
    int width = 120;
    int height = 22;
    std::vector<uint8_t> solid;
    std::vector<uint8_t> visual;
    std::vector<DecorObj> decors;
    std::vector<ChimneyObj> chimneys;
    std::vector<MovingPlatform> platforms;
    std::vector<CrumbleTile> crumbles;
    std::vector<PickupObj> pickups;
    std::vector<EnemyObj> enemies;
    float startX = 48.0f;
    float startY = 160.0f;
    float exitX = 1600.0f;
    float exitY = 160.0f;
    float scrollSpeed = 88.0f;
    int sleighLengthPx = 3200;
};

struct LevelProgress {
    bool unlocked = false;
    bool cleared = false;
    int stars = 0;
    int bestScore = 0;
};

struct SaveData {
    int magic = 0x534E5437;
    int musicVol = 80;
    int sfxVol = 96;
    int selectedSkin = 0;
    int endlessBestScore = 0;
    int endlessBestDist = 0;
    int totalChimneysLifetime = 0;
    uint32_t achievementsMask = 0;
    int lastSeenVersion = 0;
    LevelProgress levels[NUM_LEVELS];
};
