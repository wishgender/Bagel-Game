#pragma once
/**
 * @author laz | wishgender
 * @date Mon, Dec 28, 2026
 *       14:20 UTC-05:00
 * @file Services.hpp
 */

//= Dependencies =//
#include <SDL3/SDL.h>
class AssetManager;
class AudioManager;

/**
 * @brief bundle of references to services: audio manager, asset manager, renderer
 * @invariant 
 *  - **(I1)** every handle is valid from before the game's init until after its shutdown
 *  - **(I2)** the bundle must not be stored beyond game's shutdown
 **/ 

struct Services {
    /**
     * @brief bundles the services
     * @param[in]      r Live renderer.
     * @param[in, out] a Asset cache
     * @param[in, out] d Audio manager
     * @requires all three outlive the context's use.
     * @ensures  the members refer to the arguments.
     * @invariant establishes the struct invariant.
     */
    Services(SDL_Renderer* r, AssetManager& a, AudioManager& d) : renderer(r), assets(a), audio(d) {}

    SDL_Renderer* renderer;
    AssetManager& assets;
    AudioManager& audio;
};