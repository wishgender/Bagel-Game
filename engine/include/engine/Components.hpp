#pragma once
//= laz | wishgender
//= Sun, Dec 13, 2026
//= 14:54:03 UTC-05:00
//= engine\include\engine\Components.hpp

//= Dependencies =//
#include "engine/Animator.hpp"
#include "engine/Atlas.hpp"
#include <SDL3/SDL.h>
#include <string>

namespace engine {

/**
 * @brief Where an entity is, plus last tick's position for render interpolation.
 *        `pos` is the entity's ANCHOR in level-local pixels: bottom-center ("feet").
 *        Colliders and sprites are placed relative to it.
 * 
 * @invariant (I1) pos and prev are finite with magnitude < 4096 px. Above that, float spacing
 *                 approaches the collision tolerance (1e-3 px); keep entities in level-local
 *                 coordinates and re-base on room transitions rather than using world coordinates.
 *            (I2) prev is the value pos had at the start of the current tick (SnapshotTransforms),
 *                 or equals pos for a fresh or teleported entity.
 */
struct Transform {
    /// Anchor (feet) in level pixels. Finite, magnitude < 4096.
    SDL_FPoint pos{};
    /// pos at the start of the current tick, for interpolation (see SnapshotTransforms).
    SDL_FPoint prev{};

    /**
     * @brief Render-time position blended between ticks.
     * @param[in] alpha Fraction of a tick elapsed, in [0, 1].
     * @return prev + (pos - prev) * alpha, in level pixels.
     * @requires 0 <= alpha <= 1.
     * @ensures  see @return.
     * @invariant preserved (const).
     */
    SDL_FPoint Interpolated(float alpha) const {
        return {prev.x + (pos.x - prev.x) * alpha, prev.y + (pos.y - prev.y) * alpha};
    }

    /**
     * @brief Jumps to p without interpolating across the move (spawns, room entry, respawn).
     * @param[in] p New anchor position in level pixels; finite, magnitude < 4096.
     * @requires p finite, magnitude < 4096.
     * @ensures  pos == prev == p.
     * @invariant establishes I2.
     */
    void Teleport(SDL_FPoint p) { pos = prev = p; }
};

/**
 * @brief Axis-aligned collision box relative to the entity's anchor
 * @invariant local.w > 0 and local.h > 0. local.x and local.y are offsets from the anchor to the box's
 *            top-left, e.g. a 12x14 box standing on the anchor is {-6, -14, 12, 14}.
 */
struct Collider {
    /// Box relative to the anchor, in pixels: x,y = offset to the box's top-left, w,h = size (> 0).
    SDL_FRect local{};
};

/**
 * @brief Draws one atlas frame relative to the entity's anchor.
 * @invariant (I1) atlas is null or points into an Atlas that is still loaded (an AssetManager entry
 *                 not yet unloaded).
 *            (I2) frame is -1 or in [0, atlas->FrameCount()). A sprite with a null atlas or frame -1
 *                 draws nothing.
 *            (I3) origin is the offset from the anchor to the frame's UNTRIMMED top-left, e.g.
 *                 {-16, -32} for a 32x32 frame whose feet sit at bottom-center.
 *            (I4) layer orders drawing: higher layers draw on top; ties break by anchor y (lower on
 *                 screen draws on top), then entity id.
 */
struct Sprite {
    /// Borrowed atlas, or nullptr (draws nothing). Must stay loaded while referenced.
    const Atlas* atlas   = nullptr;
    /// Atlas frame to show, or -1 for none. UpdateAnimators overwrites it for animated entities.
    int          frame   = -1;
    /// Offset in pixels from the anchor to the frame's UNTRIMMED top-left.
    SDL_FPoint   origin{};
    /// Mirror horizontally within the frame.
    bool         flipX   = false;
    /// Hidden sprites are skipped.
    bool         visible = true;
    /// Draw order: higher on top; ties break by anchor y, then entity id.
    int          layer   = 0;
};

/**
 * @brief Links an entity back to the LDtk instance it was spawned from.
 * @invariant iid is the LDtk instance id, unique within the project and stable across edits, so it
 *            is safe as a key for persistent flags (collected items, opened doors). Present only on
 *            entities created by EntityWorld::SpawnLevel
 */
struct LdtkSource {
    /// LDtk instance id; stable across edits (use as a persistence key).
    std::string iid;
    /// LDtk entity type identifier.
    std::string typeId;
    /// Identifier of the level it was spawned from.
    std::string levelId;
};

/**
 * @brief Tag: destroy this entity as the next ReapDead.
 * @invariant empty tag; an entity carrying it is still fully usable until reaped.
 */
struct Dead {};

/**
 * @brief World-space AABB of an entity's collider.
 * @param[in] t Entity transform.
 * @param[in] c Entity collider.
 * @return {t.pos + c.local offset, c.local size}, in level pixels.
 * @requires t and c satisfy their invariants.
 * @ensures  see @return.
 * @invariant pure.
 */
inline SDL_FRect WorldBox(const Transform& t, const Collider& c) {
    return {t.pos.x + c.local.x, t.pos.y + c.local.y, c.local.w, c.local.h};
}

} //= namespace engine