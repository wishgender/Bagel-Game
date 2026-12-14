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
     * @requires renderer is a live renderer that outlives this object. rootDir may be empty
     *           (paths then resolve against the current directory) and may be relative.
     * @ensures  All caches empty; the root is stored absolute and normalized when the OS can report
     *           the current directory, otherwise as given. LdtkOptions are the defaults.
     * @invariant establishes I1-I4.
     */
    AssetManager(SDL_Renderer* renderer, std::string rootDir);

    /** @brief Destroys all assets. @requires the renderer is still alive (I3). @ensures every cached object destroyed. @invariant n/a (object ceases to exist). */
    ~AssetManager() { Clear(); }
    AssetManager(const AssetManager&) = delete;
    AssetManager& operator=(const AssetManager&) = delete;

    /**
     * @brief Maps an asset path to its cache key.
     * @requires none.
     * @ensures Relative paths are joined to the root; absolute paths are left where they are. The
     *          result is lexically normalized with forward slashes. Idempotent when the root is
     *          absolute: Resolve(Resolve(p)) == Resolve(p). No file access.
     * @invariant preserved (const).
     */
    std::string Resolve(const std::string& path) const;

    /**
     * @brief Sets how LDtk projects are interpreted (collision layer name, tile values).
     * @requires opt satisfies LdtkOptions' invariant.
     * @ensures  Stored; applies only to worlds loaded afterwards. Already-cached worlds keep the
     *           options they were loaded with.
     * @invariant preserves I1-I4.
     */
    void SetLdtkOptions(const LdtkOptions& opt) { m_ldtkOptions = opt; }

    /**
     * @brief Gets an image as a texture, loading it on first use.
     * @requires path is non-empty and names an image stb_image can decode (absolute, or relative to the root).
     * @ensures  Returns the same pointer on every call until the entry is unloaded. 
     *           failure returns nullptr, logs, and caches nothing (the next call retries).
     * @invariant preserves I1-I4; at most, one entry is added.
     */
    const Texture* GetTexture(const std::string& path);

    /**
     * @brief Gets an Aseprite sprite sheet, loading it on first use.
     * @requires jsonPath names an Aseprite JSON export (PNG beside it); same as Atlas::Load.
     * @ensures  As GetTexture. The atlas owns its own texture; the same PNG fetched through both
     *           GetTexture and GetAtlas is held twice.
     * @invariant preserves I1-I4; at most, one entry is added.
     */
    const Atlas* GetAtlas(const std::string& jsonPath);

    /**
     * @brief Gets an LDtk project, loading it on first use with the current LdtkOptions.
     * @requires ldtkPath names a readable .ldtk project; same as LdtkWorld::Load.
     * @ensures As GetTexture. Tileset paths inside the returned levels are resolved keys, so they
     *          can be passed straight to GetTexture.
     * @invariant preserves I1-I4; at most, one entry is added.
     */
    const LdtkWorld* GetWorld(const std::string& ldtkPath);

    /**
     * @brief Destroys one texture.
     * @requires nothing still uses the pointer or anything caching it (e.g. a LevelRenderer must be Reset first).
     * @ensures Returns true <=> an entry existed and was destroyed. Other entries are untouched.
     * @invariant preserves I1-I4.
     */
    bool UnloadTexture(const std::string& path);

    /** 
     * @brief Destroys one atlas. 
     * @requires nothing still uses it, its Animation*\Slice*, or an Animator playing it. 
     * @ensures true <=> an entry existed and was destroyed; others untouched. 
     * @invariant preserves I1-I4. 
     */
    bool UnloadAtlas(const std::string& jsonPath);

    /**
     * @brief Destroys one LDtk world.
     * @requires nothing still uses it or its levels (LdtkLevel*).
     * @ensures  true <=> an entry existed and was destroyed; others untouched
     * @invariant preserves I1-I4.
     */
    bool UnloadWorld(const std::string& ldtkPath);

    /**
     * @brief Destroys everything/
     * @requires the renderer is alive; nothing still uses any pointer handed out.
     * @ensures All caches empty; every previously returned pointer is invalid; idempotent.
     * @invariant establishes I1-I2 (empty caches).
     */
    void Clear();

    /** Entry counts, for debug overlays.*/
    struct Stats {
        std::size_t textures = 0, atlases = 0, worlds = 0;
    };

    /** @brief Cache sizes. @requires none @ensures count of cached textures, atlases, and worlds. @invariant preserved (const). */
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