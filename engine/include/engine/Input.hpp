#pragma once
//= laz | wishgender
//= Sat, Dec 05, 2026
//= 17:32:26 UTC-05:00
//= engine\include\engine\Input.hpp

//= Dependencies =//
#include <SDL3/SDL.h>
#include <array>
#include <vector>

namespace engine {

/**
 * @brief Logical actions the game reads instead of raw keys and buttons.
 * @note  The four directions also fold in the gamepad's left stick. `Count` is a sizing sentinel:
 *        passing it to any Input function is a bug.
 */
enum class Action : int {
    Left, Right, Up, Down, 
    Jump, Attack, Dash, 
    Pause, Count
};

/** @brief Number of real actions (excludes the Count sentinel); use it to size per-action arrays. */
constexpr int kActionCount = static_cast<int>(Action::Count);

/**
 * @brief Maps keyboard and one gamepad onto Actions, with per-tick edge detection and press buffering.
 *
 * Per frame: OnEvent for each event; around each fixed update: BeginTick, game queries, EndTick.
 *
 * @invariant (I1) Queries return the snapshot from the most recent BeginTick (all false/0
 *                 before the first), regardless of events received since.
 *            (I2) Pressed(a) implies Down(a); Released(a) implies !Down(a); never both.
 *            (I3) 0 <= Value(a) <= 1; -1 <= Axis(n, p) <= 1.
 *            (I4) Down(a) holds if Value(a) >= 0.5 OR a press was latched since the previous tick,
 *                 so a tap shorter than one tick still reads Down and Pressed for exactly one tick
 *                 (Value may stay 0 for such a tap).
 *            (I5) Every scancode stored in a binding is in (0, SDL_SCANCODE_COUNT).
 *            (I6) The held gamepad is null or open; at most one is held.
 *            Main thread only.
 */
class Input {
public:
/**
     * @brief Installs the default bindings.
     * @requires none (SDL need not be initialized yet).
     * @ensures  all queries false/0; keys A/D/W/S + arrows, Space/K jump, J/X attack, L/LShift dash, Esc
     *           pause, plus matching gamepad buttons; no gamepad is held until the first
     *           SDL_EVENT_GAMEPAD_ADDED reaches OnEvent.
     * @invariant establishes I1-I6.
     * @note     Gamepad buttons are positional: SOUTH is A on Xbox and Cross on PlayStation.
     */
    Input();

    /**
     * @brief Closes the gamepad if still open.
     * @requires if a gamepad is held, SDL has not been shut down (call Shutdown() first otherwise).
     * @ensures  no gamepad open.
     * @invariant n/a (object ceases to exist).
     */
    ~Input() { Shutdown(); }
    Input(const Input&) = delete;
    Input& operator=(const Input&) = delete;

    //===== Engine-facing (called by App) =====//

    /**
     * @brief Feeds one SDL event into the raw state.
     * @param[in] e Event from SDL_PollEvent. Not retained. Handled: key down/up, gamepad button down,
     *              gamepad added/removed, window focus lost. Anything else is ignored.
     * @requires none (any event is accepted).
     * @ensures  raw key state updated; presses of bound keys/buttons latched (key repeats ignored);
     *           hot-plug handled; focus loss releases all keys. Snapshot queries do NOT change until
     *           the next BeginTick.
     * @invariant preserves I1-I6.
     * @note     Safe to call many times per frame, before the ticks that will observe the result.
     */
    void OnEvent(const SDL_Event& e);

    /**
     * @brief Computes this tick's snapshot from the latest raw state.
     * @requires not already inside a tick (the previous BeginTick was matched by EndTick).
     * @ensures  Down/Pressed/Released/Value reflect keys, pad buttons, the left stick, and latched
     *           presses; a press sets the action's age to 0.
     * @invariant establishes I1-I4 for the new snapshot.
     * @note     Call once per fixed tick, never per rendered frame.
     * @see      EndTick
     */
    void BeginTick();

    /**
     * @brief Closes the tick.
     * @requires matched with the preceding BeginTick.
     * @ensures  latched presses cleared; previous-down saved for edge detection; every press age
     *           increased by one (saturating).
     * @invariant preserves I1-I6.
     */
    void EndTick();

    /**
     * @brief Closes the held gamepad.
     * @requires SDL has not been shut down.
     * @ensures  no gamepad is open; idempotent.
     * @invariant preserves I6.
     */
    void Shutdown();

    //===== Game-facing (valid during Update) =====//
    
    /**
     * @brief Is the action held this tick?
     * @param[in] a Action to query; must not be Action::Count.
     * @return true if held, or if a press was latched this tick (so sub-tick taps still read as down).
     * @requires a != Action::Count.
     * @ensures  see @return.
     * @invariant preserved (const).
     */
    bool Down(Action a) const { return m_down[Idx(a)]; }
    
