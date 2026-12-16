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
#include <cstdint>

namespace engine {

/**
 * @brief An entity placed in LDtk.
 * @invariant pos is the PIVOT position in level pixels; size >= 0; pivot components are in [0, 1];
 *            field names are unique within the entity.
 */
struct LdtkEntity {
    /// Entity type identifier as named in LDtk (e.g. "PlayerStart").
    std::string id;
    /// Unique instance id; stable across edits, safe as a persistence key.
    std::string iid;
    /// Pivot position in level pixels (NOT the top-left; see Bounds()).
    SDL_FPoint  pos{};
    /// Width and height in pixels.
    SDL_FPoint  size{};
    /// Pivot as fractions of size, each in [0, 1] ({0.5, 1} = bottom-center).
    SDL_FPoint  pivot{};
    /// Custom fields set in LDtk, by field name; values keep their JSON types.
    std::unordered_map<std::string, nlohmann::json> fields; //= custom fields set in LDtk

    /**
     * @brief Top-left bounds in level pixels.
     * @return {pos - pivot * size, size}.
     * @requires none.
     * @ensures  see @return.
     * @invariant preserved (const).
     */
    SDL_FRect Bounds() const {
        return {pos.x - pivot.x * size.x, pos.y -pivot.y * size.y, size.x, size.y};
    }

};

/**
 * @brief One placed tile.
 * @invariant src.w == src.h == the owning layer's tileSize; flip is in 0..3 (bit 0 = flip X,
 *            bit 1 = flip Y); pos is the tile's top-left in LEVEL pixels, layer offset already applied.
 */
struct LdtkTile {
    /// Top-left in LEVEL pixels, with the layer's offset already applied.
    SDL_FPoint   pos{};
    /// Source rect in the tileset image, in pixels (size = the layer's tileSize).
    SDL_FRect    src{};
    /// Flip bits: bit 0 = flip X, bit 1 = flip Y.
    std::uint8_t flip = 0;
};

/**
 * @brief A visible LDtk layer that draws tiles (Tiles layers and tileset-backed auto-layers).
 * @invariant tilesetPath is non-empty (resolved relative to the .ldtk file); tileSize > 0;
 *            0 <= opacity <= 1; tiles are in stacking order (later draws over earlier);
 *            foreground is true <=> the layer sits above the level's first Entities layer in
 *            LDtk's layer list (false for every layer if the level has no Entities layer).
 */
struct LdtkTileLayer {
    /// Normalized path to the tileset image; a valid AssetManager key.
    std::string tilesetPath;
    /// Layer name from LDtk (for logs and debug).
    std::string id;
    /// Tile edge in pixels, from the tileset definition (not the layer grid).
    int tileSize = 0;
    /// Layer opacity, 0 (invisible) to 1.
    float opacity = 1.0f;
    /// True if the layer sits above the level's Entities layer, so it draws over sprites.
    bool foreground = false;
    /// Tiles in stacking order (later draws over earlier).
    std::vector<LdtkTile> tiles;
};

/**
 * @brief One level of an LDtk world.
 * @invariant When produced by LdtkWorld::Load: collision has Cols() * Rows() > 0 and TileSize() > 0;
 *            `size` is the level's pixel size from the file (normally equal to the collision map's
 *            pixel size, not enforced); entities are in file order across all Entities layers;
 *            tileLayers are ordered bottom-most first, each satisfying LdtkTileLayer's invariant.
 */
struct LdtkLevel {
    /// Level identifier from LDtk (e.g. "Level_0").
    std::string id;
    /// Top-left in world space, in pixels (for neighbor placement; gameplay uses level-local coordinates).
    SDL_FPoint  world{};
    /// Level size in pixels.
    SDL_FPoint  size{};
    /// Collision grid from the IntGrid layer named in LdtkOptions.
    Tilemap     collision;
    /// Entities from every Entities layer, in file order.
    std::vector<LdtkEntity> entities;
    /// Drawable tile layers, bottom-most first.
    std::vector<LdtkTileLayer> tileLayers;
};

/**
 * @brief How to interpret the project.
 * @invariant collisionLayer is non-empty; solidValue != oneWayValue (if equal, Solid wins).
 */
struct LdtkOptions {
    /// Name of the IntGrid layer that holds collision.
    std::string collisionLayer = "Collision";
    /// IntGrid value meaning Solid.
    int solidValue  = 1;
    /// IntGrid value meaning OneWay. Other values (including 0) mean Empty.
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
     * @param[in] ldtkPath Path to the project file, absolute or relative to the current directory. External
     *                     level files are found relative to its folder.
     * @param[in] opt      Collision layer name and tile values.
     * @return true if at least one level with a usable collision layer loaded. On false the world is empty
     *         and the cause is logged.
     * @requires ldtkPath names a readable LDtk project; no pointers into the old levels are in use.
     * @ensures  on true, Levels() holds exactly the loaded levels in file order (others are skipped with a
     *           log) and each level's tileLayers lists its visible, tileset-backed layers with at least one
     *           tile, bottom-most first. On false, Levels() is empty. Never throws.
     * @invariant establishes I1-I2.
     * @complexity O(total tiles + entities).
     */
    bool Load(const std::string& ldtkPath, const LdtkOptions& opt = {});

    /**
     * @brief Finds a level by identifier.
     * @param[in] id Level identifier (case-sensitive).
     * @return the first level with that id, or nullptr. Valid until the next Load or destruction.
     * @requires none.
     * @ensures  see @return.
     * @invariant preserved (const).
     * @complexity O(levels).
     */
    const LdtkLevel* Find(const std::string& id) const;

    /**
     * @brief All loaded levels.
     * @return reference valid until the next Load or destruction; empty if nothing loaded.
     * @requires none.
     * @ensures see @return.
     * @invariant preserved (const). 
     */
    const std::vector<LdtkLevel>& Levels() const { return m_levels; }

private:
    std::vector<LdtkLevel> m_levels;
};

} //= namespace engine