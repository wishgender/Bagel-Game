#pragma once
/**
 * @author laz | wishgender
 * @date Mon, Dec 21, 2026
 *       12:25:27 UTC-05:00
 * @file SceneStack.hpp
 */

//= Dependencies =//
#include "engine/Scene.hpp"
#include <cstddef>
#include <deque>
#include <memory>
#include <vector>

namespace engine {

/**
 * @brief Owns the scenes, applies queued scene changes, runs fades, and routes update/render/events.
 * 
 * @invariant
 * - **(I1)** The stack holds no null pointers; every scene in it had a successful OnEnter() and has not
 *        had OnExit.
 * - **(I2)** Queued Push/Replace/Reset requests hold non-null scenes; Transitions are sanitized (>= 0).
 * - **(I3)** m_phase == Idle implies there is no active (waiting) request. FadingOut implies exactly one
 *        active request waiting to be applied. 0 <= m_t < m_duration in a fade phase, except
 *        transiently at the tick the phase ends.
 * - **(I4)** Requests are applied strictly in FIFO order, one at a time, only from Update() (or SetRoot()).
 * - **(I5)** No scene updates run while a fade is in progress.
 * - **(I6)** Destroying the stack does NOT call OnExit (it has no context); call Clear() first.
 * Main thread only.
 */
class SceneStack {
public:
    /**
     * @brief Installs the first scene immediately, without queue or fade.
     * @param[in]      scene The root scene
     * @param[in, out] ctx   Services.
     * @return true if OnEnter() succeeded and the scene is now the only scene; false if `scene` is null or
     *         OnEnter() failed (the stack stays empty).
     * @requires the stack is empty, idle, and has no queued requests.
     * @ensures  see return
     * @invariant preserves I1-I6. 
     */
    bool SetRoot(std::unique_ptr<Scene> scene, SceneContext& ctx);

    /**
     * @brief Requests: put a scene on top; the current top is paused.
     * @param[in] scene      Scene to push; ownership transfers to the stack. Null is ignored with a log.
     * @param[in] transition Fade settings.
     * @requires none (may be called from any scene callback).
     * @ensures  the request is queued; it is applied at the end of a tick, after any earlier requests and
     *           fades. On OnEnter failure it is cancelled.
     * @invariant preserves I1-I6.
     */
    void Push(std::unique_ptr<Scene> scene, Transition transition = {});

    /**
     * @brief Requests: remove the top scene; the one below resumes. Popping the last scene empties the stack.
     * @param[in] transition Fade settings.
     * @requires none.
     * @ensures  queued; a Pop applied to an empty stack is logged and ignored.
     * @invariant preserves I1-I6.
     */
    void Pop(Transition transition = {});

    /**
     * @brief Requests: swap the top scene for another (the scenes below are untouched).
     * @param[in] scene      Replacement; ownership transfers. Null is ignored with a log.
     * @param[in] transition Fade settings.
     * @requires none.
     * @ensures  queued. On OnEnter() failure the old scene stays. On an empty stack it acts like Push.
     * @invariant preserves I1-I6.
     */
    void Replace(std::unique_ptr<Scene> scene, Transition transition = {});

    /**
     * @brief Requests: discard the entire stack and start over with one scene (e.g. quit to title).
     * @param[in] scene      New root; ownership transfers. Null is ignored with a log.
     * @param[in] transition Fade settings.
     * @requires none.
     * @ensures  queued. On OnEnter() failure the old stack stays. Otherwise every old scene gets OnExit, top first.
     * @invariant preserves I1-I6.
     */
    void Reset(std::unique_ptr<Scene> scene, Transition transition = {});

    /**
     * @brief Forwards an SDL event to the top scene.
     * @param[in]     e   Event.
     * @param[in,out] ctx Services.
     * @requires none.
     * @ensures  delivered to the top scene only when the stack is non-empty and no fade is running;
     *           otherwise dropped.
     * @invariant preserves I1-I6.
     */
    void OnEvent(const SDL_Event& e, SceneContext& ctx);

    /**
     * @brief Advances fades, runs scene updates, and applies queued requests.
     * @param[in]     dt    Tick length in seconds; >= 0.
     * @param[in,out] input This tick's input snapshot.
     * @param[in,out] ctx   Services.
     * @requires dt >= 0 and finite; called once per fixed tick, inside an Input tick.
     * @ensures  Order: advance any running fade (applying the waiting change when fade-out ends); start queued
     *           requests (instant ones apply immediately; fading ones begin); if idle, update the live scenes
     *           bottom-to-top (the top scene, plus each scene below it while the scene above returns true from
     *           UpdatesBelow); start requests made during the updates. Scenes are never updated while fading.
     * @invariant preserves I1-I6.
     * @complexity O(live scenes) plus the scenes' own cost.
     */
    void Update(double dt, Input& input, SceneContext& ctx);

    /**
     * @brief Draws the visible scenes bottom-to-top, then the fade overlay.
     * @param[in]     renderer Renderer targeting App's logical-resolution texture.
     * @param[in]     alpha    Fraction of a tick elapsed, in [0, 1].
     * @param[in,out] ctx      Services.
     * @requires none.
     * @ensures  Starts at the topmost opaque scene (or the bottom scene) and renders upward. Scenes that were not
     *           updated this frame (covered by an overlay, or any scene during a fade) get alpha 1. An empty
     *           stack clears the frame to black. A full-frame black rectangle with the current fade alpha is
     *           drawn last; the previous blend mode is restored.
     * @invariant preserves I1-I6.
     */
    void Render(SDL_Renderer* renderer, double alpha, SceneContext& ctx);

