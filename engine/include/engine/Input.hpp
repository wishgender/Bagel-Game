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
    enum class Action : int {
        Left, Right, Up, Down, Jump, Attack, Dash, Pause, Count
    };
    constexpr int kActionCount = static_cast<int>(Action::Count);

    class Input {
        public:
        Input();
        ~Input() { Shutdown(); }
        Input(const Input&) = delete;

        //===== Engine-facing (called by App) =====//
        void OnEvent(const SDL_Event& e);
        void BeginTick(); //= before each Update
        void EndTick(); //= after each Update
        void Shutdown(); //= close gamepad; call before SDL_Quit

        //===== Game-facing (valid during Update) =====//
        bool Down(Action a) const { return m_down[Idx(a)]; }
        bool Pressed(Action a) const { return m_pressed[Idx(a)]; } //= edge: this tick only
        bool Released(Action a) const { return m_released[Idx(a)]; } //= edge: this tick only
        float Value(Action a) const { return m_value[Idx(a)]; } //= 0..1, analog-aware
        float Axis(Action neg, Action pos) const; //= -1..1

        //= jump buffering: true if 'a' was pressed within the last bufferTicks ticks,
        //= and consumes that press so it can't trigger twice
        bool ConsumePress(Action a, int bufferTicks);

        //===== Rebinding =====//
        void ClearBindings(Action a);
        void BindKey(Action a, SDL_Scancode key);
        void BindButton(Action a, SDL_GamepadButton button);

        private:
        static int Idx(Action a) { return static_cast<int>(a);}
        
        struct Binding {
            std::vector<SDL_Scancode>      keys;
            std::vector<SDL_GamepadButton> buttons;
        };

        void OpenFirstGamepad();

        std::array<Binding, kActionCount> m_bindings;
        std::array<bool, SDL_SCANCODE_COUNT> m_keys{}; //= raw key state from events

        std::array<bool, kActionCount> m_latchedPress{}; //= set by events, cleared in EndTick
        std::array<bool, kActionCount> m_down{}, m_prevDown{};
        std::array<bool, kActionCount> m_pressed{}, m_released{};
        std::array<float, kActionCount> m_value{};
        std::array<int, kActionCount> m_sincePress{};
        
        SDL_Gamepad* m_pad = nullptr;
    };
} //= namespace engine