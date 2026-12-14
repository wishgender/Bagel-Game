#pragma once
//= laz | wishgender
//= Sun, Dec 13, 2026
//= 20:07:44 UTC-05:00
//= engine\include\engine\Systems.hpp

//= Dependencies =//
#include "engine/Collision.hpp"
#include "engine/Components.hpp"
#include <entt/entity/registry.hpp>
#include <vector>

namespace engine {

    /**
     * Intended order within one fixed tick:
     *      SnapshotTransforms  ->  game systems that move entities (MoveEntity, AI, ...)
     *                          ->  UpdateAnimators  -> ReapDead
     * Per rendered frame: SpriteRenderer::Draw (between the background and foreground tile passes).
     */

    /**
     * @brief Moves an entity by `delta` with tile collision
     * @requires map satisfies Tilemap's invariant; c satisfies Collider's invariant; delta finite;
     *           t.pos has magnitude < 4096 (so the position round trip stays far below the 1e-3 px
     *           collision tolerance); the entity does not start embedded in solid tiles.
     * @ensures  t.pos is updated so the world box equals MoveAndCollide's result for that delta; t.prev
     *           is NOT touched (call SnapshotTransforms once per tick before moving). Returns which
     *           sides were hit, exactly as MoveAndCollide defines them.
     * @invariant map unchanged; c unchanged.
     */
    MoveResult MoveEntity(const Tilemap& map, Transform& t, const Collider& c, SDL_FPoint delta,
                          bool dropThrough = false);
    
    /**
     * @brief Records each entity's current position for interpolation.
     * @requires called exactly once per fixed tick, before anything moves entities this tick.
     * @ensures  every Transform has prev == pos.
     * @invariant only Transform::prev is written.
     */
    void SnapshotTransforms(entt::registry& reg);

    /**
     * @brief Advances animators and pushes their current frame into the entity's Sprite.
     * @requires dt >= 0 and finite; each Animator satisfies its invariant (its Animation is still alive).
     * @ensures  for every entity with both Animator and Sprite: the animator advanced by dt and
     *           sprite.frame == animator.Frame() (-1 if nothing is playing). Entities with only one of
     *           the two are untouched.
     * @invariant only Animator state and Sprite::frame are written.
     */
    void UpdateAnimators(entt::registry& reg, double dt);

    /**
     * @brief Destroys every entity tagged Dead.
     * @requires not called while iterating a view over `reg`.
     * @ensures  no entity carries Dead afterwards; entities without the tag are untouched; handles to
     *           destroyed entities are invalid.
     * @invariant none beyond the above.
     */
    void ReapDead(entt::registry& reg);

    /**
     * @brief Draws all visible Sprites in layer order, with interpolation and view culling.
     *        Holds a scratch buffer reused across frames to avoid per-frame allocation.
     * 
     * @invariant the scratch buffer is empty or stale between calls; it never outlives a Draw call's
     *            meaning (it is cleared at the start of every Draw).
     */
    class SpriteRenderer {
    public:
        /**
         * @brief Draws every visible, in-view sprite.
         * @requires renderer is the one the sprites' atlases were loaded with; camera is the view's
         *           top-left in level pixels (typically Camera::Interpolated); viewW, viewH >= 0;
         *           0 <= alpha <= 1; every Sprite satisfies its invariant; `reg` is not modified
         *           during the call.
         * @ensures  Sprites with a null atlas, frame -1, an out-of-range frame, or visible == false are
         *           skipped, as are sprites wholly outside the view. The rest are drawn in order of
         *           (layer, interpolated anchor y, entity id), each at its interpolated anchor + origin.
         *           No component is modified.
         * @invariant `reg` unchanged (const).
         */
        void Draw(const entt::registry& reg, SDL_Renderer* renderer, SDL_FPoint camera,
                  float viewW, float viewH, double alpha);

    private:
        /** One sprite queued for drawing. Invariant: `sprite` points into `reg`'s storage and is valid only during Draw. */
        struct Item {
            int           layer;
            float         anchorY;
            entt::entity  entity;
            SDL_FPoint    topLeft; //= level pixels, interpolated
            const Sprite* sprite;
        };
        std::vector<Item> m_items;
    };

    /**
     * @brief Debug overlay: draws every Collider as a translucent box with an outline.
     * @requires renderer is live; camera is the view's top-left in level pixels; 0 <= alpha <= 1.
     * @ensures  every entity with Transform and Collider is drawn at its interpolated position; the
     *           blend mode is left as NONE (not restored to its previous value) and the draw color is
     *           unspecified. No component is modified.
     * @invariant `reg` unchanged (const).
     */
    void DrawColliders(const entt::registry& reg, SDL_Renderer* renderer, SDL_FPoint camera, double alpha);
} //= namespace engine