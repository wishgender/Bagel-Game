#pragma once
//= laz | wishgender
//= Sat, Dec 05, 2026
//= 17:02:33 UTC-05:00
//= engine\include\engine\App.hpp

//= Dependencies =//
#include <SDL3/SDL.h>
#include <string>
#include "engine/Input.hpp"

namespace engine {
    
    struct AppConfig {
        std::string title = "Bagel Game";
        int windowWidth = 1280;
        int windowHeight = 720;
        //= internal resolution of the game
        int logicalWidth = 480;
        int logicalHeight = 270;
        //= fixed logic updates per second
        double tickRate = 120.0; 
    };

    class Game {
        public:
        virtual ~Game() = default;
        virtual bool OnInit(SDL_Renderer*) {return true;}
        virtual void OnEvent(const SDL_Event&) {}
        //= fixed step
        virtual void Update(double dt, Input& input) = 0;
        //= alpha in [0,1)
        virtual void Render(SDL_Renderer*, double alpha) = 0;
        virtual void OnShutdown() {}
    };

    class App {
        public: explicit App(AppConfig cfg) : m_cfg(std::move(cfg)) {}
        int Run(Game& game);
    private:
        AppConfig m_cfg;
    };

} //= namespace engine