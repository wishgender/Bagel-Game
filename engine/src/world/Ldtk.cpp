//= laz | wishgender
//= Wed, Dec 09, 2026
//= 15:20 UTC-05:00
//= engine\src\world\Ldtk.cpp

//= Dependencies =//
#include "engine/Ldtk.hpp"
#include <filesystem>
#include <fstream>
#include <cstdint>
#include <unordered_map>

namespace engine {

namespace {

using json = nlohmann::json;

/**
 * @brief Reads and parses a JSON file.
 * @param[in]  path File to read.
 * @param[out] out  Receives the document on success; unspecified on failure.
 * @return true if the file opened and parsed; false logs the cause.
 * @requires none.
 * @ensures  never throws (parse exceptions are disabled).
 * @invariant no shared state.
 */
bool ReadJson(const std::filesystem::path& path, json& out) {
    std::ifstream file(path);
    if (!file) {SDL_Log("Can't open '%s'", path.string().c_str()); return false; }
    out = json::parse(file, nullptr, /*exceptions=*/false);
    if (out.is_discarded()) { SDL_Log("Bad JSON in '%s'", path.string().c_str()); return false; }
    return true;
}

/**
 * @brief Reads a 2-element numeric array stored under `key`.
 * @param[in] obj      JSON object to look in.
 * @param[in] key      Member name.
 * @param[in] fallback Returned when the member is missing, not an array, or shorter than 2.
 * @return the pair, or fallback.
 * @throws nlohmann::json::type_error if the first two elements are not numbers (caught by Load).
 * @requires none.
 * @ensures  see @return.
 * @invariant pure.
 */
SDL_FPoint ReadPair(const json& obj, const char* key, SDL_FPoint fallback = {}) {
    const auto it = obj.find(key);
    if (it == obj.end() || !it->is_array() || it->size() < 2) return fallback;
    return {(*it)[0].get<float>(), (*it)[1].get<float>()};
}

/** A tileset definition from the project's defs. Invariant: path non-empty, tileSize > 0. */
struct TilesetDef {
    std::string path;
    int tileSize = 0;
};
using TilesetDefs = std::unordered_map<int, TilesetDef>; //= keyed by tileset uid


/**
 * @brief Reads defs.tilesets into a uid -> definition map.
 * @param[in] project LDtk project document.
 * @param[in] baseDir Folder of the .ldtk file; tileset paths are made relative to it.
 * @return one entry per tileset that has an image path and tileGridSize > 0 (embedded tilesets are
 *         omitted); paths are lexically normalized with forward slashes. Empty if defs are missing.
 * @throws nlohmann::json::exception on schema violations (caught by LdtkWorld::Load).
 * @requires `project` is an LDtk project document.
 * @ensures  see @return.
 * @invariant pure.
 */
TilesetDefs ReadTilesetDefs(const json& project, const std::filesystem::path& baseDir) {
    TilesetDefs defs;
    const auto it = project.find("defs");
    if (it == project.end() || !it->is_object()) return defs;
    const auto list = it->find("tilesets");
    if (list == it->end() || !list->is_array()) return defs;

    for (const json& ts : *list) {
        const auto rel = ts.find("relPath");
        if (rel == ts.end() || !rel->is_string()) continue;
        const int uid = ts.value("uid", -1);
        const int size = ts.value("tileGridSize", 0);
        if (uid < 0 || size <= 0) continue;
        defs[uid] = {(baseDir / rel->get<std::string>()).lexically_normal().generic_string(), size}; 
    }
    return defs;
}

/**
 * @brief Appends a level's drawable tile layers to out.tileLayers, bottom-most first.
 * @param[in]  layers   JSON array of the level's layer instances (LDtk lists top-most first).
 * @param[in]  tilesets Tileset definitions by uid.
 * @param[out] out      Level whose tileLayers receives the result; other members untouched.
 * @throws nlohmann::json::exception on schema violations (caught by LdtkWorld::Load).
 * @requires `layers` is a level's layerInstances array.
 * @ensures  one LdtkTileLayer per layer that is visible, has a known tileset, and has at least one tile
 *           ("Tiles" uses gridTiles; "IntGrid"/"AutoLayer" use autoLayerTiles). Others are skipped; a
 *           layer naming an unknown tileset is logged. `foreground` follows LdtkTileLayer's rule. Per-tile
 *           alpha is ignored.
 * @invariant `layers` and `tilesets` unchanged.
 * @complexity O(total tiles).
 */
void ParseTileLayers(const json& layers, const TilesetDefs& tilesets, LdtkLevel& out) {
    const std::size_t count = layers.size();

    //= layers listed before the first Entities layer are drawn in front of entities.
    std::size_t entitiesIdx = count;
    for (std::size_t i = 0; i < count; ++i) {
        if (layers[i].value("__type", std::string()) == "Entities") { entitiesIdx = i; break; }
    }

    for (std::size_t n = count; n-- > 0; ) { //= bottom-most layer first
        const json& layer = layers[n];
        const std::string type = layer.value("__type", std::string());
        const char* tilesKey = type == "Tiles" ? "gridTiles"
                             : (type == "AutoLayer" || type == "IntGrid") ? "autoLayerTiles"
                             : nullptr;
        if (!tilesKey || !layer.value("visible", true)) continue;

        const auto tiles = layer.find(tilesKey);
        if (tiles == layer.end() || !tiles->is_array() || tiles->empty()) continue;

        const auto uid = layer.find("__tilesetDefUid");
        if (uid == layer.end() || !uid->is_number_integer()) continue; //= layer has no tileset
        const auto def = tilesets.find(uid->get<int>());
        if (def == tilesets.end()) {
            SDL_Log("Layer '%s': tileset has no usable image path; skipped",
                    layer.value("__identifier", std::string()).c_str());
            continue;
        }

        LdtkTileLayer out_layer;
        out_layer.id          = layer.value("__identifier", std::string());
        out_layer.tilesetPath = def->second.path;
        out_layer.tileSize    = def->second.tileSize;
        out_layer.opacity     = std::clamp(layer.value("__opacity", 1.0f), 0.0f, 1.0f);
        out_layer.foreground  = n < entitiesIdx;

        const float size = static_cast<float>(def->second.tileSize);
        const SDL_FPoint off{layer.value("__pxTotalOffsetX", 0.0f),
                             layer.value("__pxTotalOffsetY", 0.0f)};
        out_layer.tiles.reserve(tiles->size());
        for (const json& t : *tiles) {
            const SDL_FPoint px = ReadPair(t, "px");
            const SDL_FPoint src = ReadPair(t, "src");
            out_layer.tiles.push_back({{px.x + off.x, px.y + off.y},
                                       {src.x, src.y, size, size},
                                       static_cast<std::uint8_t>(t.value("f", 0) & 3)});
        }
        out.tileLayers.push_back(std::move(out_layer));
    }
}

/**
 * @brief Parses one LDtk level object (inline or from an external level file).
 * @param[in]  lvl      Level JSON object.
 * @param[in]  opt      Interpretation options.
 * @param[in]  tilesets Tileset definitions by uid.
 * @param[out] out      Receives the level; unspecified on failure.
 * @return true if a collision IntGrid layer with consistent dimensions and tile size > 0 was found.
 * @throws nlohmann::json::exception on schema violations (caught by LdtkWorld::Load).
 * @requires lvl is shaped like an LDtk level; opt satisfies LdtkOptions' invariant.
 * @ensures  on true `out` is fully populated (collision, entities from every Entities layer in file
 *           order, tile layers).
 * @invariant no shared state; `lvl` unchanged.
 */
bool ParseLevel(const json& lvl, const LdtkOptions& opt, const TilesetDefs& tilesets, LdtkLevel& out) {
    out.id = lvl.value("identifier", std::string());
    out.world = {lvl.value("worldX", 0.0f), lvl.value("worldY", 0.0f)};
    out.size = {lvl.value("pxWid", 0.0f), lvl.value("pxHei", 0.0f)};

    const auto layers = lvl.find("layerInstances");
    if (layers == lvl.end() || !layers->is_array()) return false;

    bool foundCollision = false;
    for (const json& layer : *layers) {
        const std::string type = layer.value("__type", std::string());
        const std::string name = layer.value("__identifier", std::string());

        if (type == "IntGrid" && name == opt.collisionLayer) {
            const int cols = layer.value("__cWid", 0);
            const int rows = layer.value("__cHei", 0);
            const int grid = layer.value("__gridSize", 8);
            const auto csv = layer.find("intGridCsv");
            
            if (cols <= 0 || rows <= 0 || csv == layer.end() || !csv->is_array() ||
                static_cast<int>(csv->size()) != cols * rows) {
                    SDL_Log("Level '%s': malformed collision layer", out.id.c_str());
                    return false;
            }

            out.collision.Resize(cols, rows, grid);
            for (int i = 0; i < cols * rows; ++i) {
                const int v = (*csv)[i].get<int>();
                const Tile t = v == opt.solidValue  ? Tile::Solid
                             : v == opt.oneWayValue ? Tile::OneWay
                                                    : Tile::Empty;
                out.collision.Set(i % cols, i / cols, t);
            }

            foundCollision = true;
        }
        else if (type == "Entities") {
            for (const json& e : layer.value("entityInstances", json::array())) {
                LdtkEntity ent;
                ent.id   = e.value("__identifier", std::string());
                ent.iid  = e.value("iid", std::string());
                ent.pos  = ReadPair(e, "px");
                ent.pivot = ReadPair(e, "__pivot");
                ent.size  = { e.value("width", 0.0f), e.value("height", 0.0f) };
                for (const json& fi : e.value("fieldInstances", json::array()))
                    ent.fields[fi.value("__identifier", std::string())] = fi.value("__value", json());
                out.entities.push_back(std::move(ent));
            }
        }
    }
    ParseTileLayers(*layers, tilesets, out);
    return foundCollision;
}

} //= namespace

bool LdtkWorld::Load(const std::string& ldtkPath, const LdtkOptions& opt) {
    m_levels.clear();

    const std::filesystem::path root(ldtkPath);
    std::vector<LdtkLevel> loaded;
    try {

        json project;
        if (!ReadJson(root, project)) return false;

        const TilesetDefs tilesets = ReadTilesetDefs(project, root.parent_path());
        
        const auto levels = project.find("levels");
        if (levels == project.end() || !levels->is_array()) {
            SDL_Log("'%s' is not an LDtk project", ldtkPath.c_str());
            return false;
        }
        
        for (const json& entry : *levels) {
            json external;
            const json* src = &entry;
            
            //= "save levels to separate files" stores each level in its own file
            const auto rel = entry.find("externalRelPath");
            if (rel != entry.end() && rel->is_string()) {
                if (!ReadJson(root.parent_path() / rel->get<std::string>(), external)) return false;
                src = &external;
            }
            
            LdtkLevel level;
            if (!ParseLevel(*src, opt, tilesets, level)) {
                SDL_Log("Skipping level '%' (no usable '%' layer)", entry.value("identifier", std::string()).c_str(), opt.collisionLayer.c_str());
                continue;
            }
            
            loaded.push_back(std::move(level));
        }
    } catch (const nlohmann::json::exception& e) {
        SDL_Log("'%s': malformed LDtk data (%s)", ldtkPath.c_str(), e.what());
        return false;
    }

    if (loaded.empty()) return false;
    m_levels = std::move(loaded);
    return true;
}

const LdtkLevel* LdtkWorld::Find(const std::string& id) const {
    for (const LdtkLevel& l : m_levels)
        if (l.id == id) return &l;
    return nullptr;
}

} //= namespace engine