//= laz | wishgender
//= Wed, Dec 09, 2026
//= 15:16 UTC-05:00
//= engine\src\world\Collision.cpp

//= Dependencies =//
#include "engine/Collision.hpp"
#include <cmath>

namespace engine {

namespace {

constexpr float kEps   = 1e-3f; //= tolerance for float error at tile edges
constexpr float kProbe = 0.1f;  //= distance used by the Is* probes

/** @brief floor(v / ts) as int. @requires ts > 0; v finite; |v / ts| < INT_MAX. @ensures the largest int <= v / ts. @invariant pure. */
int FloorDiv(float v, float ts) { return static_cast<int>(std::floor(v / ts)); }
/** @brief ceil(v / ts) as int. @requires ts > 0; v finite; |v / ts| < INT_MAX. @ensures the smallest int >= v / ts. @invariant pure. */
int CeilDiv(float v, float ts)  { return static_cast<int>(std::ceil(v / ts)); }

/**
 * @brief X pass of MoveAndCollide.
 * @requires map.TileSize() > 0; box.w > 0, box.h > 0; dx finite.
 * @ensures  dx == 0 -> returns false, box unchanged. Otherwise scans the columns the leading edge
 *           enters, in travel order, against every row the box spans (shrunk by kEps); at the
 *           first column containing a Solid tile it snaps the box flush to that column and returns
 *           true. If none blocks, box.x += dx exactly and false is returned. box.y/w/h unchanged;
 *           OneWay tiles are ignored.
 * @invariant `map` unchanged; no other state.
 */


/**
 * @brief Y pass of MoveAndCollide (also used by the probes).
 * @requires as MoveX, with dy finite.
 * @ensures  As MoveX along Y with rows/columns swapped. Additionally a OneWay tile blocks iff
 *           dy > 0 and !dropThrough (candidate rows start at or below the box's bottom edge, so a
 *           box already overlapping a one-way tile is never snapped up).
 * @invariant `map` unchanged; no other state.
 */
}

} //= namespace engine