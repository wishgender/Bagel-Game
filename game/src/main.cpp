//= laz | wishgender
//= Sat, Dec 05, 2026
//= 17:19:57 UTC-05:00
//= game\src\main.cpp

//= Dependencies =//
#include <SDL3/SDL_main.h>
#include "engine/App.hpp"

class TestGame : public engine::Game {
    public:
    void Update(double dt, engine::Input& in) override {
        using engine::Action;
        //= save last tick's state for interpolation
        m_prev = m_pos;

        m_pos.x += in.Axis(Action::Left, Action::Right) * 120.0f * float(dt);
        m_pos.y += in.Axis(Action::Up,   Action::Down)  * 120.0f * float(dt);

        const bool* keys = SDL_GetKeyboardState(nullptr);
        const float speed = 120.0f;

        if (keys[SDL_SCANCODE_LEFT]) m_pos.x -= speed * (float)dt;
        if (keys[SDL_SCANCODE_RIGHT]) m_pos.x += speed * (float)dt;
        if (keys[SDL_SCANCODE_UP]) m_pos.y -= speed * (float)dt;
        if (keys[SDL_SCANCODE_DOWN]) m_pos.y += speed * (float)dt;
    }

    void Render(SDL_Renderer* r, double alpha) override {
        SDL_SetRenderDrawColor(r, 20, 20, 30, 255);
        SDL_RenderClear(r);

        //= blend between previous and current tick positions
        const float a = static_cast<float>(alpha);
        SDL_FRect rect {
            m_prev.x + (m_pos.x -m_prev.x) *a,
            m_prev.y + (m_pos.y - m_prev.y) * a,
            16.0f, 16.0f
        };
        SDL_SetRenderDrawColor(r, 240, 200, 80, 255);
        SDL_RenderFillRect(r, &rect);

        SDL_RenderPresent(r);
    }

    private:
    struct Vec2 {float x = 100, y = 100; };
    Vec2 m_pos, m_prev;
};

int main(int, char**) {
    engine::App app({.title = "Bagel Game"});
    TestGame game;
    return app.Run(game);
}