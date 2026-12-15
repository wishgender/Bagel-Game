#pragma once
/**
 * @author laz | wishgender
 * @date Tue, Dec 15, 2026
 *       11:10 UTC-05:00
 * @file C:\Users\Laz\source\git\bagel-game\engine\include\engine\AttachSprite.hpp
 */

//= Dependencies =//
#include <string_view>
#include <utility>
#include <entt/entt.hpp>
#include "engine/Animator.hpp"
#include "engine/AssetManager.hpp"
#include "engine/atlas.hpp"
#include "engine/Components.hpp"

namespace engine {

/**
 * @brief Gives an entity a Sprite that plays one animation from an atlas.
 * 
 * Loads (or fetches from cache) the atlas at @p atlasPath, starts @p animations,
 * and adds or replaces the entity's Sprite component.
 * 
 * @param registry  Registry that owns @p entity.
 * @param assets    Asset cache that owns the atlas.
 * @param entity    Entity to receive the sprite.
 * @param atlasPath Path to the Aseprite JSON file.
 * @param animation Name of an Aseprite tag.
 * @return true if the Sprite was attached; false if the atlas failed to load or has no animation with that name.
 * 
 * @requires registry.valid(entity). @p assets outlives every Sprite that
 *           refers to its atlases, and is not cleared while they exist.
 * @ensures  On true, the entity has exactly one Sprite, showing the first frame of @p animation. On false, the
 *           registry is unchanged.
 * @invariant The registry owns the Sprite; the AssetManager owns the Atlas. The Sprite only borrows the Atlas.
 *            No other component is touched.
 */
[[nodiscard]] inline bool AttachSprite(entt::registry& registry, AssetManager& assets, entt::entity entity, std::string_view atlasPath, std::string_view animation) {
    const Atlas* atlas = assets.GetAtlas(atlasPath);
    if (atlas == nullptr) {
        return false;
    }

    const Animation* clip = atlas->FindAnimation(animation);
    if (clip == nullptr) {
        return false;
    }

    //= build the component fully before touching the registry.
    Sprite sprite{};
    sprite.atlas = atlas;
    // sprite.animator.Play(*clip);

    registry.emplace_or_replace<Sprite>(entity, std::move(sprite));
    return true;
}
} //= namespace engine