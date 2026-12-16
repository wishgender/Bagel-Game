/**
 * @author laz | wishgender
 * @date Wed, Dec 16, 2026
 *       12:56:05 UTC-05:00
 * @file SpriteAttach.cpp
 */

//= Dependencies =//
#include "engine/SpriteAttach.hpp"
#include "engine/AssetManager.hpp"
#include <cmath>

namespace engine {

namespace {

/**
 * @brief Finds a usable custom field on an LDtk instance.
 * @param[in] ent LDtk instance.
 * @param[in] name Field name, case-sensitive.
 * @return the field's JSON value, or nullptr if the field is absent or null (LDtk stores unset fields as null).
 * @requires none.
 * @ensures  the pointer stays valid as long as `ent` does.
 * @invariant pure.
 */
const nlohmann::json* Field(const LdtkEntity& ent, const char* name) {
    const auto it = ent.fields.find(name);
    if (it == ent.fields.end() || it->second.is_null()) return nullptr;
    return &it->second;
}

/**
 * @brief Parses an anchor name.
 * @param[in] name Case-sensitive: "BottomCenter", "Center", or "TopLeft".
 * @param[out] out Receives the anchor on success; untouched on failure.
 * @return true if `name` was recognized.
 * @requires none.
 * @ensures see @return.
 * @invariant pure.
 */
bool ParseAnchor(const std::string& name, SpriteAnchor& out) {
    if (name == "BottomCenter") { out = SpriteAnchor::BottomCenter; return true; }
    if (name == "Center")       { out = SpriteAnchor::Center;       return true; }
    if (name == "TopLeft")      { out = SpriteAnchor::TopLeft;      return true; }
    return false;
}

}//= namespace

SDL_FPoint SpriteOrigin(SDL_FPoint frameSize, SpriteAnchor anchor) {
    switch (anchor) {
    case SpriteAnchor::BottomCenter:
        return {-std::floor(frameSize.x * 0.5f), -frameSize.y};
    case SpriteAnchor::Center:
        return {-std::floor(frameSize.x * 0.5f), -std::floor(frameSize.y * 0.5f)};
    case SpriteAnchor::TopLeft:
        return {0.0f, 0.0f};
    }
    return {0.0f, 0.0f}; //= unreachable for valid enum values
}

bool AttachSprite(entt::registry& reg, entt::entity e, const Atlas* atlas, const SpriteOptions& opt) {
    if (!reg.valid(e)) return false;
    if (!atlas || atlas->FrameCount() == 0) {
        SDL_Log("AttachSprite: missing or empty atlas; entity left without a sprite");
        return false;
    }

    /// Resolve the animation first so a bad tag degrades to a static sprite instead of failing.
    const Animation* anim = nullptr;
    if (!opt.animation.empty()) {
        anim = atlas->FindAnimation(opt.animation);
        if (!anim) SDL_Log("AttachSprite: atlas has no animation tag '%s'; showing a static frame",
                           opt.animation.c_str());
    }

    Sprite sprite;
    sprite.atlas = atlas;
    sprite.flipX = opt.flipX;
    sprite.layer = opt.layer;

    if (anim) {
        Animator animator;
        animator.Play(anim, opt.loop);
        /// first frame now, so nothing blanks before the first tick.
        sprite.frame = animator.Frame();
        reg.emplace_or_replace<Animator>(e, animator);
    } else {
        const bool inRange = opt.staticFrame >= 0 && opt.staticFrame < atlas->FrameCount();
        if (!inRange) SDL_Log("AttachSprite: staticFrame %d is out of range; using frame 0", opt.staticFrame);
        sprite.frame = inRange ? opt.staticFrame : 0;
        /// a stale animator would overwrite the static frame
        reg.remove<Animator>(e);
    }

    sprite.origin = SpriteOrigin(atlas->FrameSize(sprite.frame), opt.anchor);
    reg.emplace_or_replace<Sprite>(e, sprite);
    return true;
}

bool AttachSpriteFromFields(entt::registry& reg, entt::entity e, AssetManager& assets,
                            const LdtkEntity& ent, const SpriteOptions& defaults) {
    const nlohmann::json* spriteField = Field(ent, "sprite");
    /// no sprite configured: normal
    if (!spriteField) return false;
    if (!spriteField->is_string()) {
        SDL_Log("Entity '%s': 'sprite' field must be a String; ignored", ent.id.c_str());
        return false;
    }
    const std::string path = spriteField->get<std::string>();
    if (path.empty()) return false;

    SpriteOptions opt = defaults;
    if (const nlohmann::json* f = Field(ent, "animation")) {
        if (f->is_string()) opt.animation = f->get<std::string>();
        else SDL_Log("Entity '%s': 'animation' field must be a String; ignored", ent.id.c_str());
    }
    if (const nlohmann::json* f = Field(ent, "layer")) {
        if (f->is_number_integer()) opt.layer = f->get<int>();
        else SDL_Log("Entity '%s': 'layer' field must be an Integer; ignored", ent.id.c_str());
    }
    if (const nlohmann::json* f = Field(ent, "flipX")) {
        if (f->is_boolean()) opt.flipX = f->get<bool>();
        else SDL_Log("Entity '%s': 'flipX' field must be a Boolean; ignored", ent.id.c_str());
    }
    if (const nlohmann::json* f = Field(ent, "anchor")) {
        if (f->is_string() || !ParseAnchor(f->get<std::string>(), opt.anchor))
            SDL_Log("Entity '%s': 'anchor' must be BottomCenter, Center, or TopLeft; ignored", ent.id.c_str());
    }

    const Atlas* atlas = assets.GetAtlas(path);             /// logs on failure
    if (!atlas) return false;
    return AttachSprite(reg, e, atlas, opt);
}

bool PlayAnimation(entt::registry& reg, entt::entity e, const std::string& tag, bool loop, bool restart) {
    if (!reg.valid(e)) return false;

    Sprite* sprite = reg.try_get<Sprite>(e);
    if (!sprite || !sprite->atlas) return false;

    const Animation* anim = sprite->atlas->FindAnimation(tag);
    if (!anim) return false;                                /// deliberately silent: callers may poll

    Animator& animator = reg.get_or_emplace<Animator>(e);
    animator.Play(anim, loop, restart);
    sprite->frame = animator.Frame();
    return true;
}

} //= namespace engine