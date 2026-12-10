//= laz | wishgender
//= Wed, Dec 09, 2026
//= 10:53 UTC-05:00
//= engine\src\world\Tilemap.cpp

//= Dependencies =//
#include "engine/Tilemap.hpp"
#include <algorithm>
#include <cmath>

namespace engine {

void Tilemap::Resize(int cols, int rows, int tileSize) {
    m_cols = cols;
    m_rows = rows;
    m_tileSize = tileSize;
    m_tiles.assign(static_cast<size_t>(cols) * rows, Tile::Empty);
}

Tile Tilemap::Get(int col, int row) const {
    if (col < 0 || row < 0 || col >= m_cols || row >= m_rows) return m_outside;
    return m_tiles[static_cast<size_t>(row) * m_cols + col];
}

void Tilemap::Set(int col, int row, Tile t) {
    if (col < 0 || row < 0 || col >= m_cols || row >= m_rows) return;
    m_tiles[static_cast<size_t>(row) * m_cols + col] = t;
}

void Tilemap::DebugDraw(SDL_Renderer* renderer, SDL_FPoint cam, float viewW, float viewH) const {
    const float ts = static_cast<float>(m_tileSize);
    const int c0 = std::max(0, static_cast<int>(std::floor(cam.x / ts)));
    const int c1 = std::min(m_cols - 1, static_cast<int>(std::floor((cam.x + viewW) / ts)));
    const int r0 = std::max(0, static_cast<int>(std::floor(cam.y / ts)));
    const int r1 = std::min(m_rows - 1, static_cast<int>(std::floor((cam.y + viewH) / ts)));

    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    for (int row = r0; row <= r1; ++row) {
        for (int col = c0; col <= c1; ++col) {
            const Tile t = Get(col, row);
            if (t == Tile::Empty) continue;

            const float sx = std::round(col * ts - cam.x);
            const float sy = std::round(row * ts - cam.y);
            if (t == Tile::Solid) {
                SDL_SetRenderDrawColor(renderer, 90, 160, 255, 110);
                const SDL_FRect rc {sx, sy, ts, ts};
                SDL_RenderFillRect(renderer, &rc);
            } else {
                SDL_SetRenderDrawColor(renderer, 255, 160, 60, 220);
                const SDL_FRect rc {sx, sy, ts, 2.0f};
                SDL_RenderFillRect(renderer, &rc);
            }
        }
    }
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
}
} //= namespace engine