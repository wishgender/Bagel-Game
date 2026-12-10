//= laz | wishgender
//= Wed, Dec 09, 2026
//= 15:20 UTC-05:00
//= engine\src\world\Ldtk.cpp

//= Dependencies =//
#include "engine/Ldtk.hpp"
#include <filesystem>
#include <fstream>

namespace engine {

namespace {

using json = nlohmann::json;

/** @brief Reads and parses a JSON file. @requires none. @ensures true iff opened and parsed, with `out` holding the document; on false it logs and `out` is unspecified. Never throws (parse exceptions disabled). @invariant no shared state. */
bool ReadJson(const std::filesystem::path& path, json& out) {
    std::ifstream file(path);
    if (!file) {SDL_Log("Can't open '%s'", path.string().c_str()); return false; }
    out = json::parse(file, nullptr, /*exceptions=*/false);
    if (out.is_discarded()) { SDL_Log("Bad JSON in '%s'", path.string().c_str()); return false; }
    return true;
}

/**
 * @brief Reads a 2-element numeric array stored under `key`.
 * @requires none.
 * @ensures  Returns the pair when present as an array of >= 2 elements, else `fallback`.
 *           Throws nlohmann::json::type_error if those elements are not numbers (caught by Load).
 * @invariant pure.
 */
SDL_FPoint ReadPair(const json& obj, const char* key, SDL_FPoint fallback = {}) {
    const auto it = obj.find(key);
    if (it == obj.end() || !it->is_array() || it->size() < 2) return fallback;
    return {(*it)[0].get<float>(), (*it)[1].get<float>()};
}

/**
 * @brief Parses one LDtk level object (inline or from an external level file).
 * @requires lvl is a JSON object shaped like an LDtk level; opt per LdtkOptions' invariant.
 * @ensures  Returns true iff a collision IntGrid layer with consistent dimensions and tile size > 0
 *           was found; then `out` is fully populated (collision grid, entities from every Entities
 *           layer in file order). On false, `out` is unspecified. May throw nlohmann::json::exception
 *           on schema violations (caught by LdtkWorld::Load).
 * @invariant no shared state; `lvl` unchanged.
 */
bool ParseLevel(const json& lvl, const LdtkOptions& opt, LdtkLevel& out) {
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
            const int grid = layer.value("__gridSize", 16);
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
            if (!ParseLevel(*src, opt, level)) {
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