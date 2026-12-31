//= laz | wishgender
//= Sat, Dec 05, 2026
//= 17:19:57 UTC-05:00
//= game\src\main.cpp

//= Dependencies =//
#include <SDL3/SDL_main.h>
#include <imgui.h>
#include <cmath>
#include <memory>
#include "engine/App.hpp"
#include "engine/AssetManager.hpp"
#include "engine/Camera.hpp"
#include "engine/EntityInspector.hpp"
#include "engine/EntityWorld.hpp"
#include "engine/LevelRenderer.hpp"
#include "engine/SceneGame.hpp"
#include "engine/SpriteAttach.hpp"
#include "engine/Systems.hpp"

namespace {

/** Game-side tag: the entity the camera follows and the input moves. Invariant: empty tag. */
struct Player{};


// Scene factories, so scenes can create each other without circular class dependencies.
/** @brief Makes the title screen. @return a new scene, never null. @requires none. @ensures see @return. @invariant none. */
std::unique_ptr<engine::Scene> MakeTitle();
/** @brief Makes the gameplay scene. @return a new scene, never null. @requires none. @ensures see @return. @invariant none. */
std::unique_ptr<engine::Scene> MakeGameplay();
/** @brief Makes the pause overlay. @return a new scene, never null. @requires none. @ensures see @return. @invariant none. */
std::unique_ptr<engine::Scene> MakePause();

/**
 * @brief Draws a line of debug-font text horizontally centered in the current render target.
 * @param[in] renderer Live renderer; the draw color sets the text color.
 * @param[in] y        Top of the text in target pixels.
 * @param[in] text     NUL-terminated ASCII string.
 * @requires renderer is live; text is non-null.
 * @ensures  the text is drawn with the current draw color; no other state changes.
 * @invariant none.
 */
void DrawCenteredText(SDL_Renderer* renderer, float y, const char* text) {
    int w = 0, h = 0;
    SDL_GetCurrentRenderOutputSize(renderer, &w, &h);
    const float textW = static_cast<float>(SDL_strlen(text)) * SDL_DEBUG_TEXT_FONT_CHARACTER_SIZE;
    SDL_RenderDebugText(renderer, std::floor((static_cast<float>(w) - textW) * 0.5f), y, text);
}
/**
 * @brief Title screen: Jump starts the game, Esc quits.
 * @invariant m_time >= 0 (drives the blinking prompt).
 */
class TitleScene final : public engine::Scene {
public:
    /** @brief Scene name. @return "Title". @requires none. @ensures see @return. @invariant preserved (const). */
    const char* Name() const override { return "Title"; }

    /**
     * @brief Handles the menu keys.
     * @param[in]     dt  Tick length in seconds.
     * @param[in,out] in  Input snapshot.
     * @param[in,out] ctx Services.
     * @requires Scene::Update's.
     * @ensures  Jump requests a faded Replace with the gameplay scene; Esc requests a faded Pop (empty stack quits).
     * @invariant preserves the class invariant.
     */
    void Update(double dt, engine::Input& in, engine::SceneContext& ctx) override {
        using namespace engine;
        m_time += dt;
        if (in.Pressed(Action::Jump))       ctx.scenes.Replace(MakeGameplay(), Transition::Fade(0.4f));
        else if (in.Pressed(Action::Pause)) ctx.scenes.Pop(Transition::Fade(0.3f));
    }

    /**
     * @brief Draws the title.
     * @param[in] r Renderer targeting the logical-resolution texture.
     * @requires Scene::Render's.
     * @ensures  clears the frame and draws the title and a blinking prompt.
     * @invariant simulation state unchanged.
     */
    void Render(SDL_Renderer* r, double, engine::SceneContext&) override {
        SDL_SetRenderDrawColor(r, 12, 14, 28, 255);
        SDL_RenderClear(r);
        SDL_SetRenderDrawColor(r, 240, 200, 80, 255);
        DrawCenteredText(r, 90.0f, "BAGEL GAME");
        if (std::fmod(m_time, 1.0) < 0.6) {
            SDL_SetRenderDrawColor(r, 200, 200, 210, 255);
            DrawCenteredText(r, 150.0f, "Jump: start    Esc: quit");
        }
    }

private:
    double m_time = 0.0;
};

/** @brief Pause overlay drawn over a frozen gameplay scene. */
class PauseScene final : public engine::Scene {
public:
    /** @brief Scene name. @return "Pause". @requires none. @ensures see @return. @invariant preserved (const). */
    const char* Name() const override { return "Pause"; }
    /** @brief Draw the scene below too. @return true. @requires none. @ensures see @return. @invariant preserved (const). */
    bool Transparent() const override { return true; }

