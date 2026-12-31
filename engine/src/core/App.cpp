//= laz | wishgender
//= Sat, Dec 05, 2026
//= 17:08:25 UTC-05:00
//= engine\src\core\App.cpp

//= Dependencies =//
#include "engine/App.hpp"
#include "engine/AssetManager.hpp"
#include "engine/DebugUI.hpp"
#include <algorithm>
#include <cmath>

namespace engine {

namespace {

/**
 * @brief Picks the asset root directory.
 * @param[in] cfg Startup settings; only assetRoot is read.
 * @return cfg.assetRoot if non-empty; otherwise "<executable dir>/assets/" ("assets/" relative to the
 *         current directory if SDL can't report the executable path).
 * @requires SDL is initialized (SDL_GetBasePath is used).
 * @ensures  the result is never empty.
 * @invariant pure apart from reading SDL's cached base path.
 */
std::string AssetRoot(const AppConfig& cfg) {
    if (!cfg.assetRoot.empty()) return cfg.assetRoot;
    const char* base = SDL_GetBasePath();
    return std::string(base ? base : "") + "assets/";
}

/**
 * @brief Where the logical frame lands inside the window.
 * @param[in] outW,outH         Window render-output size in pixels. Must be > 0.
 * @param[in] logicalW,logicalH Logical frame size in pixels. Must be > 0.
 * @return Destination rect in window pixels: centered, logical aspect ratio, offset floored to whole
 *         pixels. The scale is a whole number when the window is at least logical size, otherwise a
 *         fractional fit.
 * @requires all four arguments > 0.
 * @ensures  the rect never exceeds the window when the window is smaller than the logical size.
 * @invariant pure.
 */
SDL_FRect ComputePresentRect(int outW, int outH, int logicalW, int logicalH) {
    float scale = std::min(static_cast<float>(outW) / static_cast<float>(logicalW),
                           static_cast<float>(outH) / static_cast<float>(logicalH));
    if (scale >= 1.0f) scale = std::floor(scale);

    const float w = static_cast<float>(logicalW) * scale;
    const float h = static_cast<float>(logicalH) * scale;
    return {std::floor((static_cast<float>(outW) - w) * 0.5f),
            std::floor((static_cast<float>(outH) - h) * 0.5f), w, h};
}

} //= namespace

int App::Run(Game& game) {
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) {
        SDL_Log("SDL_Init failed: %s", SDL_GetError());
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Error: SDL init failed", SDL_GetError(), nullptr);
        return 1;
    }

    SDL_Window* window = SDL_CreateWindow(
        m_cfg.title.c_str(), m_cfg.windowWidth, m_cfg.windowHeight,
        SDL_WINDOW_RESIZABLE);
    SDL_Renderer* renderer = window ? SDL_CreateRenderer(window, nullptr) : nullptr;
    if (!window || !renderer) {
        SDL_Log("Window/renderer creation failed: %s", SDL_GetError());
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Error: Window/renderer creation failed", SDL_GetError(), nullptr);
        if (window) SDL_DestroyWindow(window); //= renderer is null on this path
        SDL_Quit();
        return 1;
    }
    SDL_SetRenderVSync(renderer, 1);

