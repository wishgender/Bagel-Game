/**
 * @author laz | wishgender
 * @date Mon, Dec 14, 2026
 *       12:55:57 UTC-05:00
 * @file DebugUI.cpp
 */

//= Dependencies =//
#include "engine/DebugUI.hpp"
#include "engine/AssetManager.hpp"
#include <imgui.h>
#include <imgui_impl_sdl3.h>
#include <imgui_impl_sdlrenderer3.h>
#include <algorithm>

namespace engine {

bool DebugUI::Init(SDL_Window* window, SDL_Renderer* renderer) {
    if (m_available) return true;

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::GetIO().IniFilename = nullptr; //= don't litter imgui.ini next to the executable
    ImGui::StyleColorsDark();

    if (!ImGui_ImplSDL3_InitForSDLRenderer(window, renderer)) {
        ImGui::DestroyContext();
        return false;
    }

    if (!ImGui_ImplSDLRenderer3_Init(renderer)) {
        ImGui_ImplSDL3_Shutdown();
        ImGui::DestroyContext();
        return false;
    }
    m_available = true;
    return true;
}

void DebugUI::Shutdown() {
    if (!m_available) return;
    ImGui_ImplSDLRenderer3_Shutdown();
    ImGui_ImplSDL3_Shutdown();
    ImGui::DestroyContext();
    m_available = false;
    m_state.visible = false;
}

void DebugUI::ProcessEvent(const SDL_Event& e) {
    if (e.type == SDL_EVENT_KEY_DOWN) {
        switch (e.key.scancode) {
        case SDL_SCANCODE_F1:
            if (!e.key.repeat && m_available) m_state.visible = !m_state.visible;
            break;
        case SDL_SCANCODE_F2:
            if (!e.key.repeat) {
                m_state.paused = !m_state.paused;
                m_state.pendingSteps = 0;
            }
            break;
        case SDL_SCANCODE_F3:
            if (m_state.paused) {
                m_state.pendingSteps = std::min(m_state.pendingSteps + 1, kMaxPendingSteps);
            }
            break;
        default:
            break;
        }
    }
    if (m_available && m_state.visible) ImGui_ImplSDL3_ProcessEvent(&e);
}

bool DebugUI::ShouldBlock(const SDL_Event& e) const {
    if (!m_available || !m_state.visible) return false;
    const ImGuiIO& io = ImGui::GetIO();

    switch (e.type) {
    case SDL_EVENT_KEY_DOWN:
    case SDL_EVENT_TEXT_INPUT:
        return io.WantCaptureKeyboard;
    case SDL_EVENT_MOUSE_MOTION:
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
    case SDL_EVENT_MOUSE_BUTTON_UP:
    case SDL_EVENT_MOUSE_WHEEL:
        return io.WantCaptureMouse;
    default:
        return false;
    }
}

void DebugUI::RecordFrame(double frameMs, int ticks) {
    m_frameMs[m_head] = static_cast<float>(frameMs);
    m_head = (m_head + 1) % kHistory;
    m_samples = std::min(m_samples + 1, kHistory);
    m_lastTicks = ticks;
}

void DebugUI::BeginFrame() {
    ImGui_ImplSDLRenderer3_NewFrame();
    ImGui_ImplSDL3_NewFrame();
    ImGui::NewFrame();
}

void DebugUI::DrawPanels(const AssetManager& assets) {
    ImGui::SetNextWindowPos(ImVec2(8.0f, 8.0f), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("Engine")) {
        ImGui::SeparatorText("Time");
        ImGui::Checkbox("Paused (F2)", &m_state.paused);
        ImGui::SameLine();
        ImGui::BeginDisabled(!m_state.paused);
        if (ImGui::Button("Step (F3)")) {
            m_state.pendingSteps = std::min(m_state.pendingSteps + 1, kMaxPendingSteps);
        }
        ImGui::EndDisabled();
        ImGui::SliderFloat("Time scale", &m_state.timeScale, kMinTimeScale, kMaxTimeScale,
                           "%.2fx", ImGuiSliderFlags_Logarithmic);
        ImGui::SameLine();
        if (ImGui::Button("1x")) m_state.timeScale = 1.0f;

        ImGui::SeparatorText("Frame");
        float sum = 0.0f, worst = 0.0f;
        for (int i = 0; i < m_samples; ++i) {
            sum += m_frameMs[i];
            worst = std::max(worst, m_frameMs[i]);
        }
        const float avg = m_samples > 0 ? sum / static_cast<float>(m_samples) : 0.0f;
        ImGui::Text("%.0f FPS   %.2f ms avg   %.2f ms max", avg > 0.0f ? 1000.0f / avg : 0.0f, avg, worst);
        ImGui::Text("Ticks last frame: %d", m_lastTicks);
        ImGui::PlotLines("##frametime", m_frameMs.data(), m_samples,
                         m_samples == kHistory ? m_head : 0, nullptr, 0.0f, 33.3f, ImVec2(0.0f, 48.0f));
        
        ImGui::SeparatorText("Assets");
        const AssetManager::Stats s = assets.GetStats();
        ImGui::Text("Textures %zu   Atlases %zu   Worlds %zu", s.textures, s.atlases, s.worlds);
    }
    ImGui::End();
}

void DebugUI::EndFrame(SDL_Renderer* renderer) {
    ImGui::Render();
    ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(), renderer);
}

} //= namespace engine