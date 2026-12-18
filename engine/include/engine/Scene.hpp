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
     * @ensures see return.
     * @invariant pure.
     */
    static Transition None() { return {}; }

    /**
     * @brief A symmetric fade through black.
     * @param[in] seconds Length of **EACH** half (out, then in); >= 0. Default 0.25s.
     * @return {seconds, seconds}. 
     * @requires seconds >= 0 and finite.
     * @ensures. see return. The full effect lasts 2 * seconds.
     * @invariant pure.
     */
    static Transition Fade(float seconds = 0.25f) { return {seconds, seconds}; }
};

/**
 * @brief Services every scene may use. Created by SceneGame and passed to each scene callback.
 * 
 * @invariant renderer, assets, and scenes stay valid from the first scene's OnEnter until
 *            SceneGame::OnShutdown returns. All three are borrowed, not owned.
 */
struct SceneContext {
    /**
     * @brief Bundles the services.
     * @param[in]      r Live renderer.
     * @param[in, out] a Asset cache; pointers it hands out follow AssetManager's lifetime rules.
     * @param[in, out] s The stack the scene lives in, used to request scene changes.
     * @requires all three outlive the context's use.
     * @ensures  the members refer to the arguments.
     * @invariant establishes the struct invariant.
     */
    SceneContext(SDL_Renderer* r, AssetManager& a, SceneStack& s) : renderer(r), assets(a), scenes(s) {}

    SDL_Renderer* renderer; ///< Live renderer (draws to App's logical-resolution target during Render).
    AssetManager& assets;   ///< Shared asset cache.
    SceneStack&   scenes;   ///< Request Push/Pop/Replace/Reset here; applied at tick boundaries.
};

/**
 * @brief One screen or layer of the game (title, gameplay, pause menu, ...).
 * 
 * @invariant (I1) A Scene is owned by exactly one SceneStack (or by whomever is about to hand it over).
 *            (I2) Lifecycle: OnEnter (must return true) -> any number of OnPause/OnResume pairs ->
 *                 OnExit -> destruction. No callback runs outside that window. A scene whose OnEnter
 *                 returned false is destroyed WITHOUT OnExit.
 *            (I3) Callbacks never observe the stack changing underneath them: scene-change requests are
 *                 queued and applied between callbacks
 *            Main thread only
 */
class Scene {
public:

};

} //= namespace engine