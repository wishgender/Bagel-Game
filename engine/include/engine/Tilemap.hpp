#pragma once
//= laz | wishgender
//= Wed, Dec 09, 2026
//= 10:21 UTC-05:00
//= engine\include\engine\Tilemap.hpp

//= Dependencies =//
#include <SDL3/SDL.h>
#include <cstdint>
#include <vector>

namespace engine {

enum class Tile : std::uint8_t { Empty = 0, Solid = 1, OneWay = 2 };

/**
 * @brief A dense grid of collision tiles in world space (cell (c, r) covers pixels
 *        [c*ts, (c+1)*ts) x [r*ts, (r+1)*ts)).
 *
 * @invariant (I1) tileSize > 0.
 *            (I2) cols >= 0, rows >= 0, and the tile storage holds exactly cols * rows cells.
 *            (I3) Every cell holds a valid Tile.
 *            (I4) Reads outside the grid return the "outside" tile (default Solid); a default-constructed
 *                 map has zero cells, so every query returns the outside tile.
 */
class Tilemap {
public:
    /**
     * @brief Re-dimensions the grid and clears it.
     * @param[in] cols,rows Grid size in tiles; >= 0.
     * @param[in] tileSize  Tile edge in pixels; > 0.
     * @requires cols >= 0, rows >= 0, tileSize > 0.
     * @ensures  dimensions updated; every cell is Empty; the outside tile is unchanged.
     * @invariant establishes I1-I3.
     * @complexity O(cols * rows).
     */
    void Resize(int cols, int rows, int tileSize);
    
    /**
     * @brief Reads a cell.
     * @param[in] col,row Cell coordinates; any value is accepted.
     * @return the stored tile if in range, otherwise the outside tile. Never fails.
     * @requires none.
     * @ensures  see @return.
     * @invariant preserved (const).
     */
    Tile Get(int col, int row) const;

    /**
     * @brief Writes a cell.
     * @param[in] col,row Cell coordinates; out-of-range writes are ignored.
     * @param[in] t       New tile value.
     * @requires none.
     * @ensures  in range: the cell holds t; out of range: no effect.
     * @invariant preserves I1-I3.
     */
    void Set(int col, int row, Tile t);

    /**
     * @brief Sets what lies beyond the edges.
     * @param[in] t Tile returned for every out-of-range read (Solid by default).
     * @requires none.
     * @ensures  later out-of-range reads return t.
     * @invariant preserves I1-I3.
     */
    void SetOutside(Tile t) { m_outside = t; }

    /** @brief Column count. @return >= 0. @requires none. @ensures see @return. @invariant preserved (const). */
    int   Cols()     const { return m_cols; }
    /** @brief Row count. @return >= 0. @requires none. @ensures see @return. @invariant preserved (const). */
    int   Rows()     const { return m_rows; }
    /** @brief Tile edge. @return pixels, > 0. @requires none. @ensures see @return. @invariant preserved (const). */
    int   TileSize() const { return m_tileSize; }
    /** @brief Map width. @return pixels; == Cols() * TileSize(). @requires none. @ensures see @return. @invariant preserved (const). */
    float WidthPx()  const { return static_cast<float>(m_cols * m_tileSize); }
    /** @brief Map height. @return pixels; == Rows() * TileSize(). @requires none. @ensures see @return. @invariant preserved (const). */
    float HeightPx() const { return static_cast<float>(m_rows * m_tileSize); }

    /**
     * @brief Debug view: translucent fill for solid tiles, a top line for one-way tiles.
     * @param[in] renderer Live renderer.
     * @param[in] camera   View top-left in level pixels (typically Camera::Interpolated).
     * @param[in] viewW,viewH View size in pixels; >= 0.
     * @requires renderer is live; viewW, viewH >= 0.
     * @ensures  draws only cells overlapping the view; leaves the blend mode as NONE (not restored to its
     *           previous value) and the draw color unspecified.
     * @invariant map unchanged (const).
     * @complexity O(visible cells).
     */
    void DebugDraw(SDL_Renderer* renderer, SDL_FPoint camera, float viewW, float viewH) const;

private:
    int m_cols = 0, m_rows = 0, m_tileSize = 16;
    Tile m_outside = Tile::Solid;
    std::vector<Tile> m_tiles;
};
} //= namespace engine