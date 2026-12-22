/**
 * @author laz | wishgender
 * @date Tue, Dec 22, 2026
 *       12:50:58 UTC-05:00
 * @file SceneStack.cpp
 * @include "engine/SceneStack.hpp"
 */

//= Dependencies =//
#include "engine/SceneStack.hpp"
#include <imgui.h>
#include <algorithm>
#include <cmath>

namespace engine {

bool SceneStack::SetRoot(std::unique_ptr<Scene> scene, SceneContext& ctx) {
    if (!scene) return false;

    Op op;
    op.kind  = Op::Kind::Reset;
    op.scene = std::move(scene);
    return Apply(op, ctx);
}

void SceneStack::Push(std::unique_ptr<Scene> scene, Transition t)    { Enqueue(Op::Kind::Push, std::move(scene), t); }
void SceneStack::Pop(Transition t)                                   { Enqueue(Op::Kind::Pop, nullptr, t); }
void SceneStack::Replace(std::unique_ptr<Scene> scene, Transition t) { Enqueue(Op::Kind::Replace, std::move(scene), t); }
void SceneStack::Reset(std::unique_ptr<Scene> scene, Transition t)   { Enqueue(Op::Kind::Reset, std::move(scene), t); }

void SceneStack::Enqueue(Op::Kind kind, std::unique_ptr<Scene> scene, Transition t) {
    if (kind != Op::Kind::Pop && !scene) {
        SDL_Log("SceneStack: ignoring a request with a null scene");
        return;
    }
    if (!(t.fadeOut > 0.0f)) t.fadeOut = 0.0f; //= also catches NaN
    if (!(t.fadeIn  > 0.0f)) t.fadeIn  = 0.0f;

    Op op;
    op.kind       = kind;
    op.scene      = std::move(scene);
    op.transition = t;
    m_queue.push_back(std::move(op));
}

bool SceneStack::Apply(Op& op, SceneContext& ctx) {
    switch (op.kind) {
    case Op::Kind::Push:
    case Op::Kind::Replace:
    case Op::Kind::Reset: {
        //= Enter first: if the new scene can't start, nothing has been disturbed.
        if (!op.scene->OnEnter(ctx)) {
            SDL_Log("Scene '%s': OnEnter failed; scene change cancelled", op.scene->Name());
            return false;
        }
        if (op.kind == Op::Kind::Push) {
            if (!m_stack.empty()) m_stack.back()->OnPause(ctx);
        } else if (op.kind == Op::Kind::Replace) {
            if (!m_stack.empty()) { m_stack.back()->OnExit(ctx); m_stack.pop_back(); }
        } else {
            while (!m_stack.empty()) { m_stack.back()->OnExit(ctx); m_stack.pop_back(); }
        }
        m_stack.push_back(std::move(op.scene));
        return true;
    }
    case Op::Kind::Pop:
        if (m_stack.empty()) {
            SDL_Log("SceneStack: Pop requested on an empty stack; ignored");
            return false;
        }
        m_stack.back()->OnExit(ctx);
        m_stack.pop_back();
        if (!m_stack.empty()) m_stack.back()->OnResume(ctx);
        return true;
    }
    return false;
}

void SceneStack::AdvanceTransition(double dt, SceneContext& ctx) {
    if (m_phase == Phase::FadingOut) {
        m_t += dt;
        if (m_t >= m_duration) {
            const float fadeIn = m_active.transition.fadeIn;
            Apply(m_active, ctx);   //= on failure the stack is unchanged; the screen still fades back in
            m_active = Op{};        //= releases the scene if it was not moved into the stack
            if (fadeIn > 0.0f) {
                m_phase = Phase::FadingIn;
                m_t = 0.0;
                m_duration = fadeIn;
            } else {
                m_phase = Phase::Idle;
            }
        }
    } else if (m_phase == Phase::FadingIn) {
        m_t += dt;
        if (m_t >= m_duration) m_phase = Phase::Idle;
    }
}

void SceneStack::StartPending(SceneContext& ctx) {
    while (m_phase == Phase::Idle && !m_queue.empty()) {
        Op op = std::move(m_queue.front());
        m_queue.pop_front();

        if (op.transition.fadeOut > 0.0f) {
            m_phase    = Phase::FadingOut;
            m_t        = 0.0;
            m_duration = op.transition.fadeOut;
            m_active   = std::move(op);
            return;
        }

        const float fadeIn = op.transition.fadeIn;
        Apply(op, ctx);
        if (fadeIn > 0.0f) {
            m_phase    = Phase::FadingIn;
            m_t        = 0.0;
            m_duration = fadeIn;
        }
    }
}

std::size_t SceneStack::FirstLive() const {
    std::size_t first = m_stack.size() - 1;
    while (first > 0 && m_stack[first]->UpdatesBelow()) --first;
    return first;
}

void SceneStack::OnEvent(const SDL_Event& e, SceneContext& ctx) {
    if (m_phase != Phase::Idle || m_stack.empty()) return;
    m_stack.back()->OnEvent(e, ctx);
}

void SceneStack::Update(double dt, Input& input, SceneContext& ctx) {
    AdvanceTransition(dt, ctx);
    StartPending(ctx); //= requests made by events between ticks
    if (m_phase != Phase::Idle || m_stack.empty()) return;

    for (std::size_t i = FirstLive(); i < m_stack.size(); ++i) {
        m_stack[i]->Update(dt, input, ctx);
    }

    StartPending(ctx); //= requests made during the updates
}

float SceneStack::FadeAlpha() const {
    if (m_phase == Phase::Idle || m_duration <= 0.0) return 0.0f;
    const float p = static_cast<float>(std::clamp(m_t / m_duration, 0.0, 1.0));
    return m_phase == Phase::FadingOut ? p : 1.0f - p;
}

void SceneStack::Render(SDL_Renderer* renderer, double alpha, SceneContext& ctx) {
    if (m_stack.empty()) {
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);
    } else {
        std::size_t first = m_stack.size() - 1;
        while (first > 0 && m_stack[first]->Transparent()) --first;

        const bool idle = m_phase == Phase::Idle;
        const std::size_t firstLive = FirstLive();
        for (std::size_t i = first; i < m_stack.size(); ++i) {
            //= scenes that did not update this frame must not interpolate (they would jitter).
            const double a = (idle && i >= firstLive) ? alpha : 1.0;
            m_stack[i]->Render(renderer, a, ctx);
        }
    }

