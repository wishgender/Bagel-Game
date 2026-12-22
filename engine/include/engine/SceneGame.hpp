#pragma once
/**
 * @author laz | wishgender
 * @date Tue, Dec 22, 2026
 *       13:25:52 UTC-05:00
 * @file SceneGame.hpp
 */

//= Dependencies =//
#include "engine/App.hpp"
#include "engine/SceneStack.hpp"
#include <memory>

namespace engine {
/**
 * @brief Adapter that lets App drive a SceneStack: a Game whose behavior is "whatever scenes are on the stack".
 *
 * @invariant (I1) m_ctx exists from a successful OnInit until the object is destroyed.
 *            (I2) The initial scene is consumed by OnInit (null afterwards).
 *            (I3) A quit request is sent at most once, when the stack becomes empty.
 */
class SceneGame final : public Game {
public:
    /**
     * @brief Creates the adapter.
     * @param[in] initial Root scene (typically the title screen); ownership transfers. Must be non-null.
     * @requires initial is non-null.
     * @ensures  nothing is entered yet.
     * @invariant establishes I2.
     */
    explicit SceneGame(std::unique_ptr<Scene> initial);

    /**
     * @brief Builds the scene context and enters the root scene.
     * @param[in]     renderer Live renderer.
     * @param[in,out] assets   Asset cache.
     * @return true if the root scene's OnEnter succeeded; false aborts startup.
     * @requires Game::OnInit's.
     * @ensures  on true the stack holds exactly the root scene.
     * @invariant establishes I1.
     */
    bool OnInit(SDL_Renderer* renderer, AssetManager& assets) override;

    /** @brief Forwards the event to the top scene (dropped during fades). @param[in] e Event. @requires after OnInit. @ensures see brief. @invariant none. */
    void OnEvent(const SDL_Event& e) override;

    /**
     * @brief One fixed tick of the stack.
     * @param[in]     dt    Tick length in seconds.
     * @param[in,out] input Input snapshot.
     * @requires after a successful OnInit.
     * @ensures  SceneStack::Update ran; if the stack is now empty a quit event is pushed (once), which ends App::Run.
     * @invariant preserves I3.
     */
    void Update(double dt, Input& input) override;

    /** @brief Draws the stack. @param[in] renderer Logical-resolution target renderer. @param[in] alpha Fraction of a tick, in [0, 1].
     *  @requires after OnInit. @ensures SceneStack::Render ran (no present). @invariant none. */
    void Render(SDL_Renderer* renderer, double alpha) override;

    /** @brief Draws the "Scenes" panel and the top scene's panels. @requires an ImGui frame is open. @ensures only ImGui calls. @invariant none. */
    void OnDebugUI() override;

    /** @brief Exits and destroys every scene while the renderer and assets are alive. @requires called once, iff OnInit returned true.
     *  @ensures the stack is empty and every scene had OnExit. @invariant none. */
    void OnShutdown() override;

private:
    std::unique_ptr<Scene>        m_initial;
    SceneStack                    m_scenes;
    std::unique_ptr<SceneContext> m_ctx;
    bool                          m_quitRequested = false;
};

} //= namespace engine