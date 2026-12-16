/**
 * @author laz | wishgender
 * @date Mon, Dec 14, 2026
 *       13:12:14 UTC-05:00
 * @file EntityInspector.cpp
 */

//= Dependencies =//
#include "engine/EntityInspector.hpp"
#include <imgui.h>
#include <algorithm>
#include <cstdio>

namespace engine {

void EntityInspector::Draw(EntityWorld& world) {
    entt::registry& reg = world.Registry();

    ImGui::SetNextWindowPos(ImVec2(8.0f, 250.0f), ImGuiCond_FirstUseEver);
    if (!ImGui::Begin("Entities")) {
        ImGui::End();
        return;
    }

    if (!reg.valid(m_selected)) m_selected = entt::null;

    const auto transforms = reg.view<Transform>();
    ImGui::Text("%zu entities with a Transform", transforms.size()); //= !!!

    if (ImGui::BeginChild("list", ImVec2(0.0f, 140.0f), ImGuiChildFlags_Borders)) {
        for (const entt::entity e : transforms) {
            const LdtkSource* src = reg.try_get<LdtkSource>(e);
            const auto id = static_cast<unsigned>(entt::to_integral(e));

            char label[96];
            std::snprintf(label, sizeof label, "%u %s", id, src ? src->typeId.c_str() : "(runtime)");

            ImGui::PushID(static_cast<int>(id));
            if (ImGui::Selectable(label, e == m_selected)) m_selected = e;
            ImGui::PopID();
        }
    }
    ImGui::EndChild(); //= Must be called whether or not BeginChild returned true

    if (m_selected != entt::null) {
        ImGui::SeparatorText("Selected");

        if (Transform* t = reg.try_get<Transform>(m_selected)) {
            if (ImGui::DragFloat2("pos", &t->pos.x, 0.25f)) t->prev = t->pos;
        }
        if (Collider* c = reg.try_get<Collider>(m_selected)) {
            ImGui::DragFloat4("collider (x y w h)", &c->local.x, 0.25f);
            c->local.w = std::max(c->local.w, 1.0f);
            c->local.h = std::max(c->local.h, 1.0f);
        }
        if (Sprite* s = reg.try_get<Sprite>(m_selected)) {
            const int lastFrame = s->atlas ? s->atlas->FrameCount() - 1 : -1;
            ImGui::SliderInt("frame", &s->frame, -1, lastFrame);
            ImGui::DragInt("layer", &s->layer);
            ImGui::Checkbox("flipX", &s->flipX);
            ImGui::SameLine();
            ImGui::Checkbox("visible", &s->visible);
        }
        if (const LdtkSource* src = reg.try_get<LdtkSource>(m_selected)) {
            ImGui::Text("iid:   %s", src->iid.c_str());
            ImGui::Text("type:  %s", src->typeId.c_str());
            ImGui::Text("level: %s", src->levelId.c_str());
        }
        if (ImGui::Button("Mark Dead")) reg.emplace_or_replace<Dead>(m_selected);
    }
    ImGui::End();
}

} //= namespace engine