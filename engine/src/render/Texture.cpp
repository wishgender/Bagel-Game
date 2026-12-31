//= laz | wishgender
//= Mon, Dec 07, 2026
//= 12:28:32 UTC-05:00
//= engine\src\render\Texture.cpp

//= Dependencies =//
#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

#include <SDL3_image/SDL_image.h>
#include "engine/Texture.hpp"

namespace engine {

    bool Texture::Load(SDL_Renderer* r, const std::string& path) {
        Reset();

        int w = 0, h = 0, channels = 0;
        unsigned char* pixels = stbi_load(path.c_str(), &w, &h, &channels, 4); //= force RGBA
        if (!pixels) {
            SDL_Log("Failed to load '%s' : %s", path.c_str(), stbi_failure_reason());
            return false;
        }
        
        m_tex = SDL_CreateTexture(r, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, w, h);
        if (m_tex) {
            SDL_UpdateTexture(m_tex, nullptr, pixels, w * 4);
            SDL_SetTextureScaleMode(m_tex, SDL_SCALEMODE_NEAREST);
            SDL_SetTextureBlendMode(m_tex, SDL_BLENDMODE_BLEND);
            m_w = w; m_h = h;
        } else {
            SDL_Log("SDL_CreateTexture failed: %s", SDL_GetError());
        }
        stbi_image_free(pixels);
        return m_tex != nullptr;
    }

    void Texture::Reset() {
        if (m_tex) SDL_DestroyTexture(m_tex);
        m_tex = nullptr;
        m_w = m_h = 0;
    }
} //= namespace engine