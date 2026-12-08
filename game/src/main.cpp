//= laz | wishgender
//= Sat, Dec 05, 2026
//= 17:19:57 UTC-05:00
//= game\src\main.cpp

//= Dependencies =//
#include <SDL3/SDL_main.h>
#include "engine/App.hpp"
#include "engine/Atlas.hpp"
#include "engine/Animator.hpp"
#include "engine/Camera.hpp"

static std::string AssetPath(const char* name) {
    return std::string(SDL_GetBasePath()) + "assets/" + name;
}

class TestGame : public engine::Game {
public:
    bool OnInit(SDL_Renderer* r) override {
        if (!m_atlas.Load(r, AssetPath("bagel.json"))) return false;
        m_idle = m_atlas.FindAnimation("idle");
        m_run  = m_atlas.FindAnimation("run");
        m_anim.Play(m_idle);

        m_camera.SetBounds({0, 0, 1600, 270}); //= a wide room
        m_camera.SnapTo(m_pos.x, m_pos.y);
        return true;
    }

    void Update(double dt, engine::Input& in) override {
        using engine::Action;
        //= save last tick's state for interpolation
        m_prev = m_pos;

        const float dir = in.Axis(Action::Left, Action::Right);
        m_pos.x += dir * 100.0f * static_cast<float>(dt);
        if (dir != 0.0f) m_facingLeft = dir < 0.0f;

        m_anim.Play(dir != 0.0f ? m_run : m_idle);
        m_anim.Update(dt);
        m_camera.Follow(m_pos.x + 16.0f, m_pos.y + 16.0f, dt);
    }

    void Render(SDL_Renderer* r, double alpha) override {
        SDL_SetRenderDrawColor(r, 20, 20, 30, 255);
        SDL_RenderClear(r);

        //= blend between previous and current tick positions
        const SDL_FPoint cam = m_camera.Interpolated(alpha);
        const float a = static_cast<float>(alpha);
        const float x = m_prev.x + (m_pos.x - m_prev.x) * a;
        const float y = m_prev.y + (m_pos.y - m_prev.y) * a;
        
        const int frame = m_anim.Frame();
        if (frame >= 0) {
            m_atlas.Draw(r, frame, x - cam.x, y - cam.y, m_facingLeft);
        }

        SDL_RenderPresent(r);
    }

    void OnShutdown() override { m_atlas.Reset(); } //= textures must die before the renderer

private:
    struct Vec2 {float x = 100, y = 200; };
    Vec2 m_pos, m_prev;
    bool m_facingLeft = false;

    engine::Atlas m_atlas;
    engine::Animator m_anim;
    engine::Camera m_camera{480, 270}; //= matches the logical resolution
    const engine::Animation *m_idle = nullptr, *m_run = nullptr;
};

int main(int, char**) {
    engine::App app({.title = "Bagel Game"});
    TestGame game;
    return app.Run(game);
}