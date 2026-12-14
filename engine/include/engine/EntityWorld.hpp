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
 * @requires (caller) `pos` is the instance's pivot position in level pixels plus SpawnLevel's offset.
 * @ensures  (implementer) Returns the new entity, or entt::null to skip. Must not call
 *           Register, SpawnLevel, DespawnLevel, or Clear on the world.
 * @invariant none.
 */
    using SpawnFn = std::function<entt::entity(EntityWorld&, const LdtkEntity&, SDL_FPoint pos)>;

    EntityWorld() = default;
    EntityWorld(const EntityWorld&) = delete;
    EntityWorld& operator=(const EntityWorld&) = delete;

    /** @brief Raw registry access for game-specific components and views. @requires none. @ensures reference valid for this world's lifetime. @invariant callers keep I1 for entities they create (see I1). */
    entt::registry& Registry() { return m_registry; }
    /** @brief Read-only registry access. @requires none. @ensures reference valid for this world's lifetime. @invariant preserved (const). */
    const entt::registry& Registry() const { return m_registry; }

    /**
     * @brief Creates an entity with a Transform and nothing else.
     * @requires pos finite with magnitude < 4096.
     * @ensures  returns a valid entity with Transform{pos, pos}.
     * @invariant preserves I1-I3.
     */
    entt::entity Create(SDL_FPoint pos);

    /**
     * @brief Registers the spawner for an LDtk entity type.
     * @requires typeId is non-empty; fn is callable.
     * @ensures SpawnLevel uses fn for instances of that type; replaces any earlier spawner.
     * @invariant establishes I3.
     */
    void Register(const std::string& typeId, SpawnFn fn);

    /**
     * @brief Spawns every registered-type entity of a level.
     * @requires `level` satisfies LdtkLevel's invariant; offset finite; spawners already registered.
     * @ensures  For each instance in file order whose type has a spawner, the spawner is called with
     *           the pivot position plus offset; every valid entity it returns gets an LdtkSource.
     *           Instances of unregistered types are logged and skipped. Returns the number of
     *           entities spawned.
     * @invariant preserves I1-I3.
     */
    std::size_t SpawnLevel(const LdtkLevel& level, SDL_FPoint offset = {});

    /**
     * @brief Destroys every entity spawned from a level.
     * @requires not called from inside a spawner or while iterating a view over LdtkSource.
     * @ensures  every entity whose LdtkSource.levelId == levelId is destroyed; returns how many.
     *           Entities without an LdtkSource are untouched.
     * @invariant preserves I1-I3.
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