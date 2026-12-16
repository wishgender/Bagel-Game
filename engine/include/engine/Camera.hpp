#pragma once
//= laz | wishgender
//= Tue, Dec 08, 2026
//= 12:08:56 UTC-05:00
//= engine\include\engine\Animator.hpp

//= Dependencies =//
#include <SDL3/SDL.h>
#include <algorithm>
#include <cmath>

namespace engine {

/**
 * @brief 2D camera with smoothed follow, room bounds, and tick interpolation.
 *
 * @invariant (I1) viewW > 0 and viewH > 0 (fixed at construction).
 *            (I2) If bounds are set, both the current and previous positions lie inside them
 *                 (axes where the room is smaller than the view are centered on the room).
 *            (I3) Positions are the camera's top-left in world pixels.
 */
class Camera {
public:
    /**
     * @brief Creates a camera with no bounds at (0,0).
     * @param[in] viewW,viewH View size in pixels; match AppConfig::logicalWidth/Height. Must be > 0.
     * @requires viewW > 0, viewH > 0.
     * @ensures  view size stored; position (0,0); no bounds.
     * @invariant establishes I1-I3.
     */
    Camera(float viewW, float viewH) : m_viewW(viewW), m_viewH(viewH) {}

    /**
     * @brief Confines the camera to a room.
     * @param[in] bounds Room rectangle in level pixels. Both dimensions must be > 0. Axes where the room
     *                   is smaller than the view are centered on the room.
     * @requires bounds.w > 0 and bounds.h > 0.
     * @ensures  bounds stored; current position clamped into them; previous position set equal to it, so
     *           no interpolation blends across the change.
     * @invariant establishes I2.
     */
    void SetBounds(SDL_FRect bounds) {
        m_bounds = bounds; 
        m_hasBounds = true;
        Clamp();
        m_prev = m_pos;
    }

    /**
     * @brief Centers on a target instantly (room entry, spawn).
     * @param[in] tx,ty World point to center on, in level pixels. Finite.
     * @requires tx, ty finite.
     * @ensures  view centered on (tx, ty), clamped to bounds if set; previous == current, so
     *           Interpolated() returns the position for every alpha.
     * @invariant preserves I2.
     */
    void SnapTo(float tx, float ty) {
        m_pos = {tx - m_viewW * 0.5f, ty - m_viewH * 0.5f};
        Clamp();
        m_prev = m_pos;
    }

    /**
     * @brief Eases toward a target; call once per fixed tick.
     * @param[in] tx,ty  World point to center on, in level pixels. Finite.
     * @param[in] dt     Tick length in seconds; >= 0.
     * @param[in] speed  Responsiveness in 1/seconds; >= 0. Each tick closes a fraction 1 - exp(-speed * dt)
     *                   of the remaining distance (8 reaches ~90% in about 0.29 s). 0 freezes the camera.
     * @requires tx, ty finite; dt >= 0; speed >= 0.
     * @ensures  previous := old current; each axis eases toward the centered target (frame-rate
     *           independent), then is clamped. dt == 0 or speed == 0 leaves the position unchanged.
     * @invariant preserves I2.
     */
    void Follow(float tx, float ty, double dt, float speed = 8.0f) {
        m_prev = m_pos;
        const float k = 1.0f - std::exp(-speed * static_cast<float>(dt));
        m_pos.x += (tx - m_viewW * 0.5f - m_pos.x) * k;
        m_pos.y += (ty - m_viewH * 0.5f - m_pos.y) * k;
        Clamp();
    }

    /**
     * @brief Render-time camera top-left, blended between ticks.
     * @param[in] alpha Fraction of a tick elapsed, in [0, 1] (the alpha given to Game::Render).
     * @return camera top-left in level pixels. Deliberately NOT rounded: Atlas::Draw rounds (world - camera),
     *         which keeps sprites and tiles locked together.
     * @requires 0 <= alpha <= 1.
     * @ensures  returns previous + (current - previous) * alpha.
     * @invariant preserved (const).
     */
    SDL_FPoint Interpolated(double alpha) const {
        const float a = static_cast<float>(alpha);
        return {m_prev.x + (m_pos.x - m_prev.x) * a,
                m_prev.y + (m_pos.y - m_prev.y) * a};
    }

    /** @brief View width. @return the width in pixels; > 0 and constant. @requires none. @ensures see @return. @invariant preserved (const). */
    float ViewW() const { return m_viewW; }
    
    /** @brief View height. @return the height in pixels; > 0 and constant. @requires none. @ensures see @return. @invariant preserved (const). */
    float ViewH() const { return m_viewH; }

private:

    /**
     * @brief Pulls m_pos into the bounds, or centers it on axes where the room is smaller than the view.
     * @requires none.
     * @ensures  no-op without bounds; otherwise m_pos satisfies I2.
     * @invariant establishes I2 for m_pos (m_prev is the caller's responsibility).
     */
    void Clamp() {
        if (!m_hasBounds) return;
        auto axis = [](float& p, float lo, float size, float view) {
            const float hi = lo + size - view;
            p = (hi < lo) ? lo + (size - view) * 0.5f //= room smaller than view: center
                          : std::clamp(p, lo, hi);
        };
        axis(m_pos.x, m_bounds.x, m_bounds.w, m_viewW);
        axis(m_pos.y, m_bounds.y, m_bounds.h, m_viewH);
    }

    float m_viewW, m_viewH;
    SDL_FPoint m_pos{0, 0}, m_prev{0, 0};
    SDL_FRect  m_bounds{};
    bool m_hasBounds = false;
};
} //= namespace engine