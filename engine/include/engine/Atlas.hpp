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

    struct Animation {
        std::vector<int> frames; //= region ids
        float fps = 8.0f;
        bool loop = true;
    };

    class Atlas {
    public:
    // JSON format (image path is relative to the JSON file):
    // {
    //   "image": "player.png",
    //   "regions": { "idle_0": [0,0,32,32], "idle_1": [32,0,32,32] },
    //   "animations": { "idle": { "fps": 6, "loop": true,
    //                             "frames": ["idle_0","idle_1"] } }
    // }
        bool Load(SDL_Renderer* r, const std::string& jsonPath);
    
        //= Tileset path: slice an image into a grid. Region id = row-major index.
        bool LoadGrid(SDL_Renderer* r, const std::string& imagePath, int cellW, int cellH);

        void Reset();

        int FindRegion(const std::string& name) const; //= return -1 if missing
        const Animation* FindAnimation(const std::string& name) const;
        const SDL_FRect& Region (int id) const { return m_regions[id]; }

        //= Draws region 'id' with its top-left at screen position (x, y)
        //= Position is rounded to whole pixels to avoid shimmering
        void Draw(SDL_Renderer* r, int id, float x, float y, bool flipX = false) const;

        private:
        Texture m_texture;
        std::vector<SDL_FRect> m_regions;
        std::unordered_map<std::string, int> m_regionIds;
        std::unordered_map<std::string, Animation> m_animations;
    };

} //= namespace engine