#pragma once
//= laz | wishgender
//= Wed, Dec 09, 2026
//= 15:08 UTC-05:00
//= engine\include\engine\Ldtk.hpp

//= Dependencies =//
#include "engine/Tilemap.hpp"
#include <nlohmann/json.hpp>
#include <string>
#include <unordered_map>
#include <vector>

namespace engine {

/**
 * @brief An entity placed in LDtk.
 * @invariant pos is the PIVOT position in level pixels; size >= 0; pivot components are in [0, 1];
 *            field names are unique within the entity.
 */
struct LdtkEntity {
    std::string id;  //= entity type, e.g. "PlayerStart"
    std::string iid; //= unique instance id
    SDL_FPoint  pos{};
    SDL_FPoint  size{};
    SDL_FPoint  pivot{};
    std::unordered_map<std::string, nlohmann::json> fields; //= custom fields set in LDtk

    /** @brief Top-left bounds in level pixels. @requires none. @ensures returns {pos - pivot*size, size}. @invariant preserved (const). */
    SDL_FRect Bounds() const {
        return {pos.x - pivot.x * size.x, pos.y -pivot.y * size.y, size.x, size.y};
    }

};

/**
 * @brief One level of an LDtk world.
 * @invariant When produced by LdtkWorld::Load: collision has Cols() * Rows() > 0 and TileSize() > 0;
 *            `size` is the level's pixel size from the file (normally equal to the collision
 *            map's pixel size, not enforced); entities are in file order across all Entities layers.
 */
struct LdtkLevel {
    std::string id;
    SDL_FPoint  world{}; //= top-left in world space
    SDL_FPoint  size{};  //= pixels
    Tilemap     collision;
    std::vector<LdtkEntity> entities;
};

/**
 * @brief How to interpret the project.
 * @invariant collisionLayer is non-empty; solidValue != oneWayValue (if equal, Solid wins).
 */
struct LdtkOptions {
    std::string collisionLayer = "Collision"; //= name of the IntGrid layer
    int solidValue  = 1;
    int oneWayValue = 2;
};

/**
 * @brief The levels of a loaded LDtk project.
 *
 * @invariant (I1) Levels() holds only fully parsed levels (see LdtkLevel's invariant).
 *            (I2) Empty after construction and after any failed Load.
 *            (I3) Pointers from Find()/Levels() are invalidated by Load and destruction.
 */
class LdtkWorld {
public:
    /**
     * @brief Loads a .ldtk project, including projects that save levels to separate files.
     * @requires ldtkPath names a readable LDtk project; external level files (if any) sit at their
     *           relative paths from the project's folder; no pointers into the old levels in use.
     * @ensures  Returns true iff at least one level with a usable collision layer was loaded. On
     *           true, Levels() holds exactly those levels in file order (others are skipped with a
     *           log). On false, Levels() is empty. Never throws.
     * @invariant establishes I1-I2.
     */
    bool Load(const std::string& ldtkPath, const LdtkOptions& opt = {});

    /** @brief Finds a level by identifier. @requires none. @ensures pointer to the first level with that id, or nullptr; valid until I3 invalidation. @invariant preserved (const). */
    const LdtkLevel* Find(const std::string& id) const;

    /** @brief All loaded levels. @requires none. @ensures reference valid until I3 invalidation; empty if nothing loaded. @invariant preserved (const). */
    const std::vector<LdtkLevel>& Levels() const { return m_levels; }
private:
    std::vector<LdtkLevel> m_levels;
};

} //= namespace engine