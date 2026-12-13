//= laz | wishgender
//= Sat, Dec 05, 2026
//= 17:19:57 UTC-05:00
//= game\src\main.cpp

//= Dependencies =//
#include <SDL3/SDL_main.h>
#include <cmath>
#include "engine/App.hpp"
#include "engine/AssetManager.hpp"
#include "engine/Camera.hpp"
#include "engine/Collision.hpp"
#include "engine/LevelRenderer.hpp"

static std::string AssetPath(const char* name) {
    return std::string(SDL_GetBasePath()) + "assets/" + name;
}

/**
 * @brief Manual test harness: a free-moving box in an LDtk level.
 * @invariant After a successful OnInit, m_world and m_level are non-null and points into the
 *            AssetManager's storage (valid until App destroys it after OnShutdown); m_levelRenderer
 *            has been Prepared for that level.
 */
class TestGame : public engine::Game {
public:
    /** @brief Loads the world, spawns the box, prepares tilesets. @requires Game::OnInit's. @ensures true if world.ldtk loaded and Level_0 exists; missing tilesets are logged, not fatal; nothing to release on failure. @invariant establishes the class invariant. */
    bool OnInit(SDL_Renderer* r, engine::AssetManager& assets) override {
        m_world = assets.GetWorld("bagel-game.ldtk");
        if (!m_world) return false;
        m_level = m_world->Find("Level_0"); //= level's name in LDtk
        if (!m_level) return false;

        m_box = {32, 32, 12, 14}; //= collider size in pixels
        for (const auto& e : m_level->entities) {
            if (e.id == "PlayerStart") { //= box's bottom-center goes at the entity position
                m_box.x = e.pos.x - m_box.w * 0.5f;
                m_box.y = e.pos.y - m_box.h;
            }
        }
        if (engine::OverlapsSolid(m_level->collision, m_box))
            SDL_Log("Warning: spawn position is inside a solid tile");
        
        m_prev = {m_box.x, m_box.y};
        m_camera.SetBounds({0, 0, m_level->size.x, m_level->size.y});
        m_camera.SnapTo(m_box.x + m_box.w * 0.5f, m_box.y + m_box.h * 0.5f);

        m_levelRenderer.Prepare(assets, *m_level);
        return true;
    }

    /** @brief Moves the box with tile collision; Esc toggles the collision overlay. @requires Game::Update. @ensures box moved and camera eased toward it. @invariant m_level unchanged. */
    void Update(double dt, engine::Input& in) override {
        using engine::Action;
        //= save last tick's state for interpolation
        m_prev = {m_box.x, m_box.y};

        const float speed = 90.0f * static_cast<float>(dt);
        const SDL_FPoint delta{in.Axis(Action::Left, Action::Right) * speed,
                               in.Axis(Action::Up, Action::Down) * speed};
        m_hit = engine::MoveAndCollide(m_level->collision, m_box, delta,
                                       /*dropThrough=*/in.Down(Action::Attack));

        m_camera.Follow(m_box.x + m_box.w * 0.5f, m_box.y + m_box.h * 0.5f, dt);
        if (in.Pressed(Action::Pause)) m_showCollision = !m_showCollision;
    }

    /** @brief Draws background tiles, the box, foreground tiles, then the overlay. @requires Game::Render. @ensures presents exactly once. @invariant game state unchanged. */
    void Render(SDL_Renderer* r, double alpha) override {
        SDL_SetRenderDrawColor(r, 20, 20, 30, 255);
        SDL_RenderClear(r);

        //= blend between previous and current tick positions
        const SDL_FPoint cam = m_camera.Interpolated(alpha);
        const float a = static_cast<float>(alpha);
        const SDL_FPoint p{m_prev.x + (m_box.x - m_prev.x) * a,
                           m_prev.y + (m_box.y - m_prev.y) * a};
        const float vw = m_camera.ViewW(), vh = m_camera.ViewH();

        m_levelRenderer.Draw(r, *m_level, cam, vw, vh, engine::LayerPass::Background);
        
        if (m_hit.Any()) SDL_SetRenderDrawColor(r, 240, 90, 80, 255);
        else             SDL_SetRenderDrawColor(r, 240, 200, 80, 255);
        const SDL_FRect rect {std::round(p.x - cam.x), std::round(p.y - cam.y), m_box.w, m_box.h};
        SDL_RenderFillRect(r, &rect);

        m_levelRenderer.Draw(r, *m_level, cam, vw, vh, engine::LayerPass::Foreground);
        if (m_showCollision) m_level->collision.DebugDraw(r, cam, vw, vh);

        SDL_RenderPresent(r);
    }

private:
    const engine::LdtkWorld* m_world = nullptr;
    const engine::LdtkLevel* m_level = nullptr;
    engine::LevelRenderer m_levelRenderer;
    bool m_showCollision = true;

    SDL_FRect m_box{};
    SDL_FPoint m_prev{};
    engine::MoveResult m_hit;
    engine::Camera m_camera{480, 270}; //= matches the logical resolution
};

/** @brief Program entry. @requires none. @ensures returns App::Run's result (0 on clean quit, 1 on startup failure). @invariant none. */
int main(int, char**) {
    engine::App app({.title = "Bagel Game"});
    TestGame game;
    return app.Run(game);
}