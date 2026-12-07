#pragma once
//= laz | wishgender
//= Mon, Dec 07, 2026
//= 12:12:37 UTC-05:00
//= engine\include\engine\Texture.hpp

//= Dependencies =//
#include <SDL3/SDL.h>
#include <string>

namespace engine {

//= Move-only RAII wrapper around an SDL_Texture
class Texture {
public:
    Texture() = default;
    ~Texture() { Reset(); }
    Texture(const Texture&) = delete;
    Texture& operator=(const Texture&) = delete;
    Texture(Texture&& o) noexcept { *this = std::move(o); }
    Texture& operator=(Texture&& rhs) noexcept {
        if (this != &rhs) {
            Reset();
            m_tex = rhs.m_tex; m_w = rhs.m_w; m_h = rhs.m_h;
            rhs.m_tex = nullptr; rhs.m_w = rhs.m_h = 0;
        }
        return *this;
    }

    bool Load(SDL_Renderer* r, const std::string& path);
    void Reset();

    SDL_Texture* Get() const { return m_tex; }
    int Width() const { return m_w; }
    int Height() const { return m_h; }
    bool Valid() const { return m_tex != nullptr; }

    private:
    SDL_Texture* m_tex = nullptr;
    int m_w = 0, m_h = 0;
};

} //= namespace engine