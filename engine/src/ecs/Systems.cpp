//= laz | wishgender
//= Sun, Dec 13, 2026
//= 20:30:56 UTC-05:00
//= engine\src\ecs\Systems.cpp

//= Dependencies =//
#include "engine/Systems.hpp"
#include <algorithm>
#include <cmath>

namespace engine {

MoveResult MoveEntity(const Tilemap& map, Transform& t, const Collider& c,
                      SDL_FPoint delta, bool dropThrough) {
    SDL_FRect box = WorldBox(t, c);
    const MoveResult result = MoveAndCollide(map, box, delta, dropThrough);
    t.pos.x = box.x - c.local.x;
    t.pos.y = box.y - c.local.y;
    return result;
}

void SnapshotTransforms(entt::registry& reg) {
    reg.view<Transform>().each([](Transform& t) { t.prev = t.pos; });
}

void UpdateAnimators(entt::registry& reg, double dt) {
    reg.view<Animator, Sprite>().each([dt](Animator& animator, Sprite& sprite) {
        animator.Update(dt);
        sprite.frame = animator.Frame();
    });
}

void ReapDead(entt::registry& reg) {
    //= collect first: destroying while iterating the view would invalidate it.
    std::vector<entt::entity> dead;
    for (const entt::entity e : reg.view<Dead>()) dead.push_back(e);
    reg.destroy(dead.begin(), dead.end());
}

void SpriteRenderer::Draw(const entt::registry& reg, SDL_Renderer* renderer, SDL_FPoint cam,
                          float viewW, float viewH, double alpha) {
    m_items.clear();
    const float a = static_cast<float>(alpha);

    reg.view<const Transform, const Sprite>().each(
        [&](entt::entity e, const Transform& t, const Sprite& s) {
            if (!s.visible || !s.atlas || s.frame < 0 || s.frame >= s.atlas->FrameCount()) return;

            const SDL_FPoint anchor = t.Interpolated(a);
            const SDL_FPoint topLeft{anchor.x + s.origin.x, anchor.y + s.origin.y};
            const SDL_FPoint size = s.atlas->FrameSize(s.frame);

            const float sx = topLeft.x - cam.x;
            const float sy = topLeft.y - cam.y;
            if (sx + size.x <= 0.0f || sy + size.y <= 0.0f || sx >= viewW || sy >= viewH) return;

            m_items.push_back({s.layer, anchor.y, e, topLeft, &s});
        }
    );

    std::sort(m_items.begin(), m_items.end(), [](const Item& l, const Item& r) {
        if (l.layer != r.layer)      return l.layer < r.layer;
        if (l.anchorY != r.anchorY)  return l.anchorY < r.anchorY;
        return entt::to_integral(l.entity) < entt::to_integral(r.entity);
    });

    for (const Item& item : m_items) {
        item.sprite->atlas->Draw(renderer, item.sprite->frame,
                                 item.topLeft.x - cam.x, item.topLeft.y - cam.y,
                                 item.sprite->flipX);
    }
}

void DrawColliders(const entt::registry& reg, SDL_Renderer* renderer, SDL_FPoint cam, double alpha) {
    const float a = static_cast<float>(alpha);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);

    reg.view<const Transform, const Collider>().each([&](const Transform& t, const Collider& c) {
        const SDL_FPoint p = t.Interpolated(a);
        const SDL_FRect rect{std::round(p.x + c.local.x - cam.x),
                             std::round(p.y + c.local.y - cam.y),
                             c.local.w, c.local.h};
        SDL_SetRenderDrawColor(renderer, 80, 220, 120, 90);
        SDL_RenderFillRect(renderer, &rect);
        SDL_SetRenderDrawColor(renderer, 80, 220, 120, 255);
        SDL_RenderRect(renderer, &rect);
    });

    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
}

} //= namespace engine