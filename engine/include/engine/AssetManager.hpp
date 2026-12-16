#pragma once
//= laz | wishgender
//= Sat, Dec 12, 2026
//= 19:07 UTC-05:00
//= engine\include\engine\AssetManager.hpp

//= Dependencies =//
#include "engine/Atlas.hpp"
#include "engine/Ldtk.hpp"
#include "engine/Texture.hpp"
#include <SDL3/SDL.h>
#include <cstddef>
#include <memory>
#include <string>
#include <unordered_map>

namespace engine {

/**
 * @brief Loads each asset once, caches it by resolved path, and owns it until unloaded.
 * 
 * @invariant (I1) Every cached object is fully loaded (Texture Valid(), Atlas non-empty, LdtkWorld
 *                 non-empty); failed loads are never cached.
 *            (I2) Each key is a Resolve() result and maps to exactly one object. Object are
 *                 heap-allocated, so a returned pointer stays valid until that entry is unloaded,
 *                 Clear() runs, or the manager is destroyed. Pointers derived from an object
 *                 (Animation*, Slice*, LdtkLevel*) share its lifetime.
 *            (I3) The renderer is non-null and outlives the manager.
 *            (I4) Not copyable or movable (pointers into it are handed out).
 *            Main thread only.
 */
class AssetManager {
public:
    /**
     * @brief Creates an empty manager.
     * @param[in] renderer Live renderer that outlives the manager.
     * @param[in] rootDir  Directory that relative asset paths resolve against. May be empty (the current
     *                     directory) or relative; it is made absolute when the OS allows.
     * @requires renderer is live and outlives this object.
     * @ensures  all caches empty; default LdtkOptions.
     * @invariant establishes I1-I4.
     */
    AssetManager(SDL_Renderer* renderer, std::string rootDir);

    /** 
     * @brief Destroys all assets. 
     * @requires the renderer is alive (I3). 
     * @ensures every cached object destroyed. 
     * @invariant n/a (object ceases to exist).
    */
    ~AssetManager() { Clear(); }
    AssetManager(const AssetManager&) = delete;
    AssetManager& operator=(const AssetManager&) = delete;

    /**
     * @brief Maps an asset path to its cache key.
     * @param[in] path Absolute path, or a path relative to the root.
     * @return the key: relative paths joined to the root, lexically normalized, forward slashes. Absolute
     *         paths stay where they are.
     * @requires none.
     * @ensures  idempotent when the root is absolute: Resolve(Resolve(p)) == Resolve(p). No file access.
     * @invariant preserved (const).
     */
    std::string Resolve(const std::string& path) const;

    /**
     * @brief Sets how LDtk projects are interpreted.
     * @param[in] opt Collision layer name and tile values.
     * @requires opt satisfies LdtkOptions' invariant.
     * @ensures  stored; applies only to worlds loaded afterwards; cached worlds are unchanged.
     * @invariant preserves I1-I4.
     */
    void SetLdtkOptions(const LdtkOptions& opt) { m_ldtkOptions = opt; }

    /**
     * @brief Gets an image as a texture, loading it on first use.
     * @param[in] path Image path, absolute or relative to the root. Non-empty.
     * @return a borrowed pointer, the same on every call until unloaded; nullptr if loading failed (logged,
     *         nothing cached, so the next call retries).
     * @requires path is non-empty and names an image stb_image can decode.
     * @ensures  at most one entry is added.
     * @invariant preserves I1-I4.
     * @note     The first call does blocking disk I/O. Fetch during loading, keep the pointer; don't call per frame.
     */
    const Texture* GetTexture(const std::string& path);

    /**
     * @brief Gets an Aseprite sprite sheet, loading it on first use.
     * @param[in] jsonPath Aseprite JSON export path (the PNG sits beside it).
     * @return a borrowed pointer valid until unloaded; nullptr on failure (logged, not cached).
     * @requires as Atlas::Load.
     * @ensures  as GetTexture. The atlas owns its own texture; the same PNG fetched through GetTexture too is held twice.
     * @invariant preserves I1-I4.
     * @note     Pointers from the atlas (Animation*, Slice*) share its lifetime.
     */
    const Atlas* GetAtlas(const std::string& jsonPath);

    /**
     * @brief Gets an LDtk project, loading it on first use with the current LdtkOptions.
     * @param[in] ldtkPath Path to a .ldtk project.
     * @return a borrowed pointer valid until unloaded; nullptr on failure (logged, not cached).
     * @requires as LdtkWorld::Load.
     * @ensures  tileset paths inside the returned levels are resolved keys, so they can go straight to GetTexture.
     * @invariant preserves I1-I4.
     */
    const LdtkWorld* GetWorld(const std::string& ldtkPath);

    /**
     * @brief Destroys one texture.
     * @param[in] path Same path (or its equivalent) used to load it.
     * @return true if an entry existed and was destroyed.
     * @requires nothing still uses the pointer or anything caching it (e.g. Reset any LevelRenderer first).
     * @ensures  other entries untouched.
     * @invariant preserves I1-I4.
     */
    bool UnloadTexture(const std::string& path);

    /** 
     * @brief Destroys one atlas. 
     * @param[in] jsonPath Path used to load it. 
     * @return true if an entry existed and was destroyed.
     * @requires nothing still uses it, its Animation*\Slice*, or an Animator playing it. 
     * @ensures others untouched. 
     * @invariant preserves I1-I4. 
     */
    bool UnloadAtlas(const std::string& jsonPath);

    /** 
     * @brief Destroys one LDtk world. 
     * @param[in] ldtkPath Path used to load it. 
     * @return true if an entry existed and was destroyed.
     * @requires nothing still uses it or its levels. 
     * @ensures others untouched. 
     * @invariant preserves I1-I4. 
     */
    bool UnloadWorld(const std::string& ldtkPath);

    /**
     * @brief Destroys everything.
     * @requires the renderer is alive; nothing still uses any pointer handed out.
     * @ensures  all caches empty; every previously returned pointer is invalid; idempotent.
     * @invariant establishes I1-I2.
     */
    void Clear();

    /** Entry counts, for debug overlays.*/
    struct Stats {
        std::size_t textures = 0, atlases = 0, worlds = 0;
    };

    /** 
     * @brief Cache sizes, for debug overlays. 
     * @return counts of cached textures, atlases, and worlds.
     * @requires none. 
     * @ensures see @return. 
     * @invariant preserved (const). 
     */
    Stats GetStats() const;

private:
    SDL_Renderer* m_renderer;
    std::string   m_root;
    LdtkOptions   m_ldtkOptions;

    std::unordered_map<std::string, std::unique_ptr<Texture>>   m_textures;
    std::unordered_map<std::string, std::unique_ptr<Atlas>>     m_atlases;
    std::unordered_map<std::string, std::unique_ptr<LdtkWorld>> m_worlds;
};

} //= namespace engine