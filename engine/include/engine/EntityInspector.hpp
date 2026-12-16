#pragma once
/**
 * @author laz | wishgender
 * @date Mon, Dec 14, 2026
 *       13:11:35 UTC-05:00
 * @file EntityInspector.hpp
 */

//= Dependencies =//
#include "engine/EntityWorld.hpp"

namespace engine {

/**
 * @brief ImGui panel that lists an EntityWorld's entities and edits the selected one.
 * 
 * @invariant (I1) The selection is entt::null or a handle that may have gone stale; Draw re-validates
 *                 it on every call and never dereferences a stale handle.
 *            (I2) Draws only inside an open ImGui frame (from Game::OnDebugUI).
 */
class EntityInspector {
public:
    /**
     * @brief Draws the "Entities" window.
     * @param[in,out] world Entity world to list and edit. Must be live.
     * @requires called from Game::OnDebugUI (an ImGui frame is open).
     * @ensures  lists every entity that has a Transform (type from LdtkSource, else "(runtime)"); the selected
     *           entity shows Transform, Collider, Sprite, and LdtkSource. Edits apply immediately: position edits
     *           also reset prev, collider width/height stay >= 1, sprite frames stay inside the atlas. "Mark
     *           Dead" adds the Dead tag. Nothing is created or destroyed here.
     * @invariant preserves I1.
     * @complexity O(entities with Transform) per call.
     */
    void Draw(EntityWorld& world);

private:
    entt::entity m_selected = entt::null;
};

} //= namespace engine