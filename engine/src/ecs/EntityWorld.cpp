//= laz | wishgender
//= Sun, Dec 13, 2026
//= 19:57:58 UTC-05:00
//= engine\src\ecs\EntityWorld.cpp

//= Dependencies =//
#include "engine/EntityWorld.hpp"
#include <vector>

namespace engine {

entt::entity EntityWorld::Create(SDL_FPoint pos) {
    const entt::entity e = m_registry.create();
    m_registry.emplace<Transform>(e, Transform{pos, pos});
    return e;
}

void EntityWorld::Register(const std::string& typeId, SpawnFn fn) {
    m_factories[typeId] = std::move(fn);
}

std::size_t EntityWorld::SpawnLevel(const LdtkLevel& level, SDL_FPoint offset) {
    std::size_t spawned = 0;
    for (const LdtkEntity& ent : level.entities) {
        const auto spawner = m_factories.find(ent.id);
        if (spawner == m_factories.end()) {
            SDL_Log("Level '%s': no spawner registered for entity type '%s'",
                    level.id.c_str(), ent.id.c_str());
            continue;
        }

        const entt::entity e = spawner->second(*this, ent, {ent.pos.x + offset.x, ent.pos.y + offset.y});
        if (!m_registry.valid(e)) continue; //= entt::null (or a stale handle) means "skip"

        m_registry.emplace_or_replace<LdtkSource>(e, LdtkSource{ent.iid, ent.id, level.id});
        ++spawned;
    }
    return spawned;
}

std::size_t EntityWorld::DespawnLevel(const std::string& levelId) {
    //= Collect first: destroying while iterating the view would invalidate it.
    std::vector<entt::entity> doomed;
    for (const auto [e, src] : m_registry.view<LdtkSource>().each())
        if (src.levelId == levelId) doomed.push_back(e);
    
    m_registry.destroy(doomed.begin(), doomed.end());
    return doomed.size();
}

void EntityWorld::Clear() {
    m_registry.clear();
}

} //= namespace engine