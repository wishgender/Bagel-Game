#pragma once
//= laz | wishgender
//= Mon, Dec 14, 2026
//= 09:47 UTC-05:00
//= engine\include\engine\DebugUI.hpp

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
 */
} //= namespace engine