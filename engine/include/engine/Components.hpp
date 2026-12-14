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
    SDL_FPoint pos{};
    SDL_FPoint prev{};

    /** @brief Render-time position blended between ticks. @requires 0 <= alpha <= 1. @ensures returns prev + (pos - prev) * alpha. @invariant preserved (const). */
    SDL_FPoint Interpolated(float alpha) const {
        return {prev.x + (pos.x - prev.x) * alpha, prev.y + (pos.y - prev.y) * alpha};
    }

    /** @brief Jumps to p without interpolating across the move (spawns, room entry, respawn). @requires p finite, magnitude < 4096. @ensures pos == prev == p. @invariant establishes I2. */
    void Teleport(SDL_FPoint p) { pos = prev = p; }
};

/**
 * @brief Axis-aligned collision box relative to the entity's anchor
 * @invariant local.w > 0 and local.h > 0. local.x and local.y are offsets from the anchor to the box's
 *            top-left, e.g. a 12x14 box standing on the anchor is {-6, -14, 12, 14}.
 */
struct Collider {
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
    const Atlas* atlas   = nullptr;
    int          frame   = -1;
    SDL_FPoint   origin{};
    bool         flipX   = false;
    bool         visible = true;
    int          layer   = 0;
};

/**
 * @brief Links an entity back to the LDtk instance it was spawned from.
 * @invariant iid is the LDtk instance id, unique within the project and stable across edits, so it
 *            is safe as a key for persistent flags (collected items, opened doors). Present only on
 *            entities created by EntityWorld::SpawnLevel
 */
struct LdtkSource {
    std::string iid;
    std::string typeId;
    std::string levelId;
};

/**
 * @brief Tag: destroy this entity as the next ReapDead.
 * @invariant empty tag; an entity carrying it is still fully usable until reaped.
 */
struct Dead {};

/**
 * @brief World-space AABB of an entity's collider.
 * @requires t and c satisty their invariants.
 * @ensures  returns {t.pos + c.local offset, c.local size}.
 * @invariant pure.
 */
inline SDL_FRect WorldBox(const Transform& t, const Collider& c) {
    return {t.pos.x + c.local.x, t.pos.y + c.local.y, c.local.w, c.local.h};
}

} //= namespace engine