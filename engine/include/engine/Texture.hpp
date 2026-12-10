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
 * @invariant (I1) Valid() iff the texture handle is non-null.
 *            (I2) Valid() implies Width() > 0 and Height() > 0; otherwise both are 0.
 *            (I3) This object is the sole owner of the handle.
 *            (I4) The creating SDL_Renderer outlives every Valid() Texture; Reset() or the
 *                 destructor must run before that renderer is destroyed.
 */
class Texture {
public:
    /** @brief Empty texture. @requires none. @ensures !Valid(). @invariant establishes I1-I3. */
    Texture() = default;

    /** @brief Releases the texture. @requires if Valid(), the creating renderer is still alive (I4). @ensures texture destroyed. @invariant n/a (object ceases to exist). */
    ~Texture() { Reset(); }
    Texture(const Texture&) = delete;
    Texture& operator=(const Texture&) = delete;

    /** @brief Takes ownership from `o`. @requires none. @ensures this holds o's former state; !o.Valid(). @invariant preserves I1-I3 on both objects. */
    Texture(Texture&& o) noexcept { *this = std::move(o); }
    
    /** @brief Move-assigns. @requires if this is Valid(), its renderer is alive (it is released). @ensures this holds o's former state, o is empty; self-move is a no-op. @invariant preserves I1-I3 on both objects. */
    Texture& operator=(Texture&& rhs) noexcept {
        if (this != &rhs) {
            Reset();
            m_tex = rhs.m_tex; m_w = rhs.m_w; m_h = rhs.m_h;
            rhs.m_tex = nullptr; rhs.m_w = rhs.m_h = 0;
        }
        return *this;
    }

    /**
     * @brief Loads an image file into a static RGBA texture with nearest-neighbor scaling and alpha blending.
     * @requires r is a live renderer; path names a readable image stb_image can decode.
     * @ensures  Any previous texture is released first. Returns true iff the texture was created;
     *           then Valid() and Width()/Height() equal the image size. On false, !Valid().
     * @invariant preserves I1-I3.
     */
    bool Load(SDL_Renderer* r, const std::string& path);
    
    /** @brief Destroys the texture if any. @requires if Valid(), the creating renderer is alive. @ensures !Valid(); idempotent. @invariant preserves I1-I3. */
    void Reset();

    /** @brief Raw handle (non-owning). @requires none. @ensures non-null iff Valid(); do not destroy it. @invariant preserved (const). */
    SDL_Texture* Get() const { return m_tex; }
    
    /** @brief Pixel width. @requires none. @ensures > 0 iff Valid(), else 0. @invariant preserved (const). */
    int Width() const { return m_w; }

    /** @brief Pixel height. @requires none. @ensures > 0 iff Valid(), else 0. @invariant preserved (const). */
    int Height() const { return m_h; }

    /** @brief Holds a texture? @requires none. @ensures true iff a texture is owned. @invariant preserved (const). */
    bool Valid() const { return m_tex != nullptr; }

    private:
    SDL_Texture* m_tex = nullptr;
    int m_w = 0, m_h = 0;
};

} //= namespace engine