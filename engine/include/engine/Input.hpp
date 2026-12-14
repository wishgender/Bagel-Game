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

/** Logical actions the game reads instead of raw keys. `Count` is a sentinel, not a real action. */
enum class Action : int {
    Left, Right, Up, Down, 
    Jump, Attack, Dash, 
    Pause, Count
};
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
     * @ensures  all queries false/0; keys A/D/W/S + arrows, Space/K jump, J/X attack,
     *           L/LShift dash, Esc pause, plus matching gamepad buttons; no gamepad is held until
     *           the first SDL_EVENT_GAMEPAD_ADDED reaches OnEvent.
     * @invariant establishes I1-I6.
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
     * @requires none (any event is accepted; unrelated events are ignored).
     * @ensures  raw key state updated; presses of bound keys/buttons latched; gamepad hot-plug and
     *           window-focus-loss handled (focus loss releases all keys). Snapshot queries do NOT
     *           change until the next BeginTick.
     * @invariant preserves I1-I6.
     */
    void OnEvent(const SDL_Event& e);

    /**
     * @brief Computes this tick's snapshot from the latest raw state.
     * @requires not already inside a tick (the previous BeginTick was matched by EndTick).
     * @ensures  Down/Pressed/Released/Value reflect keys, pad buttons, left stick, and latched
     *           presses; a press sets the action's age to 0.
     * @invariant establishes I1-I4 for the new snapshot.
     */
    void BeginTick();

    /**
     * @brief Closes the tick.
     * @requires matched with the preceding BeginTick.
     * @ensures  latched presses cleared; previous-down state saved for edge detection;
     *           every press age increased by one (saturating).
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
    
    /** @brief Is the action held this tick. @requires a != Action::Count. @ensures true <=> held or latched (see I4). @invariant preserved (const). */
    bool Down(Action a) const { return m_down[Idx(a)]; }
    
    /** @brief Went down this tick. @requires a != Action::Count. @ensures true for exactly one tick per press, even for sub-tick taps. @invariant preserved (const). */
    bool Pressed(Action a) const { return m_pressed[Idx(a)]; }
    
    /** @brief Went up this tick. @requires a != Action::Count. @ensures true for exactly one tick per release. @invariant preserved (const). */
    bool Released(Action a) const { return m_released[Idx(a)]; }
    
    /** @brief Analog strength. @requires a != Action::Count. @ensures result in [0, 1]; digital sources give 0 or 1; stick deadzone is rescaled. @invariant preserved (const). */
    float Value(Action a) const { return m_value[Idx(a)]; } //= 0..1, analog-aware
    
    /**
     * @brief Signed axis from two opposing actions.
     * @requires neg, pos != Action::Count.
     * @ensures  returns clamp(Value(pos) - Value(neg), -1, 1); both held gives 0.
     * @invariant preserved (const).
     */
    float Axis(Action neg, Action pos) const; //= -1..1
    
    /**
     * @brief Jump-buffer helper: spends a recent press.
     * @requires a != Action::Count; bufferTicks >= 0; called during a tick.
     * @ensures  Returns true <=> `a` was pressed within the last bufferTicks ticks (this tick counts
     *           as age 0) and that press has not been consumed. On true the press is consumed, so
     *           repeat calls return false until the next press. On false nothing changes.
     * @invariant preserves I1-I6; only the press age of `a` is modified.
     */
    bool ConsumePress(Action a, int bufferTicks);

    //===== Rebinding =====//

    /** @brief Removes all key and button bindings for an action. @requires a != Action::Count. @ensures the action can no longer be triggered until rebound. @invariant preserves I5. */
    void ClearBindings(Action a);

    /**
     * @brief Adds a keyboard binding.
     * @requires a != Action::Count.
     * @ensures  key appended (duplicates allowed) <=> 0 < key < SDL_SCANCODE_COUNT; otherwise ignored.
     *           Takes effect on the next OnEvent / BeginTick.
     * @invariant preserves I5.
     */
    void BindKey(Action a, SDL_Scancode key);

    /** @brief Adds a gamepad-button binding. @requires a != Action::Count. @ensures button appended (duplicates allowed). @invariant preserved. */
    void BindButton(Action a, SDL_GamepadButton button);

private:
    static int Idx(Action a) { return static_cast<int>(a);}
    
    struct Binding {
        std::vector<SDL_Scancode>      keys;
        std::vector<SDL_GamepadButton> buttons;
    };

    /** @brief Opens the first connected gamepad if none is held. @requires SDL gamepad subsystem initialized. @ensures m_pad is non-null <=> one was available. @invariant preserves I6. */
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