    /**
     * @brief Forwards debug-panel drawing to the top scene.
     * @param[in,out] ctx Services.
     * @requires an ImGui frame is open.
     * @ensures  calls the top scene's OnDebugUI if any.
     * @invariant preserves I1-I6.
     */
    void OnDebugUI(SceneContext& ctx);

    /**
     * @brief Draws the built-in "Scenes" debug window (stack contents, pending requests, fade state).
     * @requires an ImGui frame is open.
     * @ensures  read-only.
     * @invariant preserved (const).
     */
    void DrawDebugPanel() const;

    /**
     * @brief Exits and destroys every scene, dropping queued requests and any running fade.
     * @param[in,out] ctx Services.
     * @requires the renderer and AssetManager are still alive.
     * @ensures  every scene received OnExit() (top first) and was destroyed; the stack is empty and idle; requests
     *           queued by those OnExit() calls are dropped. Idempotent.
     * @invariant establishes I1-I3.
     */
    void Clear(SceneContext& ctx);

    /**
     * @brief Is the stack empty? 
     * @return true <=> no scene is on the stack. 
     * @requires none. 
     * @ensures see return. 
     * @invariant preserved (const).
     */
    bool Empty() const { return m_stack.empty(); }

    /**
     * @brief Number of scenes on the stack. 
     * @return count; excludes queued requests. 
     * @requires none. 
     * @ensures see return. 
     * @invariant preserved (const).
     */
    std::size_t Size() const { return m_stack.size(); }

    /**
     * @brief Number of queued requests not yet started. 
     * @return count. 
     * @requires none. 
     * @ensures see return. 
     * @invariant preserved (const).
     */
    std::size_t PendingCount() const { return m_queue.size(); }

    /**
     * @brief Is a fade (or a request waiting on its fade-out) in progress? 
     * @return true <=> not idle. 
     * @requires none. 
     * @ensures see return. 
     * @invariant preserved (const).
     */
    bool Transitioning() const { return m_phase != Phase::Idle; }

    /**
     * @brief Current fade-to-black strength. 
     * @return 0 (clear) to 1 (black). 
     * @requires none. 
     * @ensures 0 <= result <= 1. 
     * @invariant preserved (const).
     */
    float FadeAlpha() const;

    /**
     * @brief The top scene. 
     * @return pointer owned by the stack, or nullptr if empty; valid until the next applied request. 
     * @requires none. 
     * @ensures see return. 
     * @invariant preserved (const).
     */
    const Scene* Top() const { return m_stack.empty() ? nullptr : m_stack.back().get(); }
    
private:
    enum class Phase { Idle, FadingOut, FadingIn };

    /** A queued scene change. Invariant: `scene` is non-null unless kind == Pop. */
    struct Op {
        enum class Kind { Push, Pop, Replace, Reset };
        Kind                   kind = Kind::Pop;
        std::unique_ptr<Scene> scene;
        Transition             transition;
    };

    /**
     * @brief Validates and queues a request.
     * @param[in] kind Operation.
     * @param[in] scene Scene (null for Pop).
     * @param[in] t Fade settings (negatives/NaN become 0).
     * @requires none.
     * @ensures queued unless a needed scene is null (logged).
     * @invariant preserves I2
     */
    void Enqueue(Op::Kind kind, std::unique_ptr<Scene> scene, Transition t);

    /**
     * @brief Performs one change with its lifecycle callbacks.
     * @param[in, out] op Request; its scene is moved out on success.
     * @param[in, out] ctx Services.
     * @return true if applied; false if cancelled (OnEnter() failed, or Pop on an empty stack).
     * @requires not called from inside a scene callback.
     * @ensures  
     *  - Push: enter, pause old top, push. 
     *  - Replace: enter, exit old top, push.
     *  - Reset: enter, exit all (top first), push.
     *  - Pop: exit top, resume the new top.
     *  The stack is unchanged when it returns false.
     * @invariant preserves I1
     */
    bool Apply(Op& op, SceneContext& ctx);

    /**
     * @brief Advances a running fade by dt.
     * @param[in] dt Seconds.
     * @param[in, out] ctx Services.
     * @requires dt >= 0.
     * @ensures  when fade-out ends, the waiting request is applied (cancelled changes 
     *           still fade back in) and fade-in begins or the stack goes idle.
     * @invariant preserves I3
     */
    void AdvanceTransition(double dt, SceneContext& ctx);

    /**
     * @brief Starts queued requests while idle.
     * @param[in, out] ctx Services.
     * @requires none.
     * @ensures  instant requests are applied; the first request with a fade-out becomes
     *           the active one and stops the loop.
     * @invariant preserves I3-I4
     */
    void StartPending(SceneContext& ctx);

    /**
     * @brief Index of the lowest scene that updates this tick.
     * @return top index, lowered while the scene above returns true from UpdatesBelow().
     * @requires the stack is non-empty
     * @ensures  0 <= result < Size().
     * @invariant preserved (const).
     */
    std::size_t FirstLive() const;

    std::vector<std::unique_ptr<Scene>> m_stack;
    std::deque<Op> m_queue;
    Op     m_active;
    Phase  m_phase    = Phase::Idle;
    double m_t        = 0.0;
    double m_duration = 0.0;
};

} //= namespace engine