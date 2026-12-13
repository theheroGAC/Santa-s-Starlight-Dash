#include "assets.hpp"
#include <SDL_image.h>
#include <cstdio>

static bool fileExists(const std::string& p) {
    FILE* f = std::fopen(p.c_str(), "rb");
    if (f) {
        std::fclose(f);
        return true;
    }
    return false;
}

SDL_Texture* AssetManager::loadTex(SDL_Renderer* renderer, const std::string& relPath) {
    std::string full = basePath + relPath;
    SDL_Surface* surf = IMG_Load(full.c_str());
    if (!surf) {
        return nullptr;
    }
    SDL_Texture* tex = SDL_CreateTextureFromSurface(renderer, surf);
    SDL_FreeSurface(surf);
    if (tex) {
        SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_BLEND);
    }
    return tex;
}

TTF_Font* AssetManager::loadFont(const std::string& relPath, int pts) {
    std::string full = basePath + relPath;
    return TTF_OpenFont(full.c_str(), pts);
}

Mix_Chunk* AssetManager::loadSfx(const std::string& relPath) {
    std::string full = basePath + relPath;
    return Mix_LoadWAV(full.c_str());
}

Mix_Music* AssetManager::loadBgm(const std::string& relPath) {
    std::string full = basePath + relPath;
    return Mix_LoadMUS(full.c_str());
}

bool AssetManager::loadAll(SDL_Renderer* renderer) {
    if (fileExists("app0:/assets/gfx/holiday_sheet.png")) {
        basePath = "app0:/assets/";
    } else if (fileExists("assets/gfx/holiday_sheet.png")) {
        basePath = "assets/";
    } else {
        basePath = "app0:/assets/";
    }

    holidaySheet = loadTex(renderer, "gfx/holiday_sheet.png");
    extraHoliday = loadTex(renderer, "gfx/extra_holiday.png");
    tilesBiomes = loadTex(renderer, "gfx/tiles_biomes.png");
    enemyPenguin = loadTex(renderer, "gfx/enemy_penguin.png");
    enemySnowflake = loadTex(renderer, "gfx/enemy_snowflake.png");
    enemySnowman = loadTex(renderer, "gfx/enemy_snowman.png");
    enemiesExtra = loadTex(renderer, "gfx/enemies_extra.png");
    powerupsExtra = loadTex(renderer, "gfx/powerups_extra.png");
    toysHazards = loadTex(renderer, "gfx/toys_hazards.png");
    santaCute = loadTex(renderer, "gfx/santa_cute.png");
    enemiesMore = loadTex(renderer, "gfx/enemies_more.png");
    enemiesNightmare = loadTex(renderer, "gfx/enemies_nightmare.png");
    trapsMore = loadTex(renderer, "gfx/traps_more.png");
    tilesCitadel = loadTex(renderer, "gfx/tiles_citadel.png");
    bgCitadel = loadTex(renderer, "gfx/bg_citadel.png");
    bossOverlord = loadTex(renderer, "gfx/boss_overlord.png");
    tilesWonderland = loadTex(renderer, "gfx/tiles_wonderland.png");
    bgWonderSky = loadTex(renderer, "gfx/bg_wonder_sky.png");
    bgWonderHills = loadTex(renderer, "gfx/bg_wonder_hills.png");
    bgWonderVillage = loadTex(renderer, "gfx/bg_wonder_village.png");
    bgWonderTrees = loadTex(renderer, "gfx/bg_wonder_trees.png");
    tilesObsidian = loadTex(renderer, "gfx/tiles_obsidian.png");
    enemiesObsidian = loadTex(renderer, "gfx/enemies_obsidian.png");
    bgObsSky = loadTex(renderer, "gfx/bg_obs_sky.png");
    bgObsPeaks = loadTex(renderer, "gfx/bg_obs_peaks.png");
    bgObsCitadel = loadTex(renderer, "gfx/bg_obs_citadel.png");
    bgObsArch = loadTex(renderer, "gfx/bg_obs_arch.png");
    snowballTex = loadTex(renderer, "gfx/snowball.png");
    uiParchment = loadTex(renderer, "gfx/ui_parchment.png");
    parallaxSky = loadTex(renderer, "gfx/parallax_sky.png");
    parallaxCity = loadTex(renderer, "gfx/parallax_city.png");
    parallaxHouses = loadTex(renderer, "gfx/parallax_houses.png");
    bgMountains = loadTex(renderer, "gfx/bg_mountains.png");
    bgStarrySnow = loadTex(renderer, "gfx/bg_starry_snow.png");
    bgAurora = loadTex(renderer, "gfx/bg_aurora.png");

    fontSmall = loadFont("fonts/PublicPixel.ttf", 8);
    fontMed = loadFont("fonts/PublicPixel.ttf", 12);
    fontLarge = loadFont("fonts/PublicPixel.ttf", 16);
    fontTitle = loadFont("fonts/PublicPixel.ttf", 20);

    sfx[static_cast<size_t>(SfxId::JUMP)] = loadSfx("audio/sfx_jump.wav");
    sfx[static_cast<size_t>(SfxId::PRESENT)] = loadSfx("audio/sfx_present.wav");
    sfx[static_cast<size_t>(SfxId::CHIMNEY)] = loadSfx("audio/sfx_chimney.wav");
    sfx[static_cast<size_t>(SfxId::BELL)] = loadSfx("audio/sfx_bell.wav");
    sfx[static_cast<size_t>(SfxId::POWERUP)] = loadSfx("audio/sfx_powerup.wav");
    sfx[static_cast<size_t>(SfxId::THROW)] = loadSfx("audio/sfx_throw.wav");
    sfx[static_cast<size_t>(SfxId::HURT)] = loadSfx("audio/sfx_hurt.wav");
    sfx[static_cast<size_t>(SfxId::ENEMY_HIT)] = loadSfx("audio/sfx_enemy_hit.wav");
    sfx[static_cast<size_t>(SfxId::SPRING)] = loadSfx("audio/sfx_spring.wav");
    sfx[static_cast<size_t>(SfxId::DASH)] = loadSfx("audio/sfx_dash.wav");
    sfx[static_cast<size_t>(SfxId::MENU_MOVE)] = loadSfx("audio/sfx_menu_move.wav");
    sfx[static_cast<size_t>(SfxId::MENU_SELECT)] = loadSfx("audio/sfx_menu_select.wav");
    sfx[static_cast<size_t>(SfxId::WIN)] = loadSfx("audio/sfx_win.wav");
    sfx[static_cast<size_t>(SfxId::PAUSE)] = loadSfx("audio/sfx_pause.wav");

    bgm[static_cast<size_t>(BgmId::MENU)] = loadBgm("audio/bgm_menu.ogg");
    bgm[static_cast<size_t>(BgmId::ROOFTOPS)] = loadBgm("audio/bgm_rooftops.ogg");
    bgm[static_cast<size_t>(BgmId::VILLAGE)] = loadBgm("audio/bgm_village.ogg");
    bgm[static_cast<size_t>(BgmId::WORKSHOP)] = loadBgm("audio/bgm_workshop.ogg");
    bgm[static_cast<size_t>(BgmId::FINALE)] = loadBgm("audio/bgm_finale.ogg");

    return holidaySheet != nullptr && tilesBiomes != nullptr && santaCute != nullptr && fontSmall != nullptr;
}

