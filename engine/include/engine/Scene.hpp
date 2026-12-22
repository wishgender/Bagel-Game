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
 * @invariant
 * - **(I1)** A Scene is owned by exactly one SceneStack (or by whomever is about to hand it over).
 * - **(I2)** Lifecycle: OnEnter (must return true) -> any number of OnPause/OnResume pairs ->
 *      OnExit -> destruction. No callback runs outside that window. A scene whose OnEnter
 *      returned false is destroyed WITHOUT OnExit.
 * - **(I3)** Callbacks never observe the stack changing underneath them: scene-change requests are
 *      queued and applied between callbacks
 * Main thread only
 */
class Scene {
public:
    /**
     * @brief virtual destructor
     * @requires none.
     * @ensures  derived part destroyed.
     * @invariant none.
     */
    virtual ~Scene() = default;

    /**
     * @brief Human-readable name for logs and the debug panel.
     * @return a short, static, NUL-terminated string that outlives the scene.
     * @requires none.
     * @ensures  non-null.
     * @invariant preserved (const).
     */
    virtual const char* Name() const = 0;

    /**
     * @brief Should the scene below this one also be drawn?
     * @return true for overlays (pause menu, dialogs); false for full-screen scenes (default).
     * @requires none.
     * @ensures  stable while the scene is on the stack.
     * @invariant preserved (const).
     */
    virtual bool Transparent() const { return false; }

    /**
     * @brief Should the scene below this one keep updating?
     * @return true for non-blocking overlays (a HUD); false to freeze the scene below (default).
     * @requires none.
     * @ensures  stable while the scene is on the stack.
     * @invariant preserved (const).
     */
    virtual bool UpdatesBelow() const { return false; }

    /**
     * @brief Sets the scene up (load assets, spawn entities).
     * @param[in, out] ctx Services; valid for the scene's whole lifetime.
     * @return true if the scene is ready; false cancels the scene change and discards the scene.
     * @requires called once, before the scene joins the stack, while the outgoing scene (if any) is still alive.
     * @ensures  (implementer) on false, release anything acquired; OnExit will NOT be called.
     * @invariant none.
     * @warning Because OnEnter runs BEFORE the outgoing scene's OnExit, do not unload assets in OnExit that
     *          an incoming scene may already have fetched.
     * @note    Blocking disk I/O is fine here (hide it behind a fade).
     */
    virtual bool OnEnter([[maybe_unused]] SceneContext& ctx) { return true; }

    /**
     * @brief Releases scene-owned resources when the scene leaves the stack.
     * @param[in, out] ctx Services.
     * @requires called once, after a successful OnEnter, before destruction.
     * @ensures  (implementer) raw renderer-based resources the scene created itself are released.
     * @invariant none.
     */
    virtual void OnExit([[maybe_unused]] SceneContext& ctx) {}

    /**
     * @brief Another scene was pushed on top of this one
     * @param[in, out] ctx Services.
     * @requires the scene is still on the stack.
     * @ensures  (implementer) optional: silence loops, remember what to restore.
     * @invariant none.
     */
    virtual void OnPause([[maybe_unused]] SceneContext& ctx) {}

    /**
     * @brief The scene above was popped; this scene is on top again.
     * @param[in, out] ctx Services.
     * @requires a matching OnPause happened.
     * @ensures  (implementer) optional: restore what OnPause saved.
     * @invariant none.
     */
    virtual void OnResume([[maybe_unused]] SceneContext& ctx) {}

    /**
     * @brief Receives SDL events (top scene only, and only while no fade is running).
     * @param[in]      e   Event; valid only for the call.
     * @param[in, out] ctx Services.
     * @requires the scene is the top of the stack.
     * @ensures  (implementer) retains no pointer into `e`.
     * @invariant none.
     */
    virtual void OnEvent([[maybe_unused]] const SDL_Event& e, [[maybe_unused]] SceneContext& ctx) {}

    /**
     * @brief One fixed logic step.
     * @param[in]      dt    Tick length in seconds (1 / tickRate).
     * @param[in, out] input This tick's input snapshot; valid only during the call.
     * @param[in, out] ctx   Services; use ctx.scenes to request scene changes.
     * @requires the scene is "live": it is the top scene, or every scene above it returns true from UpdatesBelow;
     *           no fade is running.
     * @ensures  (implementer) advances state by exactly dt; draws nothing.
     * @invariant none.
     */
    virtual void Update(double dt, Input& input, SceneContext& ctx) = 0;

    /**
     * @brief Draws the scene into the logical-resolution target.
     * @param[in]      renderer Renderer targeting App's logical-resolution texture.
     * @param[in]      alpha    Fraction of a tick elapsed, in [0, 1]; exactly 1 if the scene is not being updated
     *                          (frozen under an overlay, or during a fade), so frozen scenes never jitter.
     * @param[in, out] ctx      Services.
     * @requires called once per frame while the scene is visible.
     * @ensures  (implementer) opaque scenes clear the frame first; no SDL_RenderPresent; the render target,
     *           viewport, clip rect, and scale are left as found.
     * @invariant must not mutate simulation state.
     */
    virtual void Render(SDL_Renderer* renderer, double alpha, SceneContext& ctx) = 0;

    /**
     * @brief Adds scene-specific debug panels (top scene only).
     * @param[in, out] ctx Services.
     * @requires an ImGui frame is open.
     * @ensures  (implementer) only ImGui calls and debug-only state.
     * @invariant none.
     */
    virtual void OnDebugUI([[maybe_unused]] SceneContext& ctx) {}
};

} //= namespace engine