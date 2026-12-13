//= laz | wishgender
//= Sat, Dec 05, 2026
//= 17:08:25 UTC-05:00
//= engine\src\core\App.cpp

//= Dependencies =//
#include "engine/App.hpp"
#include "engine/AssetManager.hpp"

namespace engine {

namespace {

/**
 * @brief Picks the asset root directory.
 * @requires SDL is initialized (SDL_GetBasePath is used).
 * @ensures  Returns cfg.assetRoot if non-empty; otherwise "<executable directory>/assets/"
 *           ("assets/" relative to the current directory if SDL can't report the executable path).
 * @invariant pure apart from reading SDL's cached base path.
 */
std::string AssetRoot(const AppConfig& cfg) {
    if (!cfg.assetRoot.empty()) return cfg.assetRoot;
    const char* base = SDL_GetBasePath();
    return std::string(base ? base : "") + "assets/";
}

} //= namespace

int App::Run(Game& game) {
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) {
        SDL_Log("SDL_Init failed: %s", SDL_GetError());
        return 1;
    }

    SDL_Window* window = SDL_CreateWindow(
        m_cfg.title.c_str(), m_cfg.windowWidth, m_cfg.windowHeight,
        SDL_WINDOW_RESIZABLE);
    SDL_Renderer* renderer = window ? SDL_CreateRenderer(window, nullptr) : nullptr;
    if (!window || !renderer) {
        SDL_Log("Window/renderer creation failed: %s", SDL_GetError());
        if (window) SDL_DestroyWindow(window); //= renderer is null on this path
        SDL_Quit();
        return 1;
    }

    SDL_SetRenderVSync(renderer, 1);
    //= Render at a small internal resolution and scale up by whole-number factors,
    //= with letterboxing. Keeps pixel art crisp.
    SDL_SetRenderLogicalPresentation(renderer, m_cfg.logicalWidth, m_cfg.logicalHeight,
                                     SDL_LOGICAL_PRESENTATION_INTEGER_SCALE);
    
    int exitCode = 0;
    {
        //= Scoped so it is destroyed BEFORE the renderer: textures need a live renderer to be freed.
        AssetManager assets(renderer, AssetRoot(m_cfg));

        if (!game.OnInit(renderer, assets)) {
            exitCode = 1;
        } else {
            Input input;

            const double dt = 1.0 / m_cfg.tickRate;
            const double freq = static_cast<double>(SDL_GetPerformanceFrequency());
            Uint64 prev = SDL_GetPerformanceCounter();
            double accumulator = 0.0;
            bool running = true;

            while (running) {
                const Uint64 now = SDL_GetPerformanceCounter();
                double frameTime = static_cast<double>(now - prev) / freq;
                prev = now;

                //= clamp so a long stall (window drag, breakpoint) doesn't cause
                //= a burst of catch-up updates.
                if (frameTime > 0.25) frameTime = 0.25;
                accumulator += frameTime;

                SDL_Event e;
                while (SDL_PollEvent(&e)) {
                    if (e.type == SDL_EVENT_QUIT) running = false;
                    input.OnEvent(e);
                    game.OnEvent(e);
                }

                while (accumulator >= dt) {
                    input.BeginTick();
                    game.Update(dt, input);
                    input.EndTick();
                    accumulator -= dt;
                }

                game.Render(renderer, accumulator / dt);
            }

            game.OnShutdown();
            input.Shutdown(); //= before SDL_Quit
        }
    } //= ~AssetManager runs here

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return exitCode;
}

} // namespace engine