//= laz | wishgender
//= Thu, Dec 10, 2026
//= 13:38:45 UTC-05:00
//= engine\src\render\LevelRenderer.cpp

//= Dependencies =//
#include "engine/LevelRenderer.hpp"
#include "engine/AssetManager.hpp"
#include <cmath>

namespace engine {

bool LevelRenderer::Prepare(AssetManager& assets, const LdtkLevel& level) {
    bool allLoaded = true;
    for (const LdtkTileLayer& layer : level.tileLayers) {
        if (m_textures.count(layer.tilesetPath)) continue;

        const Texture* tex = assets.GetTexture(layer.tilesetPath);
        if (!tex) {
            SDL_Log("Layer '%s': can't load tileset '%s'",
                    layer.id.c_str(), layer.tilesetPath.c_str());
            allLoaded = false;
            continue;
        }
        m_textures.emplace(layer.tilesetPath, tex);
    }
    return allLoaded;
}

void LevelRenderer::Draw(SDL_Renderer* renderer, const LdtkLevel& level, SDL_FPoint cam,
                         float viewW, float viewH, LayerPass pass) const {
    for (const LdtkTileLayer& layer : level.tileLayers) {
        if (pass == LayerPass::Background && layer.foreground) continue;
        if (pass == LayerPass::Foreground && !layer.foreground) continue;

        const auto held = m_textures.find(layer.tilesetPath);
        if (held == m_textures.end()) continue;
        SDL_Texture* tex = held->second->Get();

        SDL_SetTextureAlphaMod(tex, static_cast<Uint8>(std::lround(layer.opacity * 255.0f)));

        const float ts = static_cast<float>(layer.tileSize);
        for (const LdtkTile& t : layer.tiles) {
            const float sx = std::round(t.pos.x - cam.x);
            const float sy = std::round(t.pos.y - cam.y);
            if (sx + ts <= 0.0f || sy + ts <= 0.0f || sx >= viewW || sy >= viewH) continue;

            const SDL_FRect dst{sx, sy, ts, ts};
            if (t.flip == 0) {
                SDL_RenderTexture(renderer, tex, &t.src, &dst);
            } else {
                const SDL_FlipMode flip = static_cast<SDL_FlipMode>(
                    ((t.flip & 1) ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE) |
                    ((t.flip & 2) ? SDL_FLIP_VERTICAL   : SDL_FLIP_NONE));
                SDL_RenderTextureRotated(renderer, tex, &t.src, &dst, 0.0, nullptr, flip);
            }
        }
        SDL_SetTextureAlphaMod(tex, 255);
    }
}

} //= namespace engine