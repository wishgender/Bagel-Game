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
     * @brief Moves an entity by `delta` with tile collision.
     * @param[in]     map         Collision grid.
     * @param[in,out] t           Entity transform; only pos changes.
     * @param[in]     c           Entity collider (relative to the anchor).
     * @param[in]     delta       Pixels to move this call (x then y). Finite.
     * @param[in]     dropThrough Ignore one-way tiles.
     * @return which sides were hit, exactly as MoveAndCollide defines them.
     * @requires map valid; c satisfies its invariant; delta finite; |t.pos| < 4096 (so the position round trip
     *           stays far below the 1e-3 px tolerance); the entity does not start embedded in solid tiles.
     * @ensures  t.pos is updated so the world box equals MoveAndCollide's result; t.prev is NOT touched.
     * @invariant map and c unchanged.
     * @see      SnapshotTransforms
     */
    MoveResult MoveEntity(const Tilemap& map, Transform& t, const Collider& c, SDL_FPoint delta,
                          bool dropThrough = false);
    
    /**
     * @brief Records each entity's current position for interpolation.
     * @param[in,out] reg Registry to update.
     * @requires called exactly once per fixed tick, before anything moves entities this tick.
     * @ensures  every Transform has prev == pos.
     * @invariant only Transform::prev is written.
     * @complexity O(entities with Transform).
     */
    void SnapshotTransforms(entt::registry& reg);

    /**
     * @brief Advances animators and pushes their current frame into the entity's Sprite.
     * @param[in,out] reg Registry to update.
     * @param[in]     dt  Tick length in seconds; >= 0 and finite.
     * @requires dt >= 0 and finite; each Animator's Animation is still alive.
     * @ensures  entities with both Animator and Sprite: animator advanced by dt and sprite.frame ==
     *           animator.Frame() (-1 if nothing is playing). Entities with only one are untouched.
     * @invariant only Animator state and Sprite::frame are written.
     * @complexity O(animated entities).
     */
    void UpdateAnimators(entt::registry& reg, double dt);

    /**
     * @brief Destroys every entity tagged Dead.
     * @param[in,out] reg Registry to update.
     * @requires not called while iterating a view over `reg`.
     * @ensures  no entity carries Dead afterwards; handles to destroyed entities are invalid.
     * @invariant untagged entities are untouched.
     * @complexity O(entities tagged Dead).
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
         * @brief Draws all visible, in-view Sprites in layer order with interpolation.
         * @param[in] reg      Registry to read; not modified.
         * @param[in] renderer Renderer the sprites' atlases were loaded with.
         * @param[in] camera   View top-left in level pixels (typically Camera::Interpolated).
         * @param[in] viewW,viewH View size in pixels; >= 0.
         * @param[in] alpha    Fraction of a tick elapsed, in [0, 1].
         * @requires every Sprite satisfies its invariant; `reg` is not modified during the call.
         * @ensures  sprites with a null atlas, frame -1, an out-of-range frame, or visible == false are skipped, as
         *           are sprites wholly outside the view; the rest are drawn in order of (layer, interpolated anchor
         *           y, entity id) at their interpolated anchor + origin. No component is modified.
         * @invariant `reg` unchanged (const).
         * @complexity O(n log n) in the number of visible sprites.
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
     * @param[in] reg      Registry to read.
     * @param[in] renderer Live renderer.
     * @param[in] camera   View top-left in level pixels.
     * @param[in] alpha    Fraction of a tick elapsed, in [0, 1].
     * @requires renderer is live.
     * @ensures  every entity with Transform and Collider is drawn at its interpolated position; the blend mode
     *           is left as NONE (not restored) and the draw color is unspecified.
     * @invariant `reg` unchanged (const).
     * @complexity O(colliders).
     */
    void DrawColliders(const entt::registry& reg, SDL_Renderer* renderer, SDL_FPoint camera, double alpha);
} //= namespace engine