#pragma once
/**
 * @author laz | wishgender
 * @date Sat, Dec 26, 2026
 *       18:29 UTC-05:00
 * @file AudioManager.hpp
 */

//= Dependencies =//
#include <string>
#include "miniaudio_impl.cpp"

namespace engine {

/**
 * @invariant the engine is valid if and only if the manager reports itself available
 */
class AudioManager {
public:
/**
 * @brief Creates an empty engine instance.
 */
AudioManager();

/**
 * @brief Destroys the engine if it was successfully intialized
 */
~AudioManager() { if (m_available) ma_engine_uninit(&m_engine); }

/**
 * @brief plays a test sound
 */
bool PlayTestSound(const std::string& soundPath);

bool Available() const { return m_available; }

private:
    ma_engine        m_engine;
    ma_engine_config m_config;

    /// @brief is the engine available/valid?
    bool      m_available;

};

} //= namespace engine