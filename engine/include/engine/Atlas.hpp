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
    /// Index into the owning Atlas, 0 <= frame < FrameCount().
    int frame;
    /// How long this frame shows, in seconds; > 0 (the loader floors Aseprite durations at 1 ms).
    float duration;
};

/**
 * @brief A playable frame sequence (an Aseprite tag, direction already expanded).
 * @invariant When produced by Atlas::Load: frames is non-empty, every index is valid,
 *            and totalDuration == sum of durations > 0.
 */
struct Animation {
    /// Frames in play order (reverse/ping-pong already unrolled).
    std::vector<AnimFrame> frames;
    /// Sum of all frame durations in seconds; > 0 when produced by Atlas::Load.
    float totalDuration = 0.0f;
};

/**
 * @brief A slice rectangle that applies from `frame` until the next key.
 * @invariant bounds are in untrimmed sprite space (the space Atlas::Draw's x,y refers to).
 */
struct SliceKey {
    /// First timeline frame this key applies to.
    int frame = 0;
    /// Rectangle in untrimmed sprite space (origin = the x,y passed to Atlas::Draw), in pixels.
    SDL_FRect bounds{};
    /// True if the slice defines a pivot.
    bool hasPivot = false;
    /// Pivot relative to bounds' top-left, in pixels. Meaningful only if hasPivot.
    SDL_FPoint pivot{};
};

/**
 * @brief A named region over time (hitbox, hurtbox, ...).
 * @invariant keys are sorted ascending by `frame` (established by Atlas::Load).
 */
struct Slice {
    std::vector<SliceKey> keys; //= sorted by frame

    /**
     * @brief Finds the key in effect at `frame`.
     * @param[in] frame Timeline frame index. Not clamped; frames before the first key yield nullptr.
     * @return the key with the greatest key.frame <= frame, or nullptr if there is none. The pointer stays
     *         valid until this Slice is modified or destroyed.
     * @requires keys are sorted ascending by frame.
     * @ensures  see @return.
     * @invariant preserved (const).
     * @complexity O(keys.size()).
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
     * @param[in] r        Live renderer; must outlive the atlas's texture.
     * @param[in] jsonPath Path to the Aseprite JSON, absolute or relative to the current directory. Only the
     *                     file name from the JSON's "image" field is used; the PNG is looked up in the
     *                     JSON's folder.
     * @return true if the JSON parsed, the texture loaded, and at least one frame exists. On false the
     *         atlas is empty and the cause is logged.
     * @requires r is live; jsonPath is a readable Aseprite export (export tags to get animations); frame
     *           rects lie inside the image (not validated); no Animator or other pointer into the old
     *           contents is still in use.
     * @ensures  frames are in export order; tags become animations (bad tags are skipped with a log); slices
     *           are loaded and sorted by frame. Never throws.
     * @invariant establishes I1-I4.
     * @note     Do not reorder or merge frames in the export: tags index into the frame list.
     * @complexity O(frames + tags + slices) plus the PNG decode.
     */
    bool Load(SDL_Renderer* r, const std::string& jsonPath);

    /**
     * @brief Slices an image into a uniform grid (tilesets).
     * @param[in] r         Live renderer.
     * @param[in] imagePath Image file path (see Texture::Load for path rules).
     * @param[in] cellW,cellH Cell size in pixels. Must be > 0.
     * @return true if the image loaded and holds at least one whole cell; false leaves the atlas empty.
     * @requires r is live; cellW > 0 and cellH > 0; no pointers into old contents in use.
     * @ensures  frames are floor(W/cellW) * floor(H/cellH) cells in row-major order (partial edge cells
     *           dropped), with no animations or slices.
     * @invariant establishes I1-I4.
     */
    bool LoadGrid(SDL_Renderer* r, const std::string& imagePath, int cellW, int cellH);
    
    /**
     * @brief Empties the atlas.
     * @requires the creating renderer is alive if a texture is held.
     * @ensures  empty; idempotent; invalidates pointers from FindAnimation/FindSlice.
     * @invariant establishes I1.
     */
    void Reset();

    /** @brief Number of frames. @return frame count; 0 iff the atlas is empty. @requires none. @ensures see @return. @invariant preserved (const). */
    int FrameCount() const { return static_cast<int>(m_frames.size()); }

    /**
     * @brief Untrimmed size of a frame.
     * @param[in] frame Frame index; must satisfy 0 <= frame < FrameCount().
     * @return the frame's source size in pixels (width, height).
     * @requires 0 <= frame < FrameCount().
     * @ensures  see @return.
     * @invariant preserved (const).
     */
    SDL_FPoint FrameSize(int frame) const { return m_frames[frame].sourceSize; }

    /**
     * @brief Looks up an animation by Aseprite tag name.
     * @param[in] tag Tag name exactly as in Aseprite (case-sensitive).
     * @return the animation, or nullptr if there is no such tag. Owned by the atlas; valid until
     *         Load/LoadGrid/Reset/destruction.
     * @requires none.
     * @ensures  a non-null result satisfies Animation's invariant.
     * @invariant preserved (const).
     * @complexity O(1) average.
     */
    const Animation* FindAnimation(const std::string& tag) const; //= nullptr if missing
    
    /**
     * @brief Looks up a slice by name.
     * @param[in] name Slice name exactly as in Aseprite (case-sensitive).
     * @return the slice, or nullptr if absent. Same lifetime rules as FindAnimation.
     * @requires none.
     * @ensures  keys of a non-null result are sorted by frame.
     * @invariant preserved (const).
     * @complexity O(1) average.
     */
    const Slice* FindSlice(const std::string& name) const; //= nullptr if missing
    
    /**
     * @brief Draws one frame.
     * @param[in] r     The renderer passed to Load/LoadGrid.
     * @param[in] frame Frame index. Out-of-range values (including -1) draw nothing.
     * @param[in] x,y   Render-target pixel position where the top-left of the frame's UNTRIMMED source
     *                  rect should land. Rounded to whole pixels.
     * @param[in] flipX Mirror horizontally within the untrimmed width, so art centered in its frame
     *                  stays put.
     * @requires r is the loading renderer.
     * @ensures  if frame is out of range (or the atlas is empty) nothing is drawn; otherwise the trimmed
     *           rect is drawn at the offset that keeps the untrimmed top-left at (round(x), round(y)).
     *           No state other than the framebuffer changes.
     * @invariant preserved (const).
     */
    void Draw(SDL_Renderer* r, int id, float x, float y, bool flipX = false) const;

private:
    /**
     * @brief The throwing implementation behind Load.
     * @param[in] r        As Load.
     * @param[in] jsonPath As Load.
     * @return true if fully loaded.
     * @throws nlohmann::json::exception if a present field has the wrong JSON type.
     * @requires as Load.
     * @ensures  on false or exception the caller must Reset().
     * @invariant may break I1 until Load restores it.
     */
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