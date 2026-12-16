#pragma once
//= laz | wishgender
//= Sun, Dec 13, 2026
//= 19:41:40 UTC-05:00
//= engine\include\engine\EntityWorld.hpp

//= Dependencies =//
#include "engine/Components.hpp"
#include "engine/Ldtk.hpp"
#include <entt/entity/registry.hpp>
#include <cstddef>
#include <functional>
#include <string>
#include <unordered_map>

namespace engine {

/**
 * @brief Owns the entity registry and the LDtk spawner table.
 * 
 * @invariant (I1) Every entity created through Create or SpawnLevel has a Transform whose prev
 *                 equals pos at creation. Entities a caller adds through Registry() directly have no
 *                 such guarantee, and every system tolerates entities missing a component.
 *            (I2) Only SpawnLevel adds LdtkSource, and it does so for every entity a spawner returns.
 *            (I3) At most one spawner per type id.
 *            (I4) Not copyable. Main thread only.
 */
class EntityWorld {
public:
    /**
     * @brief Builds one entity for an LDtk instance.
     * @param[in,out] world The world to create the entity in.
     * @param[in]     ent   The LDtk instance (type, size, pivot, custom fields).
     * @param[in]     pos   Pivot position in level pixels, plus SpawnLevel's offset.
     * @return the new entity, or entt::null to skip it.
     * @requires (caller) `pos` is the pivot position plus the offset.
     * @ensures  (implementer) must not call Register, SpawnLevel, DespawnLevel, or Clear on the world.
     * @invariant none.
     */
    using SpawnFn = std::function<entt::entity(EntityWorld&, const LdtkEntity&, SDL_FPoint pos)>;

    EntityWorld() = default;
    EntityWorld(const EntityWorld&) = delete;
    EntityWorld& operator=(const EntityWorld&) = delete;

    /** 
     * @brief Raw registry access for game-specific components and views. 
     * @return reference valid for this world's lifetime.
     * @requires none. 
     * @ensures see @return. 
     * @invariant callers keep I1 for entities they create. 
     */
    entt::registry& Registry() { return m_registry; }
    /** 
     * @brief Read-only registry access. 
     * @return as Registry(). 
     * @requires none. 
     * @ensures see @return. 
     * @invariant preserved (const). 
     */
    const entt::registry& Registry() const { return m_registry; }

    /**
     * @brief Creates an entity with a Transform and nothing else.
     * @param[in] pos Anchor position in level pixels; finite, magnitude < 4096.
     * @return the new, valid entity with Transform{pos, pos}.
     * @requires pos finite with magnitude < 4096.
     * @ensures  see @return.
     * @invariant preserves I1-I3.
     */
    entt::entity Create(SDL_FPoint pos);

    /**
     * @brief Registers the spawner for an LDtk entity type.
     * @param[in] typeId LDtk entity identifier, case-sensitive. Non-empty.
     * @param[in] fn     Spawner; replaces any earlier one for that type.
     * @requires typeId non-empty; fn callable.
     * @ensures  SpawnLevel uses fn for that type.
     * @invariant establishes I3.
     */
    void Register(const std::string& typeId, SpawnFn fn);

    /**
     * @brief Spawns every registered-type entity of a level.
     * @param[in] level  Level whose entities are spawned.
     * @param[in] offset Added to every pivot position (default none). Finite.
     * @return the number of entities spawned.
     * @requires level satisfies LdtkLevel's invariant; offset finite; spawners already registered.
     * @ensures  for each instance in file order whose type has a spawner, the spawner is called with
     *           (pivot + offset); every valid entity it returns gets an LdtkSource. Unregistered types are
     *           logged and skipped.
     * @invariant preserves I1-I3.
     * @complexity O(instances) plus the spawners' own cost.
     */
    std::size_t SpawnLevel(const LdtkLevel& level, SDL_FPoint offset = {});

    /**
     * @brief Destroys every entity spawned from a level.
     * @param[in] levelId LdtkSource::levelId to match.
     * @return how many entities were destroyed.
     * @requires not called from a spawner or while iterating a view over LdtkSource.
     * @ensures  entities without an LdtkSource are untouched.
     * @invariant preserves I1-I3.
     * @complexity O(entities with LdtkSource).
     */
    std::size_t DespawnLevel(const std::string& levelId);

    /**
     * @brief Destroys all entities. Spawners stay registered.
     * @requires not called while iterating a view.
     * @ensures  the registry holds no entities; every entity handle and component pointer is invalid.
     * @invariant preserves I3.
     */
    void Clear();

private:
    entt::registry m_registry;
    std::unordered_map<std::string, SpawnFn> m_factories;
};

} //= namespace engine