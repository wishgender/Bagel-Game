#pragma once
//= laz | wishgender
//= Thu, Dec 10, 2026
//= 13:25:40 UTC-05:00
//= engine\include\engine\LevelRenderer.hpp

//= Dependencies =//
#include "engine/Ldtk.hpp"
#include <string>
#include <unordered_map>

namespace engine {

class AssetManager;
class Texture;

/** Which tile layers LevelRenderer::Draw renders */
enum class LayerPass {
    Background, //= layers below the entity layer
    Foreground, //= layers above the entity layer
    All
};

/**
 * @brief Draws the tile layers of LdtkLevels using tileset textures borrowed from an AssetManager
 * 
 * @invariant (I1) Every stored Texture pointer is non-null, was obtained from an AssetManager via
 *                 Prepare, and is keyed by the tileset path of the layer that needs it.
 *            (I2) The pointers stay valid only while the AssetManager keeps those textures: call
 *                 Reset() before UnloadTexture/Clear touches them.
 *            (I3) Draw never loads and never fails: layers whose tileset was not prepared are skipped.
 *            Main thread only.
 */
class LevelRenderer {
public:
    /**
     * @brief Fetches every tileset the level's tile layers need.
     * @requires `assets` is live; level's tileset paths name readable images (failures are logged).
     * @ensures  Returns true <=> every tile layer's tileset is held on return. Already-held paths
     *           are not fetched again; entries from earlier levels are kept. On false, Draw skips
     *           the layers whose tileset failed.
     * @invariant preserves I1.
     */
    bool Prepare(AssetManager& assets, const LdtkLevel& level);

    /**
     * @brief Draws a level's tile layers, bottom to top.
     * @requires renderer is the one the AssetManager was created with; camera is the view's top-left
     *           in level pixels (typically Camera::Interpolated); viewW, viewH >= 0; I2 holds.
     * @ensures  Every tile of each selected layer whose pixel-rounded rect intersects the view is drawn,
     *           in layer order then stacking order, with the layer's opacity. Positions are rounded to 
     *           whole pixels, so adjacent tiles never gap or overlap. Each touched tileset's alpha 
     *           modulation is restored to 255 on return. Cost is linear in the tile count of the 
     *           selected layers.
     * @invariant held pointers unchanged (const).
     */
    void Draw(SDL_Renderer* renderer, const LdtkLevel& level, SDL_FPoint camera,
              float viewW, float viewH, LayerPass pass = LayerPass::All) const;
    
    /**
     * @brief Forgets all borrowed textures (does not destroy them).
     * @requires none.
     * @ensures  no pointers held; idempotent.
     * @invariant establishes I1 trivially.
     */
    void Reset() { m_textures.clear(); };

private:
    std::unordered_map<std::string, const Texture*> m_textures;
};

} //= namespace engine