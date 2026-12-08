#pragma once
//= laz | wishgender
//= Tue, Dec 08, 2026
//= 12:01:47 UTC-05:00
//= engine\include\engine\Animator.hpp

//= Dependencies =//
#include "engine/Atlas.hpp"
#include <cmath>

namespace engine {

class Animator {
    public:
    //= Switching to a different animation restarts it; replaying the current one
    //= is a no-op, so you can call this every tick
    void Play(const Animation* anim, bool loop = true, bool restart = false) {
        if (anim == m_anim && !restart) return;
        m_anim = anim;
        m_loop = loop;
        m_time = 0.0f;
    }

    void Update(double dt) { m_time += static_cast<float>(dt); }

    //= Current atlas frame index, or -1 if nothing is playing.
    int Frame() const {
        if (!m_anim || m_anim->frames.empty()) return -1;

        float t = m_time;
        if (m_loop) {
            if (m_anim->totalDuration > 0.0f) t = std::fmod(t, m_anim->totalDuration);
        } else if (t >= m_anim->totalDuration) {
            return m_anim->frames.back().frame;
        }
        for (const AnimFrame& f : m_anim->frames) {
            if (t < f.duration) return f.frame;
            t -= f.duration;
        }
        return m_anim->frames.back().frame;
    }

    //= true once a non-looping animation has shown its last frame in full.
    bool Finished() const {
        return m_anim && !m_loop && m_time >= m_anim->totalDuration;
    }

private:
    const Animation* m_anim = nullptr;
    bool  m_loop = true;
    float m_time = 0.0f;
};

} //= namespace engine