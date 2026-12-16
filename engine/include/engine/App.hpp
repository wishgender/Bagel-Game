#pragma once
//= laz | wishgender
//= Sat, Dec 05, 2026
//= 17:02:33 UTC-05:00
//= engine\include\engine\App.hpp

//= Dependencies =//
#include <SDL3/SDL.h>
#include <string>
#include "engine/Input.hpp"

namespace engine {

class AssetManager; //= forward declaration; games include engine/AssetManager.hpp themselves

/**
 * @brief Startup settings for App. Plain data, no behavior.
 *
 * @invariant A usable config has windowWidth, windowHeight, logicalWidth, logicalHeight > 0, and
 *            tickRate finite and > 0. assetRoot is a directory path or empty (empty means
 *            "<executable directory>/assets/"). Nothing enforces this; App::App lists it as a requirement.
 */
struct AppConfig {
    /// Window title text (UTF-8). May be empty.
    std::string title = "Bagel Game";
    /// Initial window client size in pixels; the window stays resizable. Must be > 0.
    int windowWidth = 1280,
        windowHeight = 720;
    /// Internal render resolution in pixels: the size the game draws at, and the camera's view
    /// size. Shown in the window at a whole-number scale when it fits. Must be > 0.    
    int logicalWidth = 480,
        logicalHeight = 270;
    /// Fixed logic updates per second (Hz); each tick lasts 1/tickRate seconds. Finite and > 0.
    double tickRate = 120.0; 
    /// Directory that relative asset paths resolve against. Empty means "<executable dir>/assets/".
    std::string assetRoot;
};

/**
 * @brief Interface the game implements; App::Run drives it.
 *
 * @invariant All callbacks run on the thread that called App::Run. Order within
 *            one run: OnInit, then repeated (OnEvent*, Update*, Render), then
 *            OnShutdown, which is skipped if OnInit returned false.
 */
class Game {
public:
    /**
     * @brief Virtual destructor.
     * @requires none.
     * @ensures  the derived part is destroyed.
     * @invariant none (stateless base).
     * @warning  The Game object usually outlives App::Run, so it is destroyed after the renderer.
     *           Never free SDL resources in a destructor; use OnShutdown.
     */
    virtual ~Game() = default;

    /**
     * @brief One-time setup before any other callback.
     * @param[in]     renderer Live renderer, valid until OnShutdown returns. Textures you create from
     *                         it must be destroyed in OnShutdown.
     * @param[in,out] assets   Asset cache created by App, valid until OnShutdown returns. Pointers it
     *                         hands out stay valid until unloaded or until App destroys it.
     * @return true if the game is ready to run; false aborts startup and App::Run returns 1.
     * @requires renderer is non-null; `assets` stays valid until OnShutdown returns.
     * @ensures  (implementer) Returns true iff ready. On false, App does NOT call OnShutdown. Anything
     *           obtained through `assets` is freed by App either way; raw resources the game created
     *           itself must be released before returning false.
     * @invariant none.
     * @note     Blocking disk I/O is fine here (this is the loading phase).
     */
    virtual bool OnInit(SDL_Renderer*, AssetManager& assets) { return true; }

    /**
     * @brief Receives every SDL event, after Input::OnEvent has seen it.
     * @param[in] e Event from SDL_PollEvent. Valid only for the call; do not keep pointers into it.
     * @requires called only between OnInit and OnShutdown.
     * @ensures  (implementer) retains no pointer into `e`.
     * @invariant none.
     * @note     Key-down and mouse events are withheld while the debug overlay wants them (see
     *           DebugUI::ShouldBlock). Key-up and all other events always arrive.
     */
    virtual void OnEvent(const SDL_Event&) {}

    /**
     * @brief One fixed logic step.
     * @param[in]     dt    Tick length in seconds; always exactly 1 / AppConfig::tickRate.
     * @param[in,out] input Input snapshot for this tick. Valid only during the call; do not store it.
     * @requires called 0..(1 + 0.25 * tickRate) times per loop iteration.
     * @ensures  (implementer) advances game state by exactly dt; draws nothing.
     * @invariant `input` is inside a BeginTick/EndTick pair for the whole call.
     * @note     While the debug overlay is paused this runs only for stepped ticks.
     */
    virtual void Update(double dt, Input& input) = 0;
    
    /**
     * @brief Draws one frame into the logical-resolution target.
     * @param[in] renderer Renderer whose current target is App's off-screen logical-resolution texture.
     * @param[in] alpha    Fraction of a tick elapsed since the last Update, in [0, 1] (exactly 1 while
     *                     paused). Blend previous and current state with it.
     * @requires called once per loop iteration, after that iteration's Update calls.
     * @ensures  (implementer) draws the whole logical frame, clearing it first. Does NOT call
     *           SDL_RenderPresent and does not change the render target, viewport, clip rect, or
     *           render scale; App presents.
     * @invariant must not mutate state that Update owns (interpolate, don't simulate).
     */
    virtual void Render(SDL_Renderer*, double alpha) = 0;

    /**
     * @brief Adds game-specific debug panels.
     * @requires called only while the debug overlay is visible, between ImGui::NewFrame and
     *           ImGui::Render, so ImGui:: calls are valid.
     * @ensures  (implementer) issues only ImGui calls and edits debug-only state; changes simulation
     *           state only through deliberate debug edits.
     * @invariant none.
     */
    virtual void OnDebugUI() {}

    /**
     * @brief Teardown while the renderer is still alive.
     * @requires called exactly once, iff OnInit returned true, before the AssetManager and renderer die.
     * @ensures  (implementer) every raw renderer-bound resource the game created itself is released.
     *           Assets from the AssetManager need no cleanup; App frees them afterwards.
     * @invariant none.
     */
    virtual void OnShutdown() {}
};

/**
 * @brief Owns the SDL window/renderer and runs the fixed-timestep main loop.
 *
 * @invariant The configuration is immutable after construction.
 */    
class App {
public: 
    /**
     * @brief Stores the configuration; touches no SDL state.
     * @param[in] cfg Startup settings, copied.
     * @requires cfg satisfies the AppConfig invariant.
     * @ensures  the config is stored unchanged.
     * @invariant establishes the class invariant.
     */
    explicit App(AppConfig cfg) : m_cfg(std::move(cfg)) {}
        
    /**
     * @brief Initializes SDL, runs the game until quit, then shuts SDL down.
     * @param[in,out] game The game to drive. Must outlive the call.
     * @return 0 if the loop ended on SDL_EVENT_QUIT; 1 if SDL init, window, renderer, render target,
     *         or Game::OnInit failed (the cause is logged with SDL_Log).
     * @requires main thread; SDL is not initialized or used elsewhere.
     * @ensures  On every return path all SDL resources created here are released and SDL_Quit has been
     *           called. The AssetManager and DebugUI exist from before OnInit until after OnShutdown and
     *           are destroyed before the renderer. Each loop iteration: events (debug hotkeys first),
     *           0+ fixed ticks (only stepped ticks while paused), one Game::Render into an off-screen
     *           target that is scaled to the window (whole-number scale when it fits, letterboxed),
     *           optional debug UI on top, and exactly one SDL_RenderPresent. Game::Update always receives
     *           dt == 1/tickRate; the time scale changes how many ticks run, not their length. Frame time
     *           is scaled, then clamped to 0.25 s, so catch-up stays bounded.
     * @invariant the config is not modified.
     * @note     Blocks until the window is closed.
     */
    int Run(Game& game);

private:
    AppConfig m_cfg;
};

} //= namespace engine