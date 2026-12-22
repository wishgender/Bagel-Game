#pragma once
/**
 * @author laz | wishgender
 * @date Tue, Dec 15, 2026
 *       11:10 UTC-05:00
 * @file C:\Users\Laz\source\git\bagel-game\engine\include\engine\SpriteAttach.hpp
 */

//= Dependencies =//
#include "engine/Components.hpp"
#include "engine/Ldtk.hpp"
#include <SDL3/SDL.h>
#include <entt/entity/registry.hpp>
#include <string>

namespace engine {

class AssetManager;

/**
 * @brief where an entity's anchor sits inside its sprite frame.
 * @note BottomCenter matches the engine's feet-anchored Transform and is the right choice for
 *       characters and most props. In LDtk, an Enum field with these exact value names works for the
 *       "anchor" custom field.
 */
enum class SpriteAnchor {
    BottomCenter, ///< anchor at the middle of the frame's bottom edge (feet)
    Center,       ///< anchor at the frame's center
    TopLeft       ///< anchor at the frame's top-left corner
};

/**
 * @brief Options for AttachSprite
 * 
 * @invariant 
 * - **(I1)** staticFrame is meaningful only when no animation ends up playing.
 * - **(I2)** An empty `animation` means "no animation": the sprite shows `staticFrame`.
 * - **(I3)** `layer` follows Sprite's ordering rule: higher draws on top.
 */
struct SpriteOptions {
    ///Where the entity's anchor sits in the frame. Default: feet (bottom-center).
    SpriteAnchor anchor = SpriteAnchor::BottomCenter;
    ///Aseprite tag to start playing (case-sensitive). Empty = none.
    std::string animation;
    /// wrap around at the end (true) or hold the last frame (false).
    bool        loop = true;
    /// Draw layer; higher draws on top (see Sprite::layer).
    int         layer = 0;
    /// Mirror horizontally within the frame.
    bool        flipX = false;
    /// Frame shown when no animation plays; 0 <= staticFrame < atlas->FrameCount().
    int         staticFrame = 0;
};

/**
 * @brief Offset from an entity's anchor to the top-left of its untrimmed sprite frame.
 * @param[in] frameSize Untrimmed frame size in pixels (width, height); each > 0
 * @param[in] anchor    Where the anchor sits in the frame
 * @return the value for Sprite::origin: BottomCenter gives {-floor(w/2), -h}; Center gives
 *         {-floor(w/2), -floor(h/2)}; TopLeft gives {0, 0}. Horizontal and vertical halves are floored to
 *         whole pixels so rendering stays pixel-aligned.
 * @requires frameSize.x > 0 and frameSize.y > 0.
 * @ensures  every component is <= 0 and a whole number for whole-number frame sizes.
 * @invariant pure.
 */
SDL_FPoint SpriteOrigin(SDL_FPoint frameSize, SpriteAnchor anchor);

/**
 * @brief Gives an entity a Sprite (and an Animator when an animation is found).
 * @param[in,out] reg   Registry holding the entity.
 * @param[in]     e     Entity to modify. If it is not valid, nothing happens.
 * @param[in]     atlas Borrowed sprite sheet (typically from AssetManager::GetAtlas). May be null.
 *                      Must stay loaded for as long as the entity references it; AssetManager unload or
 *                      shutdown invalidates it.
 * @param[in]     opt   Anchor, initial animation, layer, flip, and static frame.
 * @return true if a Sprite was attached; false if `e` is invalid or `atlas` is null or empty, in which
 *         case the entity is unchanged (a missing animation tag is NOT a failure).
 * @requires `reg` is live.
 * @ensures  On true, the entity has a Sprite with atlas, layer, flipX, visible == true, origin computed from
 *           the shown frame's untrimmed size and opt.anchor, and frame set to the first frame to show (so
 *           nothing blanks before the first tick). If opt.animation names an existing tag, the entity also
 *           has an Animator playing it (looping per opt.loop) and the sprite shows its first frame.
 *           Otherwise any previous Animator is removed and the sprite shows opt.staticFrame (0 if that is
 *           out of range, with a log). A missing tag is logged. An earlier Sprite is fully replaced. On
 *           false, nothing is changed.
 * @invariant touches only the Sprite and Animator components of `e`.
 * @note     All frames of an Aseprite export share one canvas size, so the origin is computed once from the
 *           shown frame. Trimming does not matter: FrameSize reports the untrimmed size.
 * @see      PlayAnimation, UpdateAnimators
 */
bool AttachSprite(entt::registry& reg, entt::entity e, const Atlas* atlas, const SpriteOptions& opt = {});

/**
 * @brief Like AttachSprite, but reads the sprite settings from the LDtk instance's custom fields.
 *
 * Recognized fields (all optional; others are ignored):
 *   - `sprite`    String   asset path of an Aseprite JSON export (relative to the asset root). If absent,
 *                          empty, null, or not a string, nothing is attached.
 *   - `animation` String   starting tag.
 *   - `layer`     Integer  draw layer.
 *   - `flipX`     Boolean  mirror horizontally.
 *   - `anchor`    String or Enum   "BottomCenter", "Center", or "TopLeft".
 *
 * @param[in,out] reg      Registry holding the entity.
 * @param[in]     e        Entity to modify.
 * @param[in,out] assets   Asset cache the atlas is loaded from (blocking disk I/O on the first use of a path).
 * @param[in]     ent      The LDtk instance whose fields are read.
 * @param[in]     defaults Values used for any field the instance does not set (a type-level default).
 * @return true if a sprite was attached; false if no usable `sprite` field exists, the atlas failed to load
 *         (logged by the asset manager), or AttachSprite failed. Returning false for "no sprite field" is
 *         normal, not an error.
 * @requires `reg` and `assets` are live.
 * @ensures  fields override `defaults`; a field of the wrong JSON type, or an unknown anchor name, is logged
 *           and ignored. When it returns true, the postconditions of AttachSprite hold.
 * @invariant touches only the Sprite and Animator components of `e`; `ent` is not modified.
 * @note     Call during spawning (loading), not per frame, because of the possible disk access.
 */
bool AttachSpriteFromFields(entt::registry& reg, entt::entity e, AssetManager& assets,
                            const LdtkEntity& ent, const SpriteOptions& defaults = {});


/**
 * @brief Switches an entity to another animation of its own atlas, by tag name.
 * @param[in,out] reg     Registry holding the entity.
 * @param[in]     e       Entity to modify.
 * @param[in]     tag     Aseprite tag name, case-sensitive.
 * @param[in]     loop    Wrap around at the end (true) or hold the last frame (false).
 * @param[in]     restart Restart even if that animation is already playing (e.g. re-trigger an attack).
 * @return true if the entity has a Sprite with an atlas that contains `tag` and the animation is now
 *         selected; false otherwise (invalid entity, no Sprite or atlas, or unknown tag), in which case
 *         nothing changes. Unknown tags are not logged, so calling this every tick is safe.
 * @requires `reg` is live.
 * @ensures  On true, the entity has an Animator (created if needed) playing `tag`, and sprite.frame already
 *           shows the animation's current frame. Replaying the current animation without `restart` changes
 *           nothing, so it is safe to call every tick.
 * @invariant touches only the Animator of `e` and Sprite::frame.
 * @complexity O(1) average (one hash lookup of `tag`).
 */
bool PlayAnimation(entt::registry& reg, entt::entity e, const std::string& tag,
                   bool loop = true, bool restart = false);

} //= namespace engine