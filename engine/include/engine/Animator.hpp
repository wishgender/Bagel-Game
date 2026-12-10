#pragma once
//= laz | wishgender
//= Tue, Dec 08, 2026
//= 12:01:47 UTC-05:00
//= engine\include\engine\Animator.hpp

//= Dependencies =//
#include "engine/Atlas.hpp"
#include <cmath>

namespace engine {

/**
 * @brief Plays one Animation by elapsed time. Advanced from the fixed Update so timing is deterministic.
 *
 * @invariant (I1) time >= 0.
 *            (I2) The Animation pointer is null or points into an Atlas that is neither reloaded,
 *                 reset, nor destroyed while this Animator uses it.
 *            (I3) Frame() == -1 iff nothing is playing; otherwise it is a valid frame of that Atlas.
 */
class Animator {
    public:
    /**
     * @brief Selects what to play.
     * @requires anim is null or satisfies I2. dt-independent.
     * @ensures  If anim differs from the current one, or restart is true: it becomes current, `loop`
     *           is stored, and time resets to 0. Otherwise nothing changes (including `loop`), so
     *           it is safe to call every tick. Play(nullptr) stops playback.
     * @invariant preserves I1-I3.
     */
    void Play(const Animation* anim, bool loop = true, bool restart = false) {
        if (anim == m_anim && !restart) return;
        m_anim = anim;
        m_loop = loop;
        m_time = 0.0f;
    }

    /** @brief Advances time. @requires dt >= 0 and finite. @ensures elapsed time grows by dt; the selected animation is unchanged. @invariant preserves I1-I3. */
    void Update(double dt) { m_time += static_cast<float>(dt); }

    /**
     * @brief Current atlas frame index.
     * @requires I2.
     * @ensures  -1 iff nothing is playing. Looping: the frame at (time mod totalDuration).
     *           Non-looping: the frame at time, holding the last frame once time >= totalDuration.
     * @invariant preserved (const).
     */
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

    /** @brief Has a one-shot finished? @requires I2. @ensures true iff an animation is selected, is non-looping, and its full duration has elapsed; always false for looping or nothing. @invariant preserved (const). */
    bool Finished() const {
        return m_anim && !m_loop && m_time >= m_anim->totalDuration;
    }

private:
    const Animation* m_anim = nullptr;
    bool  m_loop = true;
    float m_time = 0.0f;
};

} //= namespace engine