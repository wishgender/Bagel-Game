//= laz | wishgender
//= Sat, Dec 05, 2026
//= 17:44:43 UTC-05:00
//= engine\src\core\Input.cpp

//= Dependencies =//
#include "engine/Input.hpp"
#include <algorithm>
#include <cmath>

namespace engine {
    namespace {
        constexpr int   kNever         = 1 << 30;
        constexpr float kDeadzone      = 0.20f;
        constexpr float kDownThreshold = 0.50f; //= analog value that counts as "down"

        /**
         * @brief Converts a raw stick axis to [-1, 1] with a rescaled deadzone.
         * @param[in] raw Raw axis value from SDL (-32768..32767).
         * @return 0 when |value| < 0.2; otherwise sign-preserving, continuous at the deadzone edge, in [-1, 1].
         * @requires none.
         * @ensures  -1 <= result <= 1.
         * @invariant pure.
         */
        float NormalizeAxis(Sint16 raw) {
            const float v   = raw < 0 ? raw / 32768.0f : raw / 32767.0f;
            const float mag = std::fabs(v);
            if (mag < kDeadzone) return 0.0f;
            const float scaled = (mag - kDeadzone) / (1.0f - kDeadzone);
            return v < 0 ? -scaled : scaled;
        }

        /**
         * @brief Membership test.
         * @param[in] v Container to search.
         * @param[in] x Value to find.
         * @return true iff x is in v.
         * @requires T is equality-comparable.
         * @ensures  v unchanged.
         * @invariant pure.
         * @complexity O(v.size()).
         */
        template <typename T>
        bool Has(const std::vector<T>& v, T x) {
            return std::find(v.begin(), v.end(), x) != v.end();
        }
    } //= namespace

    Input::Input() {
        m_sincePress.fill(kNever);


        auto set = [this](Action a, std::vector<SDL_Scancode> keys, std::vector<SDL_GamepadButton> buttons) {
            m_bindings[Idx(a)] = {std::move(keys), std::move(buttons)};
        };

        //= Button names are positional -- example: SOUTH is A on Xbox, Cross on PlayStation.
        set(Action::Left,   {SDL_SCANCODE_A, SDL_SCANCODE_LEFT},   {SDL_GAMEPAD_BUTTON_DPAD_LEFT});
        set(Action::Right,  {SDL_SCANCODE_D, SDL_SCANCODE_RIGHT},  {SDL_GAMEPAD_BUTTON_DPAD_RIGHT});
        set(Action::Up,     {SDL_SCANCODE_W, SDL_SCANCODE_UP},     {SDL_GAMEPAD_BUTTON_DPAD_UP});
        set(Action::Down,   {SDL_SCANCODE_S, SDL_SCANCODE_DOWN},   {SDL_GAMEPAD_BUTTON_DPAD_DOWN});
        set(Action::Jump,   {SDL_SCANCODE_SPACE, SDL_SCANCODE_K},  {SDL_GAMEPAD_BUTTON_SOUTH});
        set(Action::Attack, {SDL_SCANCODE_J, SDL_SCANCODE_X},      {SDL_GAMEPAD_BUTTON_WEST});
        set(Action::Dash,   {SDL_SCANCODE_L, SDL_SCANCODE_LSHIFT}, {SDL_GAMEPAD_BUTTON_EAST,
                                                                    SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER});
        set(Action::Pause,  {SDL_SCANCODE_ESCAPE},                 {SDL_GAMEPAD_BUTTON_START});
    }

    void Input::OpenFirstGamepad() {
        if (m_pad) return;
        int count = 0;
        SDL_JoystickID* ids = SDL_GetGamepads(&count);
        if (ids && count > 0) m_pad = SDL_OpenGamepad(ids[0]);
        SDL_free(ids);
    }

    void Input::Shutdown() {
        if (m_pad) {
            SDL_CloseGamepad(m_pad);
            m_pad = nullptr;
        }
    }

