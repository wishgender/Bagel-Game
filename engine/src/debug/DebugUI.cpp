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

//= DebugUI::RecordFrame

//= DebugUI::BeginFrame

//= DebugUI::DrawPanels

//= DebugUI::EndFrame

} //= namespace engine