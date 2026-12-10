#pragma once
//= laz | wishgender
//= Thu, Dec 10, 2026
//= 13:25:40 UTC-05:00
//= engine\include\engine\LevelRenderer.hpp

//= Dependencies =//
#include "engine/Ldtk.hpp"
#include "engine/Texture.hpp"
#include <string>
#include <unordered_map>

namespace engine {

/** Which tile layers LevelRenderer::Draw renders */
enum class LayerPass {
    Background, //= layers below the entity layer
    Foreground, //= layers above the entity layer
    All
};

/**
 * @brief Draws the tile layers of LdtkLevels and owns the tileset textures they use.
 *        A stand-in for the asset manager's texture cache. Move-only (owns Textures).
 * 
 * @invariant (I1) Every cached Texture is Valid() and is keyed by the tileset path that loaded it.
 *            (I2) The renderer given to Prepare outlives the cache; call Reset() before destroying it.
 *            (I3) Draw never loads and never fails: layers whose tileset is not cached are skipped.
 *            Main thread only.
 */
class LevelRenderer {
public:
    /**
     * @brief Loads every tileset the level's tile layers need.
     * @requires renderer is live; level's tileset paths name readable images (failures are logged).
     * @ensures  Returns true if every tile layer's tileset is cached on return. Already-cached paths
     *           are not reloaded; textures from earlier levels stay cached. On false, Draw skips the
     *           layers whose tileset failed.
     * @invariant preserves I1-I2
     */
    bool Prepare(SDL_Renderer* renderer, const LdtkLevel& level);

    /**
     * @brief Draws a level's tile layers, bottom to top.
     * @requires renderer is the one passed to Prepare; camera is the view's top-left in level pixels
     *           (typically Camera::Interpolated); viewW, viewH >= 0.
     * @ensures  Every tile of each selected layer whose pixel-rounded rect intersects the view is drawn,
     *           in layer order then stacking order; opacity is applied per layer. Tile positions are
     *           rounded to whole pixels, so adjacent tiles never gap or overlap. Each touched tileset's
     *           alpha modulation is restored to 255 on return. No other state changes.
     *           Cost is linear in the tile count of the selected layers.
     * @invariant cache unchanged (const).
     */
    void Draw(SDL_Renderer* renderer, const LdtkLevel& level, SDL_FPoint camera,
              float viewW, float viewH, LayerPass pass = LayerPass::All) const;
    
    /**
     * @brief Destroys all cached tilesets.
     * @requires the renderer given to Prepare is still alive.
     * @ensures  cache empty; idempotent.
     * @invariant establishes I1 trivially (empty cache).
     */
    void Reset();

private:
    std::unordered_map<std::string, Texture> m_textures;
};

} //= namespace engine