    void Input::OnEvent(const SDL_Event& e) {
        switch (e.type) {
            case SDL_EVENT_KEY_DOWN:
            if (e.key.repeat) break; //= ignore OS key-repeat
            if (e.key.scancode < SDL_SCANCODE_COUNT) m_keys[e.key.scancode]= true;
            for (int i = 0; i < kActionCount; ++i) {
                if (Has(m_bindings[i].keys, e.key.scancode)) m_latchedPress[i] = true;
            }
            break;

            case SDL_EVENT_KEY_UP:
            if (e.key.scancode < SDL_SCANCODE_COUNT) m_keys[e.key.scancode] = false;
            break;

            case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
            if (m_pad && e.gbutton.which == SDL_GetGamepadID(m_pad)) {
                const auto button = static_cast<SDL_GamepadButton>(e.gbutton.button);
                for (int i = 0; i < kActionCount; ++i) {
                    if (Has(m_bindings[i].buttons, button)) m_latchedPress[i] = true;
                }
            }
            break;

            case SDL_EVENT_GAMEPAD_ADDED:
            OpenFirstGamepad();
            break;

            case SDL_EVENT_GAMEPAD_REMOVED:
            if (m_pad && e.gdevice.which == SDL_GetGamepadID(m_pad)) {
                SDL_CloseGamepad(m_pad);
                m_pad = nullptr;
                OpenFirstGamepad(); //= fall back to another pad if one is plugged in
            }
            break;

            case SDL_EVENT_WINDOW_FOCUS_LOST:
            m_keys.fill(false);
            break;
        }
    }

    void Input::BeginTick() {
        //= 1. gather the raw value of every action from keys and pad buttons.
        for (int i = 0; i < kActionCount; ++i) {
            float v = 0.0f;
            for (SDL_Scancode k : m_bindings[i].keys) {
                if (m_keys[k]) v = 1.0f;
            }
            if (m_pad) {
                for (SDL_GamepadButton b : m_bindings[i].buttons) {
                    if (SDL_GetGamepadButton(m_pad, b)) v = 1.0f;
                }
            }
            m_value[i] = v;
        }

        //= 2. fold in the left stick
        if (m_pad) {
            const float lx = NormalizeAxis(SDL_GetGamepadAxis(m_pad, SDL_GAMEPAD_AXIS_LEFTX));
            const float ly = NormalizeAxis(SDL_GetGamepadAxis(m_pad, SDL_GAMEPAD_AXIS_LEFTY));
            auto fold = [this](Action a, float stick) {
                m_value[Idx(a)] = std::max(m_value[Idx(a)], std::max(stick, 0.0f));
            };

            fold(Action::Left, -lx);
            fold(Action::Right, lx);
            fold(Action::Up,   -ly); //= in SDL, up is negative Y
            fold(Action::Down,  ly);
        }

        //= 3. derive down / edges. a latched press forces "down" true for one tick, 
        //= so a tap shorter than a tick is still seen as a press.
        for (int i = 0; i < kActionCount; ++i) {
            m_down[i]     = m_value[i] >= kDownThreshold || m_latchedPress[i];
            m_pressed[i]  = m_latchedPress[i] || (m_down[i] && !m_prevDown[i]);
            m_released[i] = !m_down[i] && m_prevDown[i];
            if (m_pressed[i]) m_sincePress[i] = 0;
        }
    }

    void Input::EndTick() {
        for (int i = 0; i < kActionCount; ++i) {
            m_prevDown[i]     = m_down[i];
            m_latchedPress[i] = false;
            if (m_sincePress[i] < kNever) ++m_sincePress[i];
        }
    }

    float Input::Axis(Action neg, Action pos) const {
        return std::clamp(Value(pos) - Value(neg), -1.0f, 1.0f);
    }

    bool Input::ConsumePress(Action a, int bufferTicks) {
        if (m_sincePress[Idx(a)] <= bufferTicks) {
            m_sincePress[Idx(a)] = kNever;
            return true;
        }
        return false;
    }

    void Input::ClearBindings(Action a) { m_bindings[Idx(a)] = {}; }

    void Input::BindKey(Action a, SDL_Scancode k) { 
        if (k <= SDL_SCANCODE_UNKNOWN || k >= SDL_SCANCODE_COUNT) return;
        m_bindings[Idx(a)].keys.push_back(k);
    }
    
    void Input::BindButton(Action a, SDL_GamepadButton b) { m_bindings[Idx(a)].buttons.push_back(b);}
} //= namespace engine