    /**
     * @brief Handles the menu keys.
     * @param[in,out] in  Input snapshot.
     * @param[in,out] ctx Services.
     * @requires Scene::Update's.
     * @ensures  Esc or Jump pops (resumes the game); Attack requests a faded Reset to the title screen.
     * @invariant none.
     */
    void Update(double, engine::Input& in, engine::SceneContext& ctx) override {
        using namespace engine;
        if (in.Pressed(Action::Pause) || in.Pressed(Action::Jump)) ctx.scenes.Pop();
        else if (in.Pressed(Action::Attack)) ctx.scenes.Reset(MakeTitle(), Transition::Fade(0.4f));
    }

    /**
     * @brief Dims the game below and draws the menu text.
     * @param[in] r Renderer targeting the logical-resolution texture.
     * @requires Scene::Render's.
     * @ensures  draws only over the existing frame (no clear); the blend mode is restored.
     * @invariant simulation state unchanged.
     */
    void Render(SDL_Renderer* r, double, engine::SceneContext&) override {
        SDL_BlendMode previous = SDL_BLENDMODE_NONE;
        SDL_GetRenderDrawBlendMode(r, &previous);
        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(r, 0, 0, 0, 150);
        SDL_RenderFillRect(r, nullptr);
        SDL_SetRenderDrawBlendMode(r, previous);

        SDL_SetRenderDrawColor(r, 240, 200, 80, 255);
        DrawCenteredText(r, 100.0f, "PAUSED");
        SDL_SetRenderDrawColor(r, 200, 200, 210, 255);
        DrawCenteredText(r, 130.0f, "Esc/Jump: resume    Attack: quit to title");
    }
};

/**
 * @brief The game itself: the old test harness as a scene (free-moving player in an LDtk level).
 * @invariant After a successful OnEnter, m_world and m_level are non-null and point into the AssetManager's
 *            storage (valid until App destroys it after shutdown); m_levelRenderer has been Prepared for that
 *            level; the level's entities have been spawned into m_entities.
 */
class GameplayScene final : public engine::Scene {
public:
    /** @brief Scene name. @return "Gameplay". @requires none. @ensures see @return. @invariant preserved (const). */
    const char* Name() const override { return "Gameplay"; }

    /**
     * @brief Loads the world, registers spawners, spawns the level.
     * @param[in,out] ctx Services (the asset cache is used).
     * @return true if world.ldtk loaded and Level_0 exists; false cancels the scene change.
     * @requires Scene::OnEnter's.
     * @ensures  on true: entities spawned, tilesets prepared, camera snapped to the player.
     * @invariant establishes the class invariant.
     * @note     Nothing is unloaded on exit (see Scene::OnEnter's warning about shared assets).
     */
    bool OnEnter(engine::SceneContext& ctx) override {
        using namespace engine;
        AssetManager& assets = ctx.assets;

        m_world = assets.GetWorld("bagel-game.ldtk");
        if (!m_world) return false;
        m_level = m_world->Find("Level_0");   // your level's name in LDtk
        if (!m_level) return false;

        // Anchor = feet. A 12x14 box standing on the anchor, plus an optional feet-anchored sprite.
        m_entities.Register("PlayerStart", [&assets](EntityWorld& w, const LdtkEntity&, SDL_FPoint pos) {
            const entt::entity e = w.Create(pos);
            auto& reg = w.Registry();
            reg.emplace<Collider>(e, Collider{{-8.0f, -16.0f, 16.0f, 16.0f}});
            reg.emplace<Player>(e);
            AttachSprite(reg, e, assets.GetAtlas("player-small/bagel.json"),
                         {.anchor = SpriteAnchor::BottomCenter, .animation = "idle", .layer = 10});
            return e;
        });

        // Any LDtk entity named "Dummy" becomes a static box over its LDtk bounds (sprite via LDtk fields).
        m_entities.Register("Dummy", [&assets](EntityWorld& w, const LdtkEntity& ent, SDL_FPoint pos) {
            const entt::entity e = w.Create(pos);
            w.Registry().emplace<Collider>(
                e, Collider{{-ent.pivot.x * ent.size.x, -ent.pivot.y * ent.size.y, ent.size.x, ent.size.y}});
            AttachSpriteFromFields(w.Registry(), e, assets, ent);
            return e;
        });

        m_entities.SpawnLevel(*m_level);

        m_camera.SetBounds({0, 0, m_level->size.x, m_level->size.y});
        m_levelRenderer.Prepare(assets, *m_level);   // logs any tileset that fails to load

        for (const auto [e, t, c] : m_entities.Registry().view<Player, Transform, Collider>().each())
            m_camera.SnapTo(t.pos.x, t.pos.y + c.local.y + c.local.h * 0.5f);
        return true;
    }

