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

/**
 * @brief floor(v / ts) as an int.
 * @param[in] v  Numerator in pixels; finite.
 * @param[in] ts Tile size in pixels; > 0.
 * @return the largest integer <= v / ts.
 * @requires ts > 0; v finite; |v / ts| < INT_MAX.
 * @ensures  see @return.
 * @invariant pure.
 */
int FloorDiv(float v, float ts) { return static_cast<int>(std::floor(v / ts)); }

/** 
 * @brief ceil(v / ts) as an int. 
 * @param[in] v Numerator in pixels; finite. 
 * @param[in] ts Tile size; > 0.
 * @return the smallest integer >= v / ts. 
 * @requires ts > 0; v finite; |v / ts| < INT_MAX. 
 * @ensures see @return. 
 * @invariant pure. 
 */
int CeilDiv(float v, float ts)  { return static_cast<int>(std::ceil(v / ts)); }

/**
 * @brief X pass of MoveAndCollide.
 * @param[in]     map Collision grid.
 * @param[in,out] box Mover AABB; only box.x changes.
 * @param[in]     dx  Distance along X in pixels; finite.
 * @return true iff a Solid tile stopped (or already abutted) the box in the direction of dx.
 * @requires map.TileSize() > 0; box.w > 0, box.h > 0.
 * @ensures  dx == 0 -> false, box unchanged. Otherwise scans the columns the leading edge enters, in
 *           travel order, against every row the box spans (shrunk by 1e-3); at the first column holding
 *           a Solid tile it snaps the box flush and returns true; if none blocks, box.x += dx exactly.
 *           OneWay tiles are ignored.
 * @invariant `map` unchanged; no other state.
 */
bool MoveX(const Tilemap& map, SDL_FRect& box, float dx) {
    if (dx == 0.0f) return false;
    const float ts = static_cast<float>(map.TileSize());

    //= rows the box spans, shrunk by eps so merely touching an edge isn't overlap
    const int row0 = FloorDiv(box.y +kEps, ts);
    const int row1 = CeilDiv(box.y + box.h - kEps, ts) - 1;

    auto columnBlocked = [&](int col) {
        for (int row = row0; row <= row1; ++row)
            if (map.Get(col, row) == Tile::Solid) return true;
        return false;
    };

    if (dx > 0.0f) {
        const float edge = box.x + box.w; //= leading edge
        const int first = CeilDiv(edge -kEps, ts); //= first column fully ahead of us
        const int last = CeilDiv(edge + dx, ts) - 1; //= last column the edge enters
        for (int col = first; col <= last; ++col) {
            if (columnBlocked(col)) {
                box.x = col * ts - box.w;
                return true;
            }
        }
    } else {
        const float edge = box.x;
        const int first = FloorDiv(edge + kEps, ts) -1;
        const int last = FloorDiv(edge + dx, ts);
        for (int col = first; col >= last; --col) {
            if (columnBlocked(col)) {
                box.x = (col + 1) * ts;
                return true;
            }
        }
    }
    box.x += dx;
    return false;
}

/**
 * @brief Y pass of MoveAndCollide (also used by the probes).
 * @param[in]     map         Collision grid.
 * @param[in,out] box         Mover AABB; only box.y changes.
 * @param[in]     dy          Distance along Y in pixels; finite. Positive is down.
 * @param[in]     dropThrough Ignore OneWay tiles.
 * @return true iff a blocking tile stopped (or already abutted) the box in the direction of dy.
 * @requires as MoveX.
 * @ensures  as MoveX along Y. A OneWay tile blocks iff dy > 0 and !dropThrough; candidate rows start at
 *           or below the box's bottom edge, so a box already overlapping a one-way tile is never snapped up.
 * @invariant `map` unchanged; no other state.
 */
bool MoveY(const Tilemap& map, SDL_FRect& box, float dy, bool dropThrough) {
    if (dy == 0.0f) return false;
    const float ts = static_cast<float>(map.TileSize());
    const bool down = dy > 0.0f;

    const int col0 = FloorDiv(box.x + kEps, ts);
    const int col1 = CeilDiv(box.x + box.w - kEps, ts) - 1;

    auto rowBlocked = [&](int row) {
        for (int col = col0; col <= col1; ++col) {
            const Tile t = map.Get(col, row);
            if (t == Tile::Solid) return true;
            //= One-way: only blocks a downward move. Candidate rows always start
            //= at or below our feet, so we never get snapped up from inside one
            if (t == Tile::OneWay && down && !dropThrough) return true;
        }
        return false;
    };

    if (down) {
        const float edge = box.y + box.h;
        const int first = CeilDiv(edge - kEps, ts);
        const int last  = CeilDiv(edge + dy, ts) - 1;
        for (int row = first; row <= last; ++row) {
            if (rowBlocked(row)) {
                box.y = row * ts - box.h;
                return true;
            }
        }
    } else {
        const float edge = box.y;
        const int first = FloorDiv(edge + kEps, ts) -1;
        const int last  = FloorDiv(edge + dy, ts);
        for (int row = first; row >= last; --row) {
            if (rowBlocked(row)) {
                box.y = (row + 1) * ts;
                return true;
            }
        }
    }
    box.y += dy;
    return false;
}

} //= namespace

MoveResult MoveAndCollide(const Tilemap& map, SDL_FRect& box, SDL_FPoint delta, bool dropThrough) {
    MoveResult res;
    if (MoveX(map, box, delta.x)) {
        if (delta.x > 0.0f) res.hitRight = true;
        else res.hitLeft = true;
    }
    if (MoveY(map, box, delta.y, dropThrough)) {
        if (delta.y > 0.0f) res.hitDown = true;
        else res.hitUp = true;
    }
    return res;
}

bool OverlapsSolid(const Tilemap& map, const SDL_FRect& box) {
    const float ts = static_cast<float>(map.TileSize());
    const int c0 = FloorDiv(box.x + kEps, ts);
    const int c1 = CeilDiv(box.x + box.w - kEps, ts) - 1;
    const int r0 = FloorDiv(box.y + kEps, ts);
    const int r1 = CeilDiv(box.y + box.h - kEps, ts) - 1;
    for (int row = r0; row <= r1; ++row) {
        for (int col = c0; col <= c1; ++col) {
            if (map.Get(col, row) == Tile::Solid) return true;
        }
    }
    return false;
}

bool IsOnFloor(const Tilemap& map, const SDL_FRect& box) {
    SDL_FRect probe = box;
    return MoveY(map, probe, kProbe, /*dropThrough=*/false);
}

bool IsTouchingWall(const Tilemap& map, const SDL_FRect& box, int dir) {
    SDL_FRect probe = box;
    return MoveX(map, probe, dir < 0 ? -kProbe : kProbe);
}

} //= namespace engine