void AssetManager::unloadAll() {
    for (auto& kv : textCache) {
        if (kv.second.tex) {
            SDL_DestroyTexture(kv.second.tex);
        }
    }
    textCache.clear();

    SDL_Texture* texList[] = {
        holidaySheet, extraHoliday, tilesBiomes, enemyPenguin,
        enemySnowflake, enemySnowman, enemiesExtra, powerupsExtra, toysHazards,
        santaCute, enemiesMore, enemiesNightmare, trapsMore, tilesCitadel, bgCitadel,
        bossOverlord, tilesWonderland, bgWonderSky, bgWonderHills, bgWonderVillage, bgWonderTrees,
        tilesObsidian, enemiesObsidian, bgObsSky, bgObsPeaks, bgObsCitadel, bgObsArch,
        snowballTex, uiParchment, parallaxSky, parallaxCity, parallaxHouses, bgMountains,
        bgStarrySnow, bgAurora
    };
    for (SDL_Texture* t : texList) {
        if (t) {
            SDL_DestroyTexture(t);
        }
    }

    if (fontSmall) TTF_CloseFont(fontSmall);
    if (fontMed) TTF_CloseFont(fontMed);
    if (fontLarge) TTF_CloseFont(fontLarge);
    if (fontTitle) TTF_CloseFont(fontTitle);

    for (Mix_Chunk* c : sfx) {
        if (c) Mix_FreeChunk(c);
    }
    for (Mix_Music* m : bgm) {
        if (m) Mix_FreeMusic(m);
    }
}

void AssetManager::playSfx(SfxId id, int volumePercent) {
    if (volumePercent <= 0) return;
    Mix_Chunk* chunk = sfx[static_cast<size_t>(id)];
    if (!chunk) return;
    int vol = (MIX_MAX_VOLUME * volumePercent) / 100;
    Mix_VolumeChunk(chunk, vol);
    Mix_PlayChannel(-1, chunk, 0);
}

