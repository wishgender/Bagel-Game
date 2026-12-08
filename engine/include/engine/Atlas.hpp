#pragma once
//= laz | wishgender
//= Mon, Dec 07, 2026
//= 12:35:34 UTC-05:00
//= engine\include\engine\Atlas.hpp

//= Dependencies =//
#include "engine/Texture.hpp"
#include <string>
#include <unordered_map>
#include <vector>

namespace engine {

    struct AnimFrame {
        int frame; //= index into the atlas
        float duration; //= seconds
    };

    struct Animation {
        std::vector<AnimFrame> frames; //= already expanding for direction/pingpong
        float totalDuration = 0.0f;
    };

    struct SliceKey {
        int frame = 0; //= key applies from this frame until the next key
        SDL_FRect bounds{};
        bool hasPivot = false;
        SDL_FPoint pivot{}; //= relative to bounds' top-left
    };

    struct Slice {
        std::vector<SliceKey> keys; //= sorted by frame

        const SliceKey* ForFrame(int frame) const {
            const SliceKey* best = nullptr;
            for (const auto& k : keys) {
                if (k.frame <= frame) best = &k;
                else break;
            }
            return best;
        }
    };

    class Atlas {
    public:
    // Loads an Aseprite JSON export (array or hash format). The PNG is
    // looked up by file name next to the JSON file.
        bool Load(SDL_Renderer* r, const std::string& jsonPath);
    
        //= Tileset path: slice an image into a grid. Frame index = row-major index.
        bool LoadGrid(SDL_Renderer* r, const std::string& imagePath, int cellW, int cellH);

        void Reset();

        int FrameCount() const { return static_cast<int>(m_frames.size()); }
        const Animation* FindAnimation(const std::string& tag) const; //= nullptr if missing
        const Slice* FindSlice(const std::string& name) const; //= nullptr if missing

        //= Draws 'frame' with the top-left of its *untrimmed* source at 
        //= screen position (x, y)
        //= Position is rounded to whole pixels to avoid shimmering
        void Draw(SDL_Renderer* r, int id, float x, float y, bool flipX = false) const;

    private:
        struct SpriteFrame {
            SDL_FRect src{};      //= rect in the sheet
            SDL_FPoint offset{};  //= where the trimmed rect sits inside the source
            SDL_FPoint sourceSize{}; //= untrimmed width/height
        };

        Texture m_texture;
        std::vector<SpriteFrame> m_frames;
        std::unordered_map<std::string, Animation> m_animations;
        std::unordered_map<std::string, Slice> m_slices;
    };

} //= namespace engine