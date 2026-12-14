#pragma once
//= laz | wishgender
//= Wed, Dec 09, 2026
//= 15:05 UTC-05:00
//= engine\include\engine\Collision.hpp

//= Dependencies =//
#include "engine/Tilemap.hpp"

namespace engine {

/**
 * @brief Which sides a move was stopped on.
 * @invariant a flag is true only if movement was attempted in that direction.
 */
struct MoveResult {
    bool hitLeft = false, hitRight = false, hitUp = false, hitDown = false;

    /** @brief Any side hit? @requires none. @ensures true <=> any flag is set. @invariant preserved (const). */
    bool Any() const { return hitLeft || hitRight || hitDown || hitUp; }
};

/**
 * @brief Moves `box` by `delta`, resolving X first and then Y, sweeping every tile on the path
 *        so fast movement cannot tunnel. One-way tiles block only downward movement from above.
 *
 * @requires map.TileSize() > 0 (guaranteed by Tilemap); box.w > 0, box.h > 0; delta finite;
 *           box not embedded in Solid tiles (overlap above ~1e-3 px is NOT pushed out).
 * @ensures  (1) box.w and box.h are unchanged.
 *           (2) Each axis moves in the direction of delta by an amount in [0, |delta|] (plus at
 *               most ~1e-3 px of snap correction).
 *           (3) If the box overlapped no Solid tile on entry, it overlaps none on exit.
 *           (4) hitRight/hitLeft (hitDown/hitUp) is true <=> delta.x > 0 / < 0 (delta.y > 0 / < 0)
 *               and a Solid tile (or, moving down, a OneWay tile) stopped the box, including when
 *               it was already flush against it (zero displacement). On a hit the box is snapped
 *               exactly to the tile edge.
 *           (5) OneWay tiles affect only downward movement, only when !dropThrough, and only
 *               tiles whose top edge is at or below the box's bottom edge when the Y pass starts.
 * @invariant stateless; `map` is not modified.
 */
MoveResult MoveAndCollide(const Tilemap& map, SDL_FRect& box, SDL_FPoint delta, bool dropThrough = false);

/**
 * @brief Does the box overlap any Solid tile?
 * @requires box.w > 0, box.h > 0.
 * @ensures  true <=> some Solid tile (counting the outside tile beyond the map edges) overlaps the
 *           box by more than ~1e-3 px on both axes; OneWay tiles are ignored.
 * @invariant stateless; map unchanged.
 */
bool OverlapsSolid(const Tilemap& map, const SDL_FRect& box);

/**
 * @brief Is the box standing on something?
 * @requires box.w > 0, box.h > 0.
 * @ensures  true <=> moving the box down by 0.1 px would be blocked by a Solid tile or a OneWay
 *           tile; the box itself is not modified.
 * @invariant stateless; map unchanged.
 */
bool IsOnFloor(const Tilemap& map, const SDL_FRect& box);

/**
 * @brief Is the box touching a wall?
 * @requires box.w > 0, box.h > 0; dir is -1 (left) or +1 (right).
 * @ensures  true <=> moving 0.1 px in that direction would be blocked by a Solid tile; box unchanged.
 * @invariant stateless; map unchanged.
 */
bool IsTouchingWall(const Tilemap& map, const SDL_FRect& box, int dir);

} //= namespace engine