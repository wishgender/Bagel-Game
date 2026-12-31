/**
 * @author laz | wishgender
 * @date Sat, Dec 26, 2026
 *       18:40 UTC-05:00
 * @file AudioManager.cpp
 */

//= Dependencies =//
#include "engine/AudioManager.hpp"
#include <SDL3/SDL.h>

namespace engine {

AudioManager::AudioManager() {
    ma_result result = ma_engine_init(nullptr, &m_engine);

    if (result != MA_SUCCESS) {
        //= log failure
        SDL_Log("Audio manager: engine failed to initialize: %s", ma_result_description(result));

        /// set available to false
        m_available = false;
    }
    else {
        //= success
        SDL_Log("Audio manager: initialized successfully: %s", ma_result_description(result));

        /// set available to true
        m_available = true;
    }
};

bool AudioManager::PlayTestSound(const std::string& soundPath) {
    ma_result result = ma_engine_play_sound(&m_engine, soundPath.c_str(), nullptr);
    if (result == MA_SUCCESS) return true;
    else return false;
}
} //= namespace engine