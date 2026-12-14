#pragma once
/**
 * @author laz | wishgender
 * @date Mon, Dec 14, 2026
 *       09:47 UTC-05:00
 * @file engine\include\engine\DebugUI.hpp
 */

//= Dependencies =//
#include <SDL3/SDL.h>
#include <array>

namespace engine {

class AssetManager;

constexpr float kMinTimeScale    = 0.05f;
constexpr float kMaxTimeScale    = 4.0f;
constexpr int   kMaxPendingSteps = 8;

/**
 * @brief Simulation controls shared between the debug UI and App's main loop.
 * 
 * @invariant kMinTimeScale <= timeScale <= kMaxTimeScale; 0 <= pendingSteps <= kMaxPendingSteps;
 *            pendingSteps is consumed only while paused (App zeroes it whenever it runs unpaused);
 *            visible is true only while the owning DebugUI is Available().
 */
struct DebugState {
    bool  visible      = false; //= overlay shown (F1)
    bool  paused       = false; //= simulation halted (F2)
    int   pendingSteps = 0;     //= ticks to run while paused (F3)
    float timeScale    = 1.0f;  //= real-time multiplier fed to the tick accumulator
};

/**
 * @brief Dear ImGui overlay: engine panels, simulation hotkeys, and a frame for game panels.
 *        Owned by App; destroyed before the renderer.
 * 
 * @invariant (I1) An ImGui context and both backends exist <=> Available
 *            (I2) BeginFrame and EndFrame strictly alternate, and only while Available().
 *            (I3) State() satisfies DebugState's invariant.
 *            (I4) The frame-time history holds the last min(kHistory, recorded) samples in a ring.
 *            (I5) Shutdown (or destruction) happens before the renderer and window are destroyed.
 *            Main thread only.
 */
class DebugUI {
public:
    DebugUI() = default;

    /**
     * @brief Releases ImGui.
     * @requires the renderer given to Init is still alive (I5).
     * @ensures !Available().
     * @invariant n/a (object ceases to exist).
     */
    ~DebugUI() { Shutdown(); }
    DebugUI(const DebugUI&) = delete;
    DebugUI& operator=(const DebugUI&) = delete;

    /**
     * @brief Creates the ImGui context and SDL3 + SDL_Renderer backends.
     * @requires window and renderer are live and outlive this object; the renderer belongs to the window;
     *           not called inside a frame.
     * @ensures  Returns true <=> ready (then Available()); on false nothing is left initialized and the
     *           hotkeys for pause/step/time scale still work. Writes no imgui.ini. Idempotent once Available().
     * @invariant establishes I1 and I3.
     */
    bool Init(SDL_Window* window, SDL_Renderer* renderer);

    /**
     * @brief Tears ImGui down.
     * @requires the renderer is alive; not inside a frame (I2).
     * @ensures  !Available() and State().visible == false; idempotent.
     * @invariant preserves I3.
     */
    void Shutdown();

    /**
     * @brief Is the overlay usable?
     * @requires none.
     * @ensures true <=> ImGui is initialized (I1).
     * @invariant preserved (const).
     */
    bool Available() const { return m_available; }

    /**
     * @brief Simulation controls
     * @requires none.
     * @ensures reference valid for this object's lifetime; callers must keep DebugState's invariant.
     * @invariant preserved.
     */
    DebugState& State() { return m_state; }

    /**
     * @brief Handles hotkeys and forwards the event to ImGui.
     * @requires none (any event).
     * @ensures  F1 toggles visibility (only if Available(); ignores key repeat); F2 toggles pause and
     *           clears pending steps (ignores repeat); F3 while paused adds one step, capped at
     *           kMaxPendingSteps (repeat allowed). The event reaches ImGui only while visible.
     * @invariant establishes I3.
     */
    void ProcessEvent(const SDL_Event& e);

    /**
     * @brief Should the game and Input NOT see this event?
     * @requires none.
     * @ensures  True only while the overlay is visible and ImGui wants the device: key-down and text
     *           events when it wants the keyboard; mouse motion, buttons, and wheel when it wants the
     *           mouse. Key-up and every other event always pass (false), so keys cannot stick.
     * @invariant preserved (const).
     */
    bool ShouldBlock(const SDL_Event& e) const;

    /**
     * @brief Logs one rendered frame for the stats panel.
     * @requires frameMs >= 0 (real, unscaled, unclamped wall time); ticks >= 0.
     * @ensures  the sample is appended to the history (the oldest is dropped when full); ticks is
     *           remembered as "last frame"
     * @invariant preserves I4.
     */
    void RecordFrame(double frameMs, int ticks);

    /**
     * @brief Starts an ImGui frame.
     * @requires Available(); the previous frame was closed with EndFrame (I2).
     * @ensures  ImGui:: calls are valid until EndFrame.
     * @invariant establishes the open-frame half of I2.
     */
    void BeginFrame();

    /**
     * @brief Draws the built-in "Engine" window (time controls, frame stats, asset counts).
     * @requires inside a frame (after BeginFrame); `assets` is live.
     * @ensures  widgets may modify State().paused, pendingSteps, and timeScale within their invariants.
     * @invariant preserves I3.
     */
    void DrawPanels(const AssetManager& assets);

    /**
     * @brief Renders and closes the frame.
     * @requires a frame is open; `renderer` is the one given to Init and is currently drawing to the
     *           window (no render target set), with no logical presentation active.
     * @ensures  ImGui's draw data is drawn on top of the current contents; no frame is open afterwards.
     * @invariant establishes the closed-frame half of I2.
     */
    void EndFrame(SDL_Renderer* renderer);

private:
    static constexpr int kHistory = 120;

    bool       m_available = false;
    DebugState m_state;

    std::array<float, kHistory> m_frameMs{};
    int m_head      = 0; //= next write index
    int m_samples   = 0; //= valid samples, <= kHistory
    int m_lastTicks = 0;
};
} //= namespace engine