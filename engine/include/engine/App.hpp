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
    std::string title = "Bagel Game";
    int windowWidth = 1280;
    int windowHeight = 720;
    //= internal resolution of the game
    int logicalWidth = 480;
    int logicalHeight = 270;
    //= fixed logic updates per second
    double tickRate = 120.0; 
    //= where relative asset paths resolve; empty = default (see above)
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
    /** @brief Virtual destructor. @requires none. @ensures derived part destroyed. @invariant none (stateless base). */
    virtual ~Game() = default;

    /**
     * @brief One-time setup before any other callback.
     * @requires renderer is non-null; `assets` stays valid until OnShutdown returns (App destroys it
     *           right afterwards, before the renderer).
     * @ensures  (implementer) Returns true <=> the game is ready to run. On false, App aborts WITHOUT
     *           calling OnShutdown. Anything obtained through `assets` is freed by App either way;
     *           raw resources the game created itself must be released before returning false.
     * @invariant none.
     */
    virtual bool OnInit(SDL_Renderer*, AssetManager& assets) { return true; }

    /**
     * @brief Receives every SDL event, after Input::OnEvent has seen it.
     * @requires called only between OnInit and OnShutdown.
     * @ensures  (implementer) retains no pointer into the event beyond the call.
     * @invariant none.
     */
    virtual void OnEvent(const SDL_Event&) {}

    /**
     * @brief One fixed logic step.
     * @requires dt == 1 / AppConfig::tickRate exactly. `input` is valid only during this call
     *           (do not store it). Called 0..(1 + 0.25 * tickRate) times per loop iteration.
     * @ensures  (implementer) advances game state by exactly dt; draws nothing.
     * @invariant input is inside a BeginTick/EndTick pair for the whole call.
     */
    virtual void Update(double dt, Input& input) = 0;
    
    /**
     * @brief Draws one frame.
     * @requires 0 <= alpha < 1 (fraction of a tick elapsed since the last Update); called exactly
     *           once per loop iteration, after that iteration's Update calls.
     * @ensures  (implementer) calls SDL_RenderPresent itself; App does not present.
     * @invariant must not mutate game state that Update owns (interpolate, don't simulate).
     */
    virtual void Render(SDL_Renderer*, double alpha) = 0;

    /**
     * @brief Teardown while the renderer is still alive.
     * @requires called exactly once, <=> OnInit returned true, before the AssetManager and renderer are destroyed.
     * @ensures  (implementer) every raw renderer-bound resource the game created itself is released.
     *           Assets from the AssetManager need no cleanup here; App frees them afterwards.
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
     * @requires cfg satisfies the AppConfig invariant.
     * @ensures  the config is stored unchanged.
     * @invariant establishes the class invariant.
     */
    explicit App(AppConfig cfg) : m_cfg(std::move(cfg)) {}
        
    /**
     * @brief Initializes SDL, runs the game until quit, then shuts SDL down.
     * @requires main thread; SDL is not initialized or used elsewhere; `game` outlives the call.
     * @ensures  Returns 0 <=> init succeeded and the loop ended on SDL_EVENT_QUIT; returns 1 if
     *           SDL init, window, renderer, or Game::OnInit failed. On every return path all SDL
     *           resources created here are released and SDL_Quit has been called.
     *           Frame time is clamped to 0.25 s, so a stall cannot cause unbounded catch-up.
     *           The AssetManager exists exactly from before OnInit until after OnShutdown, and
     *           is destroyed before the renderer.
     * @invariant the config is not modified.
     */
    int Run(Game& game);

private:
    AppConfig m_cfg;
};

} //= namespace engine