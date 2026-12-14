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

/**
 * @brief One entry of an animation timeline.
 * @invariant 0 <= frame < FrameCount() of the owning Atlas; duration > 0 (seconds).
 */
struct AnimFrame {
    int frame; //= index into the atlas
    float duration; //= seconds
};

/**
 * @brief A playable frame sequence (an Aseprite tag, direction already expanded).
 * @invariant When produced by Atlas::Load: frames is non-empty, every index is valid,
 *            and totalDuration == sum of durations > 0.
 */
struct Animation {
    std::vector<AnimFrame> frames; //= already expanding for direction/pingpong
    float totalDuration = 0.0f;
};

/**
 * @brief A slice rectangle that applies from `frame` until the next key.
 * @invariant bounds are in untrimmed sprite space (the space Atlas::Draw's x,y refers to).
 */
struct SliceKey {
    int frame = 0; //= key applies from this frame until the next key
    SDL_FRect bounds{};
    bool hasPivot = false;
    SDL_FPoint pivot{}; //= relative to bounds' top-left
};

/**
 * @brief A named region over time (hitbox, hurtbox, ...).
 * @invariant keys are sorted ascending by `frame` (established by Atlas::Load).
 */
struct Slice {
    std::vector<SliceKey> keys; //= sorted by frame

    /**
     * @brief Finds the key in effect at `frame`.
     * @requires keys are sorted ascending by frame.
     * @ensures  Returns the key with the greatest key.frame <= frame, or nullptr if there is none.
     *           The pointer is valid until this Slice is modified or destroyed.
     * @invariant preserved (const).
     */
    const SliceKey* ForFrame(int frame) const {
        const SliceKey* best = nullptr;
        for (const auto& k : keys) {
            if (k.frame <= frame) best = &k;
            else break;
        }
        return best;
    }
};

/**
 * @brief A sprite sheet: one texture, its frames, tag animations, and slices (Aseprite JSON or a uniform grid).
 *        Move-only (owns a Texture).
 *
 * @invariant (I1) Empty (no texture, frames, animations, or slices) or fully loaded; a failed
 *                 Load/LoadGrid leaves it empty.
 *            (I2) FrameCount() equals the number of frames; frame ids are 0..FrameCount()-1.
 *            (I3) Every Animation has >= 1 frame, valid indices, and totalDuration > 0.
 *            (I4) Slice keys are sorted by frame.
 *            (I5) The creating renderer outlives the atlas's texture; call Reset() first.
 *            (I6) Pointers from FindAnimation/FindSlice are invalidated by Load, LoadGrid,
 *                 Reset, and destruction.
 */
class Atlas {
public:
/**
     * @brief Loads an Aseprite JSON export (array or hash) and its PNG, which must sit beside the JSON.
     * @requires r is a live renderer; jsonPath is a readable Aseprite export (tags exported to get
     *           animations); frame rects lie inside the image (not validated); no Animator or other
     *           pointer into the old contents is still in use (I6).
     * @ensures  Returns true <=> the JSON parsed, the texture loaded, and >= 1 frame exists. Then:
     *           frames are in export order, tags become animations (bad tags are skipped with a log),
     *           slices are loaded and sorted. On false the atlas is empty. Never throws.
     * @invariant establishes I1-I4.
     */
    bool Load(SDL_Renderer* r, const std::string& jsonPath);

    /**
     * @brief Slices an image into a uniform grid (tilesets).
     * @requires r is a live renderer; cellW > 0 and cellH > 0; no pointers into old contents in use.
     * @ensures  Returns true <=> the image loaded and holds at least one whole cell. Then frames are
     *           floor(W/cellW) * floor(H/cellH) cells in row-major order (partial edge cells dropped),
     *           with no animations or slices. On false the atlas is empty.
     * @invariant establishes I1-I4.
     */
    bool LoadGrid(SDL_Renderer* r, const std::string& imagePath, int cellW, int cellH);
    
    /** @brief Empties the atlas. @requires the creating renderer is alive if a texture is held. @ensures empty; idempotent; invalidates I6 pointers. @invariant establishes I1. */
    void Reset();

    /** @brief Number of frames. @requires none. @ensures 0 <=> the atlas is empty. @invariant preserved (const). */
    int FrameCount() const { return static_cast<int>(m_frames.size()); }

    /** @brief Untrimmed size of a frame in pixels. @requires 0 <= frame < FrameCount(). @ensures returns that frame's source size (width, height). @invariant preserved (const). */
    SDL_FPoint FrameSize(int frame) const { return m_frames[frame].sourceSize; }

    /** @brief Looks up an animation by Aseprite tag name. @requires none. @ensures pointer to it, or nullptr; valid until I6 invalidation. @invariant preserved (const). */
    const Animation* FindAnimation(const std::string& tag) const; //= nullptr if missing
    
    /** @brief Looks up a slice by name. @requires none. @ensures pointer to it, or nullptr; valid until I6 invalidation. @invariant preserved (const). */
    const Slice* FindSlice(const std::string& name) const; //= nullptr if missing
    
    /**
     * @brief Draws one frame.
     * @requires `r` is the renderer passed to Load/LoadGrid.
     * @ensures  If frame is out of range (or the atlas is empty) nothing is drawn. Otherwise the
     *           frame's trimmed rect is drawn so the top-left of its UNTRIMMED source rect lands at
     *           (round(x), round(y)); flipX mirrors within the untrimmed width. No state other than
     *           the framebuffer changes.
     * @invariant preserved (const).
     */
    void Draw(SDL_Renderer* r, int id, float x, float y, bool flipX = false) const;

private:
    /** @brief The throwing implementation behind Load. @requires as Load. @ensures true <=> fully loaded; may throw nlohmann::json::exception; on false/throw the caller must Reset(). @invariant may break I1 until Load restores it. */
    bool LoadImpl(SDL_Renderer* r, const std::string& jsonPath);

    /** Frame data. Invariant (Aseprite output): offset + src size <= sourceSize. */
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