    /**
     * @brief Did the action go down this tick?
     * @param[in] a Action to query; must not be Action::Count.
     * @return true for exactly one tick per press, even for taps shorter than a tick.
     * @requires a != Action::Count.
     * @ensures  never true together with Released(a) in the same tick.
     * @invariant preserved (const).
     */
    bool Pressed(Action a) const { return m_pressed[Idx(a)]; }
    

    /**
     * @brief Did the action go up this tick?
     * @param[in] a Action to query; must not be Action::Count.
     * @return true for exactly one tick per release.
     * @requires a != Action::Count.
     * @ensures  never true together with Pressed(a) in the same tick.
     * @invariant preserved (const).
     */
    bool Released(Action a) const { return m_released[Idx(a)]; }
    
    /**
     * @brief Analog strength of the action.
     * @param[in] a Action to query; must not be Action::Count.
     * @return a value in [0, 1]: 0 or 1 for keys and buttons, the deadzone-rescaled stick deflection
     *         for the four directions.
     * @requires a != Action::Count.
     * @ensures  0 <= result <= 1.
     * @invariant preserved (const).
     * @note     A press shorter than one tick reads Down/Pressed but may leave Value at 0.
     */
    float Value(Action a) const { return m_value[Idx(a)]; } //= 0..1, analog-aware
    
    /**
     * @brief Signed axis built from two opposing actions.
     * @param[in] neg Action that pushes the result toward -1 (e.g. Left).
     * @param[in] pos Action that pushes the result toward +1 (e.g. Right).
     * @return clamp(Value(pos) - Value(neg), -1, 1); both held gives 0.
     * @requires neg and pos are not Action::Count.
     * @ensures  -1 <= result <= 1.
     * @invariant preserved (const).
     */
    float Axis(Action neg, Action pos) const; //= -1..1
    

    /**
     * @brief Jump-buffer helper: spends a recent press.
     * @param[in] a           Action to test; must not be Action::Count.
     * @param[in] bufferTicks Window length in TICKS (not seconds); 12 ticks is 100 ms at 120 Hz.
     *                        0 means "pressed this very tick".
     * @return true if `a` was pressed within the last bufferTicks ticks and that press has not been
     *         consumed; the press is then consumed. false otherwise (nothing changes).
     * @requires a != Action::Count; bufferTicks >= 0; called during a tick.
     * @ensures  a second call returns false until the next press.
     * @invariant preserves I1-I6; only the press age of `a` is modified.
     * @note     The window is in ticks, so changing tickRate changes its real-time length.
     */
    bool ConsumePress(Action a, int bufferTicks);

    //===== Rebinding =====//

    /**
     * @brief Removes all key and button bindings for an action.
     * @param[in] a Action to clear; must not be Action::Count.
     * @requires a != Action::Count.
     * @ensures  the action can no longer be triggered until rebound.
     * @invariant preserves I5.
     */
    void ClearBindings(Action a);

    /**
     * @brief Adds a keyboard binding.
     * @param[in] a   Action to bind; must not be Action::Count.
     * @param[in] key Physical-key scancode (layout independent). Out-of-range values are ignored.
     * @requires a != Action::Count.
     * @ensures  key appended (duplicates allowed) iff 0 < key < SDL_SCANCODE_COUNT; takes effect on the
     *           next OnEvent / BeginTick.
     * @invariant preserves I5.
     */
    void BindKey(Action a, SDL_Scancode key);

    /**
     * @brief Adds a gamepad-button binding.
     * @param[in] a      Action to bind; must not be Action::Count.
     * @param[in] button Positional button id (SOUTH, WEST, ...).
     * @requires a != Action::Count.
     * @ensures  button appended (duplicates allowed).
     * @invariant preserved.
     */
    void BindButton(Action a, SDL_GamepadButton button);

private:
    static int Idx(Action a) { return static_cast<int>(a);}
    
    struct Binding {
        std::vector<SDL_Scancode>      keys;
        std::vector<SDL_GamepadButton> buttons;
    };

    /**
     * @brief Opens the first connected gamepad if none is held.
     * @requires the SDL gamepad subsystem is initialized.
     * @ensures  m_pad is non-null iff a pad was available.
     * @invariant preserves I6.
     */
    void OpenFirstGamepad();

    std::array<Binding, kActionCount> m_bindings;
    std::array<bool, SDL_SCANCODE_COUNT> m_keys{}; //= raw key state from events

    std::array<bool, kActionCount> m_latchedPress{}; //= set by events, cleared in EndTick
    std::array<bool, kActionCount> m_down{}, m_prevDown{};
    std::array<bool, kActionCount> m_pressed{}, m_released{};
    std::array<float, kActionCount> m_value{};
    std::array<int, kActionCount> m_sincePress{}; //= ticks since last press, saturating
    
    SDL_Gamepad* m_pad = nullptr;
};
} //= namespace engine