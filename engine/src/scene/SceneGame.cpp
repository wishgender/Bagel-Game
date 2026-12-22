/**
 * @author laz | wishgender
 * @date Tue, Dec 22, 2026
 *       13:27:33 UTC-05:00
 * @file SceneGame.cpp
 */

//= Dependencies =//
#include "engine/SceneGame.hpp"

namespace engine {

SceneGame::SceneGame(std::unique_ptr<Scene> initial) : m_initial(std::move(initial)) {}

bool SceneGame::OnInit(SDL_Renderer* renderer, AssetManager& assets) {
    m_ctx = std::make_unique<SceneContext>(renderer, assets, m_scenes);
    return m_scenes.SetRoot(std::move(m_initial), *m_ctx);
}

void SceneGame::OnEvent(const SDL_Event& e) {
    m_scenes.OnEvent(e, *m_ctx);
}

void SceneGame::Update(double dt, Input& input) {
    m_scenes.Update(dt, input, *m_ctx);

    if (m_scenes.Empty() && !m_quitRequested) {
        m_quitRequested = true;
        SDL_Event quit{};
        quit.type = SDL_EVENT_QUIT;
        SDL_PushEvent(&quit);
    }
}

void SceneGame::Render(SDL_Renderer* renderer, double alpha) {
    m_scenes.Render(renderer, alpha, *m_ctx);
}

void SceneGame::OnDebugUI() {
    m_scenes.DrawDebugPanel();
    m_scenes.OnDebugUI(*m_ctx);
}

void SceneGame::OnShutdown() {
    m_scenes.Clear(*m_ctx);
}

} //= namespace engine