    //= The game draws into this logical-resolution target; App scales it to the window and puts
    //= debug UI on top at window resolution.
    SDL_Texture* gameTarget = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32,
                                                SDL_TEXTUREACCESS_TARGET,
                                                m_cfg.logicalWidth, m_cfg.logicalHeight);
    if (!gameTarget) {
        SDL_Log("Render target creation failed: %s", SDL_GetError());
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Error: Render target creation failed", SDL_GetError(), nullptr);
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }
    SDL_SetTextureScaleMode(gameTarget, SDL_SCALEMODE_NEAREST); //= crisp pixel art
    SDL_SetTextureBlendMode(gameTarget, SDL_BLENDMODE_NONE);

    //= initialize audio manager

    
    int exitCode = 0;
    {
        //= Scoped so both are destroyed BEFORE the renderer (reverse order: debug UI, then assets).
        AssetManager assets(renderer, AssetRoot(m_cfg));
        DebugUI debug;
        if (!debug.Init(window, renderer)) {
            SDL_Log("Debug UI unavailable: pause/step/time-scale hotkeys still work");
        }

        if (!game.OnInit(renderer, assets)) {
            exitCode = 1;
        } else {
            Input input;

            const double dt = 1.0 / m_cfg.tickRate;
            const double freq = static_cast<double>(SDL_GetPerformanceFrequency());
            Uint64 prev = SDL_GetPerformanceCounter();
            double accumulator = 0.0;
            bool running = true;

            /**
             * @brief (local lambda in Run) Runs one fixed tick.
             * @return nothing.
             * @requires inside the main loop; `input` and `game` are live.
             * @ensures  Input::BeginTick, Game::Update(dt), Input::EndTick run in that order, once.
             * @invariant dt is constant for the whole run.
             */
            auto runTick = [&] {
                input.BeginTick();
                game.Update(dt, input);
                input.EndTick();
            };

            while (running) {
                const Uint64 now = SDL_GetPerformanceCounter();
                const double rawFrame = static_cast<double>(now - prev) / freq; //= real seconds
                prev = now;

                DebugState& ds = debug.State();

                //= Time scale changes how fast real time feeds the accumulator, never dt itself.
                //= Clamp AFTER scaling so catch-up stays bounded (a long stall can't burst ticks).
                double frameTime = ds.paused
                    ? 0.0
                    : rawFrame * static_cast<double>(std::clamp(ds.timeScale, kMinTimeScale, kMaxTimeScale));
                frameTime = std::min(frameTime, 0.25);
                accumulator += frameTime;

                SDL_Event e;
                while (SDL_PollEvent(&e)) {
                    if (e.type == SDL_EVENT_QUIT) running = false;
                    debug.ProcessEvent(e);
                    if (debug.ShouldBlock(e)) continue;
                    input.OnEvent(e);
                    game.OnEvent(e);
                }

                int ticks = 0;
                if (ds.paused) {
                    for (; ds.pendingSteps > 0; --ds.pendingSteps) { runTick(); ++ticks; }
                } else {
                    ds.pendingSteps = 0; //= steps only apply while paused
                    while (accumulator >= dt) { runTick(); accumulator -= dt; ++ticks; }
                }
                //= while paused, show the exact simulation state, not a blend that never occurs.
                const double alpha = ds.paused ? 1.0 : accumulator / dt;

                //= 1) the game draws its logical frame
                SDL_SetRenderTarget(renderer, gameTarget);
                game.Render(renderer, alpha);
                SDL_SetRenderTarget(renderer, nullptr);

                //= 2) Scale it to the window, letterboxed.
                int outW = 0, outH = 0;
                SDL_GetRenderOutputSize(renderer, &outW, &outH);
                SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
                SDL_RenderClear(renderer);
                if (outW > 0 && outH > 0) {
                    const SDL_FRect dst = ComputePresentRect(outW, outH,
                                                             m_cfg.logicalWidth, m_cfg.logicalHeight);
                    SDL_RenderTexture(renderer, gameTarget, nullptr, &dst);
                }

                //= 3) Debug UI on top, at window resolution.
                if (debug.Available() && ds.visible) {
                    debug.BeginFrame();
                    debug.DrawPanels(assets);
                    game.OnDebugUI();
                    debug.EndFrame(renderer);
                }

                SDL_RenderPresent(renderer);
                debug.RecordFrame(rawFrame * 1000.0, ticks);
            }

            game.OnShutdown();
            input.Shutdown(); //= before SDL_Quit
        }
    } //= ~DebugUI, then ~AssetManager
    SDL_DestroyTexture(gameTarget);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return exitCode;
}

} // namespace engine