#pragma once

#include "types.hpp"
#include <SDL.h>
#include <SDL_mixer.h>
#include <SDL_ttf.h>
#include <array>
#include <string>
#include <unordered_map>

struct CachedText {
    SDL_Texture* tex = nullptr;
    int w = 0;
    int h = 0;
    uint32_t lastUsed = 0;
};

class AssetManager {
public:
    SDL_Texture* holidaySheet = nullptr;
    SDL_Texture* extraHoliday = nullptr;
    SDL_Texture* tilesBiomes = nullptr;
    SDL_Texture* enemyPenguin = nullptr;
    SDL_Texture* enemySnowflake = nullptr;
    SDL_Texture* enemySnowman = nullptr;
    SDL_Texture* enemiesExtra = nullptr;
    SDL_Texture* powerupsExtra = nullptr;
    SDL_Texture* toysHazards = nullptr;
    SDL_Texture* santaCute = nullptr;
    SDL_Texture* enemiesMore = nullptr;
    SDL_Texture* enemiesNightmare = nullptr;
    SDL_Texture* trapsMore = nullptr;
    SDL_Texture* tilesCitadel = nullptr;
    SDL_Texture* bgCitadel = nullptr;
    SDL_Texture* bossOverlord = nullptr;
    SDL_Texture* tilesWonderland = nullptr;
    SDL_Texture* bgWonderSky = nullptr;
    SDL_Texture* bgWonderHills = nullptr;
    SDL_Texture* bgWonderVillage = nullptr;
    SDL_Texture* bgWonderTrees = nullptr;
    SDL_Texture* tilesObsidian = nullptr;
    SDL_Texture* enemiesObsidian = nullptr;
    SDL_Texture* bgObsSky = nullptr;
    SDL_Texture* bgObsPeaks = nullptr;
    SDL_Texture* bgObsCitadel = nullptr;
    SDL_Texture* bgObsArch = nullptr;
    SDL_Texture* snowballTex = nullptr;
    SDL_Texture* uiParchment = nullptr;
    SDL_Texture* parallaxSky = nullptr;
    SDL_Texture* parallaxCity = nullptr;
    SDL_Texture* parallaxHouses = nullptr;
    SDL_Texture* bgMountains = nullptr;
    SDL_Texture* bgStarrySnow = nullptr;
    SDL_Texture* bgAurora = nullptr;

    TTF_Font* fontSmall = nullptr;
    TTF_Font* fontMed = nullptr;
    TTF_Font* fontLarge = nullptr;
    TTF_Font* fontTitle = nullptr;

    std::array<Mix_Chunk*, static_cast<size_t>(SfxId::COUNT)> sfx{};
    std::array<Mix_Music*, static_cast<size_t>(BgmId::COUNT)> bgm{};
    BgmId currentBgm = BgmId::COUNT;

    bool loadAll(SDL_Renderer* renderer);
    void unloadAll();

    void playSfx(SfxId id, int volumePercent);
    void playBgm(BgmId id, int volumePercent);
    void setMusicVolume(int volumePercent);

    void drawText(SDL_Renderer* renderer, int sizeTier, const std::string& text, int x, int y,
                  SDL_Color color, bool centered = false, bool outlined = true);
    int measureTextWidth(int sizeTier, const std::string& text);

private:
    std::string basePath;
    std::unordered_map<std::string, CachedText> textCache;
    uint32_t frameCounter = 0;

    SDL_Texture* loadTex(SDL_Renderer* renderer, const std::string& relPath);
    TTF_Font* loadFont(const std::string& relPath, int pts);
    Mix_Chunk* loadSfx(const std::string& relPath);
    Mix_Music* loadBgm(const std::string& relPath);
    TTF_Font* getFontForTier(int sizeTier);
    const CachedText& getOrCreateText(SDL_Renderer* renderer, int sizeTier, const std::string& text, SDL_Color color);
};
