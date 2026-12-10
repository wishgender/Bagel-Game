//= laz | wishgender
//= Sat, Dec 05, 2026
//= 17:08:25 UTC-05:00
//= engine\src\core\App.cpp

//= Dependencies =//
#include "engine/App.hpp"

namespace engine {
    int App::Run(Game& game) {
        if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) {
            SDL_Log("SDL_Init failed: %s", SDL_GetError());
            return 1;
        }

        SDL_Window* window = SDL_CreateWindow(
            m_cfg.title.c_str(), 
            m_cfg.windowWidth, m_cfg.windowHeight, 
            SDL_WINDOW_RESIZABLE
        );
        SDL_Renderer* renderer = window ? SDL_CreateRenderer(window, nullptr) : nullptr;
        if (!window || !renderer) {
            SDL_Log("Window/renderer creation failed: %s", SDL_GetError());
            if (window) SDL_DestroyWindow(window); //= renderer is null on this path
            SDL_Quit();
            return 1;
        }

        SDL_SetRenderVSync(renderer, 1);

        //= Render at a small internal resolution and scale up by 
        //= whole-number factors, with letterboxing
        SDL_SetRenderLogicalPresentation(
            renderer, 
            m_cfg.logicalWidth, m_cfg.logicalHeight,
            SDL_LOGICAL_PRESENTATION_INTEGER_SCALE
        );

        if (!game.OnInit(renderer)) {
            SDL_DestroyRenderer(renderer);
            SDL_DestroyWindow(window);
            SDL_Quit();
            return 1;
        }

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

            //= clamp so a long stall (window drag, breakpoint, etc.) doesn't 
            //= cause a burst of catch-up updates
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

            //= how far we are between the last tick and the next one
            game.Render(renderer, accumulator / dt);
        }

        game.OnShutdown();
        input.Shutdown();
        
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 0;
    }
} // namespace engine