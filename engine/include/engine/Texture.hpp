#pragma once
//= laz | wishgender
//= Mon, Dec 07, 2026
//= 12:12:37 UTC-05:00
//= engine\include\engine\Texture.hpp

//= Dependencies =//
#include <SDL3/SDL.h>
#include <string>

namespace engine {

/**
 * @brief Move-only RAII owner of one SDL_Texture.
 *
 * @invariant (I1) Valid() <=> the texture handle is non-null.
 *            (I2) Valid() implies Width() > 0 and Height() > 0; otherwise both are 0.
 *            (I3) This object is the sole owner of the handle.
 *            (I4) The creating SDL_Renderer outlives every Valid() Texture; Reset() or the
 *                 destructor must run before that renderer is destroyed.
 */
class Texture {
public:
    /** @brief Empty texture. @requires none. @ensures !Valid(). @invariant establishes I1-I3. */
    Texture() = default;

    /**
     * @brief Releases the texture. 
     * @requires if Valid(), the creating renderer is still alive (I4). 
     * @ensures texture destroyed. 
     * @invariant n/a (object ceases to exist). 
     */
    ~Texture() { Reset(); }
    Texture(const Texture&) = delete;
    Texture& operator=(const Texture&) = delete;

    /**
     * @brief Takes ownership from `o`.
     * @param[in,out] o Source; left empty.
     * @requires none.
     * @ensures  this holds o's former state; !o.Valid().
     * @invariant preserves I1-I3 on both objects.
     */
    Texture(Texture&& o) noexcept { *this = std::move(o); }
    
    /**
     * @brief Move-assigns.
     * @param[in,out] o Source; left empty. Self-move is a no-op.
     * @return *this.
     * @requires if this is Valid(), its renderer is alive (the old texture is released).
     * @ensures  this holds o's former state.
     * @invariant preserves I1-I3 on both objects.
     */
    Texture& operator=(Texture&& rhs) noexcept {
        if (this != &rhs) {
            Reset();
            m_tex = rhs.m_tex; m_w = rhs.m_w; m_h = rhs.m_h;
            rhs.m_tex = nullptr; rhs.m_w = rhs.m_h = 0;
        }
        return *this;
    }

    /**
     * @brief Loads an image file into a static RGBA texture (nearest-neighbor scaling, alpha blending).
     * @param[in] r    Live renderer that will own the texture.
     * @param[in] path Image file path, absolute or relative to the CURRENT directory. NOT asset-root
     *                 relative; go through AssetManager for that. stb_image formats (PNG, JPEG, BMP, TGA, ...).
     * @return true if the texture was created; false on any failure (the cause is logged).
     * @requires r is a live renderer; path is non-empty.
     * @ensures  any previous texture is released first. On true: Valid() and Width()/Height() equal the
     *           image size. On false: !Valid().
     * @invariant preserves I1-I3.
     * @note     The full image is decoded into CPU memory temporarily, then uploaded.
     * @complexity O(width * height).
     */
    bool Load(SDL_Renderer* r, const std::string& path);
    
    /**
     * @brief Destroys the texture if any.
     * @requires if Valid(), the creating renderer is alive.
     * @ensures  !Valid(); idempotent.
     * @invariant preserves I1-I3.
     */
    void Reset();

    /**
     * @brief Raw handle (non-owning).
     * @return the SDL_Texture, or nullptr if !Valid(). Do not destroy it; it dies with this object.
     * @requires none.
     * @ensures  non-null <=> Valid().
     * @invariant preserved (const).
     */
    SDL_Texture* Get() const { return m_tex; }
    
    /** @brief Pixel width. @return > 0 <=> Valid(), else 0. @requires none. @ensures see @return. @invariant preserved (const). */
    int Width() const { return m_w; }

    /** @brief Pixel height. @return > 0 <=> Valid(), else 0. @requires none. @ensures see @return. @invariant preserved (const). */
    int Height() const { return m_h; }

    /** @brief Holds a texture? @return true <=> a texture is owned. @requires none. @ensures see @return. @invariant preserved (const). */
    bool Valid() const { return m_tex != nullptr; }

    private:
    SDL_Texture* m_tex = nullptr;
    int m_w = 0, m_h = 0;
};

} //= namespace engine