void AssetManager::playBgm(BgmId id, int volumePercent) {
    if (currentBgm == id && Mix_PlayingMusic()) {
        setMusicVolume(volumePercent);
        return;
    }
    Mix_HaltMusic();
    currentBgm = id;
    Mix_Music* mus = bgm[static_cast<size_t>(id)];
    if (!mus) return;
    setMusicVolume(volumePercent);
    Mix_PlayMusic(mus, -1);
}

void AssetManager::setMusicVolume(int volumePercent) {
    int vol = (MIX_MAX_VOLUME * volumePercent) / 100;
    Mix_VolumeMusic(vol);
}

TTF_Font* AssetManager::getFontForTier(int sizeTier) {
    if (sizeTier >= 3 && fontTitle) return fontTitle;
    if (sizeTier == 2 && fontLarge) return fontLarge;
    if (sizeTier == 1 && fontMed) return fontMed;
    return fontSmall;
}

const CachedText& AssetManager::getOrCreateText(SDL_Renderer* renderer, int sizeTier, const std::string& text, SDL_Color color) {
    frameCounter++;
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%d_%02x%02x%02x_", sizeTier, color.r, color.g, color.b);
    std::string key = std::string(buf) + text;

    auto it = textCache.find(key);
    if (it != textCache.end()) {
        it->second.lastUsed = frameCounter;
        return it->second;
    }

    if (textCache.size() >= 96) {
        std::string oldestKey;
        uint32_t oldestTick = 0xFFFFFFFFu;
        for (const auto& kv : textCache) {
            if (kv.second.lastUsed < oldestTick) {
                oldestTick = kv.second.lastUsed;
                oldestKey = kv.first;
            }
        }
        if (!oldestKey.empty()) {
            if (textCache[oldestKey].tex) {
                SDL_DestroyTexture(textCache[oldestKey].tex);
            }
            textCache.erase(oldestKey);
        }
    }

    CachedText entry;
    entry.lastUsed = frameCounter;
    TTF_Font* font = getFontForTier(sizeTier);
    if (font && !text.empty()) {
        SDL_Surface* s = TTF_RenderUTF8_Solid(font, text.c_str(), color);
        if (s) {
            entry.w = s->w;
            entry.h = s->h;
            entry.tex = SDL_CreateTextureFromSurface(renderer, s);
            SDL_FreeSurface(s);
            if (entry.tex) {
                SDL_SetTextureBlendMode(entry.tex, SDL_BLENDMODE_BLEND);
            }
        }
    }
    auto res = textCache.emplace(key, entry);
    return res.first->second;
}

void AssetManager::drawText(SDL_Renderer* renderer, int sizeTier, const std::string& text, int x, int y,
                            SDL_Color color, bool centered, bool outlined) {
    if (text.empty()) return;
    const CachedText& fg = getOrCreateText(renderer, sizeTier, text, color);
    if (!fg.tex) return;
    int dx = centered ? (x - fg.w / 2) : x;
    if (outlined) {
        SDL_Color black{14, 16, 30, color.a};
        const CachedText& bg = getOrCreateText(renderer, sizeTier, text, black);
        if (bg.tex) {
            SDL_Rect r1{dx - 1, y, bg.w, bg.h};
            SDL_Rect r2{dx + 1, y, bg.w, bg.h};
            SDL_Rect r3{dx, y - 1, bg.w, bg.h};
            SDL_Rect r4{dx, y + 1, bg.w, bg.h};
            SDL_Rect r5{dx + 1, y + 1, bg.w, bg.h};
            SDL_RenderCopy(renderer, bg.tex, nullptr, &r1);
            SDL_RenderCopy(renderer, bg.tex, nullptr, &r2);
            SDL_RenderCopy(renderer, bg.tex, nullptr, &r3);
            SDL_RenderCopy(renderer, bg.tex, nullptr, &r4);
            SDL_RenderCopy(renderer, bg.tex, nullptr, &r5);
        }
    }
    SDL_Rect dst{dx, y, fg.w, fg.h};
    SDL_RenderCopy(renderer, fg.tex, nullptr, &dst);
}

int AssetManager::measureTextWidth(int sizeTier, const std::string& text) {
    TTF_Font* font = getFontForTier(sizeTier);
    if (!font || text.empty()) return 0;
    int w = 0, h = 0;
    TTF_SizeUTF8(font, text.c_str(), &w, &h);
    return w;
}
