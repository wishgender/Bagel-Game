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
     * @param[in,out] assets Asset cache the textures are borrowed from; must outlive the renderer's use of them.
     * @param[in]     level  Level whose tile layers are inspected.
     * @return true if every tile layer's tileset is held on return; false if any failed (logged), in which
     *         case Draw skips those layers.
     * @requires `assets` is live; level's tileset paths name readable images.
     * @ensures  already-held paths are not fetched again; entries from earlier levels are kept.
     * @invariant preserves I1.
     * @note     May block on disk I/O the first time a tileset is seen; call during loading.
     */
    bool Prepare(AssetManager& assets, const LdtkLevel& level);

    /**
     * @brief Draws a level's tile layers, bottom to top.
     * @param[in] renderer Renderer the AssetManager was created with.
     * @param[in] level    Level to draw.
     * @param[in] camera   View top-left in level pixels (typically Camera::Interpolated).
     * @param[in] viewW,viewH View size in pixels; >= 0.
     * @param[in] pass     Which layers to draw: Background (below entities), Foreground (above), or All.
     * @requires renderer is the AssetManager's; I2 holds.
     * @ensures  every tile of each selected layer whose pixel-rounded rect intersects the view is drawn, in
     *           layer order then stacking order, with the layer's opacity; positions are rounded so tiles
     *           never gap or overlap; each touched tileset's alpha modulation is restored to 255. Never
     *           loads, never fails.
     * @invariant held pointers unchanged (const).
     * @complexity O(tiles in the selected layers).
     */
    void Draw(SDL_Renderer* renderer, const LdtkLevel& level, SDL_FPoint camera,
              float viewW, float viewH, LayerPass pass = LayerPass::All) const;
    
    /**
     * @brief Forgets all borrowed textures (does not destroy them).
     * @requires none.
     * @ensures  no pointers held; idempotent.
     * @invariant establishes I1 trivially.
     * @note     Call before AssetManager::UnloadTexture or Clear touches those textures.
     */
    void Reset() { m_textures.clear(); };

private:
    std::unordered_map<std::string, const Texture*> m_textures;
};

} //= namespace engine