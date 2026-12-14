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
#include "engine/EntityWorld.hpp"
#include "engine/LevelRenderer.hpp"
#include "engine/Systems.hpp"

namespace {

/** Game-side tag: the entity the camera follows and the input moves. Invariant: empty tag. */
struct Player{};

} //= namespace

/**
 * @brief Manual test harness: a free-moving player entity in an LDtk level.
 * @invariant After a successful OnInit, m_world and m_level are non-null and point into the
 *            AssetManager's storage (valid until App destroys it after OnShutdown); m_levelRenderer
 *            has been Prepared for that level; the level's entities have been spawned into m_entities.
 */
class TestGame : public engine::Game {
public:
    /** @brief Loads the world, registers spawners, spawns the level. @requires Game::OnInit's. @ensures true if world.ldtk loaded and Level_0 exists; nothing to release on failure. @invariant establishes the class invariant. */
    bool OnInit(SDL_Renderer*, engine::AssetManager& assets) override {
        using namespace engine;

        m_world = assets.GetWorld("bagel-game.ldtk");
        if (!m_world) return false;
        m_level = m_world->Find("Level_0"); //= level's name in LDtk
        if (!m_level) return false;

        m_entities.Register("PlayerStart", [](EntityWorld& w, const LdtkEntity&, SDL_FPoint pos) {
            const entt::entity e = w.Create(pos);
            w.Registry().emplace<Collider>(e, Collider{{-6.0f, -14.0f, 12.0f, 14.0f}});
            w.Registry().emplace<Player>(e);
            return e;
        });

        //= Any LDtk entity named "Dummy" becomes a static box covering its LDtk bounds.
        m_entities.Register("Dummy", [](EntityWorld& w, const LdtkEntity& ent, SDL_FPoint pos) {
            const entt::entity e = w.Create(pos);
            w.Registry().emplace<Collider>(
                e, Collider{{-ent.pivot.x * ent.size.x, -ent.pivot.y * ent.size.y,
                             ent.size.x, ent.size.y}});
            return e;
        });

        m_entities.SpawnLevel(*m_level);

        m_camera.SetBounds({0, 0, m_level->size.x, m_level->size.y});
        m_levelRenderer.Prepare(assets, *m_level);

        //= start the camera on the player
        auto& reg = m_entities.Registry();
        for (const auto [e, t, c] : reg.view<Player, Transform, Collider>().each())
            m_camera.SnapTo(t.pos.x, t.pos.y + c.local.y + c.local.h * 0.5f);
        return true;
    }

    /** @brief One fixed tick: snapshot, move the player with tile collision, animate, reap. Esc toggles the overlay @requires Game::Update. @ensures entity state advanced by dt; camera eased toward the player. @invariant m_level unchanged. */
    void Update(double dt, engine::Input& in) override {
        using namespace engine;

        auto& reg = m_entities.Registry();
        
        SnapshotTransforms(reg);

        const float speed = 90.0f * static_cast<float>(dt);
        const SDL_FPoint delta{in.Axis(Action::Left, Action::Right) * speed,
                               in.Axis(Action::Up, Action::Down) * speed};

        //= empty tags (Player) are not passed to the callback.
        reg.view<Player, Transform, Collider>().each([&](Transform& t, const Collider& c) {
            MoveEntity(m_level->collision, t, c, delta, /*dropThrough=*/in.Down(Action::Attack));
            m_camera.Follow(t.pos.x, t.pos.y + c.local.y + c.local.h * 0.5f, dt);
        });

        UpdateAnimators(reg, dt);
        ReapDead(reg);

        if (in.Pressed(Action::Pause)) m_showCollision = !m_showCollision;
    }

    /** @brief Draws background tiles, sprites, foreground tiles, then debug overlays. @requires Game::Render. @ensures presents exactly once. @invariant game state unchanged. */
    void Render(SDL_Renderer* r, double alpha) override {
        using namespace engine;
        const entt::registry& reg = m_entities.Registry();

        SDL_SetRenderDrawColor(r, 20, 20, 30, 255);
        SDL_RenderClear(r);

        //= blend between previous and current tick positions
        const SDL_FPoint cam = m_camera.Interpolated(alpha);
        const float vw = m_camera.ViewW(), vh = m_camera.ViewH();

        m_levelRenderer.Draw(r, *m_level, cam, vw, vh, engine::LayerPass::Background);
        m_sprites.Draw(reg, r, cam, vw, vh, alpha);
        m_levelRenderer.Draw(r, *m_level, cam, vw, vh, engine::LayerPass::Foreground);

        if (m_showCollision) {
            m_level->collision.DebugDraw(r, cam, vw, vh);
            DrawColliders(reg, r, cam, alpha);
        }
        SDL_RenderPresent(r);
    }

private:
    const engine::LdtkWorld* m_world = nullptr;
    const engine::LdtkLevel* m_level = nullptr;
    engine::EntityWorld      m_entities;
    engine::SpriteRenderer   m_sprites;
    engine::LevelRenderer    m_levelRenderer;
    engine::Camera m_camera{480, 270}; //= matches the logical resolution
    bool m_showCollision = true;
};

/** @brief Program entry. @requires none. @ensures returns App::Run's result (0 on clean quit, 1 on startup failure). @invariant none. */
int main(int, char**) {
    engine::App app({.title = "Bagel Game"});
    TestGame game;
    return app.Run(game);
}