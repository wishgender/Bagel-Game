#pragma once
/**
 * @author laz | wishgender
 * @date Thu, Dec 17, 2026
 *       14:07:53 UTC-05:00
 * @file Scene.hpp
 */

//= Dependencies =//
#include "engine/Input.hpp"
#include <SDL3/SDL.h>

namespace engine {

class AssetManager;
class SceneStack;

/**
 * @brief How a stack change is presented: fade the current screen to black, change scenes, fade back in.
 * 
 * @invariant fadeOut >= 0 and fadeIn >= 0, both finite, in seconds. 0 means that half is instant.
 * @note      Fade lengths are measured in simulation time, so the debug time scale stretches them and pausing freezes them.
 */
struct Transition {
    /// seconds to fade the current screen to black before the change. 0 = no fade-out.
    float fadeOut = 0.0f;
    /// seconds to fade from black after the change. 0 = no fade-in.
    float fadeIn  = 0.0f;

    /**
     * @brief No fade: the change happens at the end of the current tick.
     * @return a transition with both halves 0.
     * @requires none.
     * @ensures see @return.
     * @invariant pure.
     */
    static Transition None() { return {}; }

    /**
     * @brief A symmetric fade through black.
     * @param[in] seconds Length of **EACH** half (out, then in); >= 0. Default 0.25s.
     * @return {seconds, seconds}. 
     * @requires seconds >= 0 and finite.
     * @ensures. see @return. The full effect lasts 2 * seconds.
     * @invariant pure.
     */
    static Transition Fade(float seconds = 0.25f) { return {seconds, seconds}; }
};

/** */

} //= namespace engine