    const float fade = FadeAlpha();
    if (fade > 0.0f) {
        SDL_BlendMode previous = SDL_BLENDMODE_NONE;
        SDL_GetRenderDrawBlendMode(renderer, &previous);
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, static_cast<Uint8>(std::lround(fade * 255.0f)));
        SDL_RenderFillRect(renderer, nullptr);      //= nullptr = the whole target
        SDL_SetRenderDrawBlendMode(renderer, previous);
    }
}

void SceneStack::OnDebugUI(SceneContext& ctx) {
    if (!m_stack.empty()) m_stack.back()->OnDebugUI(ctx);
}

void SceneStack::DrawDebugPanel() const {
    ImGui::SetNextWindowPos(ImVec2(8.0f, 120.0f), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("Scenes")) {
        const char* phase = m_phase == Phase::Idle      ? "idle"
                          : m_phase == Phase::FadingOut ? "fading out"
                                                        : "fading in";
        ImGui::Text("%zu scene(s), %zu pending, %s (fade %.2f)", m_stack.size(), m_queue.size(), phase, FadeAlpha());
        for (std::size_t i = m_stack.size(); i-- > 0; ) {
            const Scene& s = *m_stack[i];
            ImGui::Text("%zu %s%s%s", i, s.Name(),
                        s.Transparent() ? " [transparent]" : "",
                        s.UpdatesBelow() ? " [updates below]" : "");
        }
    }
    ImGui::End();
}

void SceneStack::Clear(SceneContext& ctx) {
    m_queue.clear();
    m_active   = Op{};
    m_phase    = Phase::Idle;
    m_t        = 0.0;
    m_duration = 0.0;
    while (!m_stack.empty()) {
        m_stack.back()->OnExit(ctx);
        m_stack.pop_back();
    }
    m_queue.clear(); //= requests made by OnExit are dropped.
}

} //= namespace engine
