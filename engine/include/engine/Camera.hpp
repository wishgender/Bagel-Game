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

class Camera {
public:
    Camera(float viewW, float viewH) : m_viewW(viewW), m_viewH(viewH) {}

    //= room bounds in  world pixels. the camera never shows outside of them.
    void SetBounds(SDL_FRect bounds) { m_bounds = bounds; m_hasBounds = true; }

    //= jump straight to a target (room transitions, spawning)
    void SnapTo(float tx, float ty) {
        m_pos = {tx - m_viewW * 0.5f, ty - m_viewH * 0.5f};
        Clamp();
        m_prev = m_pos;
    }

    //= call once per fixed tick. 'speed' is how snappy the follow is
    //= (higher = tighter); the exponential form is frame-rate independent
    void Follow(float tx, float ty, double dt, float speed = 8.0f) {
        m_prev = m_pos;
        const float k = 1.0f - std::exp(-speed * static_cast<float>(dt));
        m_pos.x += (tx - m_viewW * 0.5f - m_pos.x) * k;
        m_pos.y += (ty - m_viewH * 0.5f - m_pos.y) * k;
        Clamp();
    }

    //= Camera top-left for rendering, interpolated between ticks.
    //= deliberately NOT rounded: Atlas::Draw rounds (world - camera),
    //= which keeps sprites and tiles locked together with no 1px jitter
    SDL_FPoint Interpolated(double alpha) const {
        const float a = static_cast<float>(alpha);
        return {m_prev.x + (m_pos.x - m_prev.x) * a,
                m_prev.y + (m_pos.y - m_prev.y) * a};
    }

    float ViewW() const { return m_viewW; }
    float ViewH() const { return m_viewH; }

private:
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