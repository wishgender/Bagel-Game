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
     * 
     */    
}
}