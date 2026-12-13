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


} //= namespace engine