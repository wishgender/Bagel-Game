//= laz | wishgender
//= Sun, Dec 13, 2026
//= 13:49:39 UTC-05:00
//= engine\src\core\AssetManager.cpp

//= Dependencies =//
#include "engine/AssetManager.hpp"
#include <filesystem>
#include <system_error>

namespace engine {

namespace {

/**
 * @brief Returns the cached object for `key`, loading it with `load` on first use.
 * @tparam T      Cached type; default-constructible.
 * @tparam LoadFn Callable as bool(T&).
 * @param[in,out] cache Map from key to owned object.
 * @param[in]     key   Resolved cache key.
 * @param[in]     load  Fills a fresh T; must not touch `cache`.
 * @return the cached or newly loaded object (valid until its entry is erased); nullptr if `load` failed.
 * @requires see tparams.
 * @ensures  a hit never calls `load`; a failed load stores nothing.
 * @invariant every object in `cache` is one for which `load` returned true.
 */
template <typename T, typename LoadFn>
const T* GetOrLoad(std::unordered_map<std::string, std::unique_ptr<T>>& cache,
                   const std::string& key, LoadFn&& load) {
    const auto hit = cache.find(key);
    if (hit != cache.end()) return hit->second.get();

    auto object = std::make_unique<T>();
    if (!load(*object)) return nullptr;
    return cache.emplace(key, std::move(object)).first->second.get();
}

} //= namespace

AssetManager::AssetManager(SDL_Renderer* renderer, std::string rootDir) : m_renderer(renderer) {
    std::error_code ec;
    std::filesystem::path root = std::filesystem::absolute(rootDir, ec);
    if (ec) root = rootDir; //= can't resolve the current directory: keep the root as given
    m_root = root.lexically_normal().generic_string();
}

std::string AssetManager::Resolve(const std::string& path) const {
    std::filesystem::path p(path);
    if (p.is_relative()) p = std::filesystem::path(m_root) / p;
    return p.lexically_normal().generic_string();
}

const Texture* AssetManager::GetTexture(const std::string& path) {
    const std::string key = Resolve(path);
    return GetOrLoad(m_textures, key, [&](Texture& t) { return t.Load(m_renderer, key); });
}

const Atlas* AssetManager::GetAtlas(const std::string& jsonPath) {
    const std::string key = Resolve(jsonPath);
    return GetOrLoad(m_atlases, key, [&](Atlas& a) { return a.Load(m_renderer, key); });
}

const LdtkWorld* AssetManager::GetWorld(const std::string& ldtkPath) {
    const std::string key = Resolve(ldtkPath);
    return GetOrLoad(m_worlds, key, [&](LdtkWorld& w) { return w.Load(key, m_ldtkOptions); });
}

bool AssetManager::UnloadTexture(const std::string& path)   { return m_textures.erase(Resolve(path)) > 0; }
bool AssetManager::UnloadAtlas(const std::string& jsonPath) { return m_atlases.erase(Resolve(jsonPath)) > 0; }
bool AssetManager::UnloadWorld(const std::string& ldtkPath) { return m_worlds.erase(Resolve(ldtkPath)) > 0; }

void AssetManager::Clear() {
    m_atlases.clear();
    m_textures.clear();
    m_worlds.clear();
}

AssetManager::Stats AssetManager::GetStats() const {
    return {m_textures.size(), m_atlases.size(), m_worlds.size()};
}

} //= namespace engine