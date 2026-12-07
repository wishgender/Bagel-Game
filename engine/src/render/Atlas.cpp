//= laz | wishgender
//= Mon, Dec 07, 2026
//= 12:50:24 UTC-05:00
//= engine\src\render\Atlas.cpp

//= Dependencies =//
#include "engine/Atlas.hpp"
#include <nlohmann/json.hpp>
#include <cmath>
#include <filesystem>
#include <fstream>

namespace engine {
bool Atlas::Load(SDL_Renderer* r, const std::string& jsonPath) {
    Reset();

    std::ifstream file(jsonPath);
    if (!file) { SDL_Log("Can't open atlas '%s'", jsonPath.c_str()); return false; }

    nlohmann::json j = nlohmann::json::parse(file, nullptr, /*exceptions=*/false);
    if (j.is_discarded()) { SDL_Log("Bad JSON in '%s'", jsonPath.c_str()); return false; }

    const auto imagePath = std::filesystem::path(jsonPath).parent_path()
                        / j.value("image", std::string());
    if (!m_texture.Load(r, imagePath.string())) return false;

    for (auto& [name, v] : j.value("regions", nlohmann::json::object()).items()) {
        if (!v.is_array() || v.size() != 4) continue;
        m_regionIds[name] = static_cast<int>(m_regions.size());
        m_regions.push_back({v[0].get<float>(), v[1].get<float>(),
                            v[2].get<float>(), v[3].get<float>()});
    }

    for (auto& [name, v] : j.value("animations", nlohmann::json::object()).items()) {
        Animation anim;
        anim.fps = v.value("fps", 8.0f);
        anim.loop = v.value("loop", true);
        for (auto& frameName : v.value("frames", nlohmann::json::array())) {
            const int id = FindRegion(frameName.get<std::string>());
            if (id < 0) SDL_Log("Animation '%s': unknown region '%s'",
                    name.c_str(), frameName.get<std::string>().c_str());
            else anim.frames.push_back(id);
        }
        if (!anim.frames.empty()) m_animations[name] = std::move(anim);
    }
    return true;
}

} //= namespace engine