    /**
     * @brief Forgets borrowed textures.
     * @param[in,out] ctx Services.
     * @requires Scene::OnExit's.
     * @ensures  the level renderer holds no pointers.
     * @invariant none.
     */
    void OnExit(engine::SceneContext&) override { m_levelRenderer.Reset(); }

    /**
     * @brief One fixed tick: Esc opens the pause overlay; otherwise snapshot, move the player, animate, reap.
     * @param[in]     dt  Tick length in seconds.
     * @param[in,out] in  Input snapshot.
     * @param[in,out] ctx Services.
     * @requires Scene::Update's.
     * @ensures  entity state advanced by dt and the camera eased toward the player, or a Push(Pause) was requested.
     * @invariant m_level unchanged.
     */
    void Update(double dt, engine::Input& in, engine::SceneContext& ctx) override {
        using namespace engine;
        if (in.Pressed(Action::Pause)) {
            ctx.scenes.Push(MakePause());
            return;
        }

        auto& reg = m_entities.Registry();
        SnapshotTransforms(reg);

        const float speed = 90.0f * static_cast<float>(dt);
        const SDL_FPoint delta{in.Axis(Action::Left, Action::Right) * speed,
                               in.Axis(Action::Up, Action::Down) * speed};

        // Empty tags (Player) are not passed to the callback.
        reg.view<Player, Transform, Collider>().each([&](Transform& t, const Collider& c) {
            MoveEntity(m_level->collision, t, c, delta, /*dropThrough=*/in.Down(Action::Attack));
            m_camera.Follow(t.pos.x, t.pos.y + c.local.y + c.local.h * 0.5f, dt);
        });

        UpdateAnimators(reg, dt);
        ReapDead(reg);
    }

    /**
     * @brief Draws background tiles, sprites, foreground tiles, then debug overlays.
     * @param[in] r     Renderer targeting the logical-resolution texture.
     * @param[in] alpha Fraction of a tick elapsed, in [0, 1] (1 while frozen under the pause overlay).
     * @requires Scene::Render's.
     * @ensures  the whole logical frame is drawn; nothing is presented.
     * @invariant simulation state unchanged.
     */
    void Render(SDL_Renderer* r, double alpha, engine::SceneContext&) override {
        using namespace engine;
        const entt::registry& reg = m_entities.Registry();

        SDL_SetRenderDrawColor(r, 20, 20, 30, 255);
        SDL_RenderClear(r);

        const SDL_FPoint cam = m_camera.Interpolated(alpha);
        const float vw = m_camera.ViewW(), vh = m_camera.ViewH();

        m_levelRenderer.Draw(r, *m_level, cam, vw, vh, LayerPass::Background);
        m_sprites.Draw(reg, r, cam, vw, vh, alpha);
        m_levelRenderer.Draw(r, *m_level, cam, vw, vh, LayerPass::Foreground);

        if (m_showCollision) {
            m_level->collision.DebugDraw(r, cam, vw, vh);
            DrawColliders(reg, r, cam, alpha);
        }
    }

    /**
     * @brief Game panel (overlay toggle) plus the entity inspector.
     * @param[in,out] ctx Services.
     * @requires Scene::OnDebugUI's.
     * @ensures  only ImGui calls and m_showCollision are touched.
     * @invariant simulation state unchanged except through the inspector's deliberate edits.
     */
    void OnDebugUI(engine::SceneContext&) override {
        ImGui::SetNextWindowPos(ImVec2(8.0f, 200.0f), ImGuiCond_FirstUseEver);
        if (ImGui::Begin("bagel game")) ImGui::Checkbox("Show collision overlay", &m_showCollision);
        ImGui::End();
        m_inspector.Draw(m_entities);
    }

private:
    const engine::LdtkWorld* m_world = nullptr;
    const engine::LdtkLevel* m_level = nullptr;
    engine::EntityWorld      m_entities;
    engine::SpriteRenderer   m_sprites;
    engine::LevelRenderer    m_levelRenderer;
    engine::EntityInspector  m_inspector;
    engine::Camera           m_camera{480, 270};
    bool                     m_showCollision = true;
};

std::unique_ptr<engine::Scene> MakeTitle()    { return std::make_unique<TitleScene>(); }
std::unique_ptr<engine::Scene> MakeGameplay() { return std::make_unique<GameplayScene>(); }
std::unique_ptr<engine::Scene> MakePause()    { return std::make_unique<PauseScene>(); }

} // namespace

/**
 * @brief Program entry.
 * @return App::Run's result: 0 on a clean quit, 1 on startup failure.
 * @requires none.
 * @ensures  the window and SDL are fully shut down before returning.
 * @invariant none.
 */
int main(int argc, char** argv) {
    engine::App app({.title = "bagel game"});
    engine::SceneGame game(std::make_unique<TitleScene>());
    return app.Run(game);
}