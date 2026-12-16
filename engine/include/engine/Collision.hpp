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
    /// Stopped while moving left / right / up / down. True even when the box was already flush with
    /// the obstacle (zero displacement), so "hitDown every tick" means "standing on something".
    bool hitLeft = false, hitRight = false, hitUp = false, hitDown = false;

    /** @brief Any side hit? @return true <=> any flag is set. @requires none. @ensures see @return. @invariant preserved (const). */
    bool Any() const { return hitLeft || hitRight || hitDown || hitUp; }
};

/**
 * @brief Moves `box` by `delta`, resolving X first and then Y, sweeping every tile on the path so fast
 *        movement cannot tunnel. One-way tiles block only downward movement from above.
 * @param[in]     map         Collision grid.
 * @param[in,out] box         The mover's AABB in level pixels (x,y = top-left, w,h = size); position is
 *                            updated, size is never changed.
 * @param[in]     delta       Distance to move this call in pixels (x then y). Finite.
 * @param[in]     dropThrough If true, one-way tiles are ignored (drop-down platforms).
 * @return which sides stopped the move (see MoveResult).
 * @requires map.TileSize() > 0; box.w > 0, box.h > 0; delta finite; box not embedded in Solid tiles
 *           (overlap above ~1e-3 px is NOT pushed out).
 * @ensures  (1) box.w/box.h unchanged. (2) Each axis moves in the direction of delta by [0, |delta|]
 *           (plus at most ~1e-3 px of snap correction). (3) If the box overlapped no Solid tile on
 *           entry, it overlaps none on exit. (4) hitRight/hitLeft (hitDown/hitUp) is true iff delta.x > 0
 *           / < 0 (delta.y > 0 / < 0) and a Solid tile (or, moving down, a OneWay tile) stopped the box;
 *           on a hit the box is snapped exactly to the tile edge. (5) OneWay tiles affect only downward
 *           movement, only when !dropThrough, and only tiles whose top is at or below the box's bottom
 *           at the start of the Y pass.
 * @invariant stateless; `map` is not modified.
 * @note     Sliding along walls works because X and Y resolve independently.
 * @complexity O(tiles crossed along each axis x tiles spanned across the box).
 */
MoveResult MoveAndCollide(const Tilemap& map, SDL_FRect& box, SDL_FPoint delta, bool dropThrough = false);

/**
 * @brief Does the box overlap any Solid tile?
 * @param[in] map Collision grid.
 * @param[in] box AABB in level pixels.
 * @return true iff some Solid tile (counting the outside tile beyond the map edges) overlaps the box by
 *         more than ~1e-3 px on both axes. OneWay tiles are ignored.
 * @requires box.w > 0, box.h > 0.
 * @ensures  see @return.
 * @invariant stateless; map unchanged.
 * @complexity O(tiles under the box).
 */
bool OverlapsSolid(const Tilemap& map, const SDL_FRect& box);

/**
 * @brief Is the box standing on something?
 * @param[in] map Collision grid.
 * @param[in] box AABB in level pixels; not modified.
 * @return true iff moving the box down by 0.1 px would be blocked by a Solid or OneWay tile.
 * @requires box.w > 0, box.h > 0.
 * @ensures  see @return.
 * @invariant stateless; map unchanged.
 * @note     Never considers drop-through; use MoveAndCollide's flag for that.
 */
bool IsOnFloor(const Tilemap& map, const SDL_FRect& box);

/**
 * @brief Is the box touching a wall?
 * @param[in] map Collision grid.
 * @param[in] box AABB in level pixels; not modified.
 * @param[in] dir -1 for the left side, +1 for the right.
 * @return true iff moving 0.1 px that way would be blocked by a Solid tile.
 * @requires box.w > 0, box.h > 0; dir is -1 or +1.
 * @ensures  see @return.
 * @invariant stateless; map unchanged.
 */
bool IsTouchingWall(const Tilemap& map, const SDL_FRect& box, int dir);

} //= namespace engine