//= laz | wishgender
//= Mon, Dec 07, 2026
//= 12:50:24 UTC-05:00
//= engine\src\render\Atlas.cpp

//= Dependencies =//
#include "engine/Atlas.hpp"
#include <nlohmann/json.hpp>
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>

namespace engine
{

    namespace {
        using json = nlohmann::ordered_json; //= preserved key order for hash exports
        
        /**
         * @brief Reads {x, y, w, h} from a JSON object.
         * @param[in] o Any JSON value.
         * @return the rect; all zeros if `o` is not an object; missing keys read as 0.
         * @throws nlohmann::json::type_error if a present key is not a number (caught by Atlas::Load).
         * @requires none.
         * @ensures  see @return.
         * @invariant pure.
         */
        SDL_FRect ReadRect(const json& o) {
            if (!o.is_object()) return {};
            return {o.value("x", 0.0f), o.value("y", 0.0f), o.value("w", 0.0f), o.value("h", 0.0f)};
        }

        /**
         * @brief Expands an Aseprite tag direction into the frame indices to play.
         * @param[in] from      First frame of the tag (inclusive).
         * @param[in] to        Last frame of the tag (inclusive).
         * @param[in] direction "forward", "reverse", "pingpong", or "pingpong_reverse"; anything else acts as forward.
         * @return the play order. Ping-pong return legs exclude both end frames so loops don't hold them twice.
         * @requires 0 <= from <= to.
         * @ensures  non-empty; every index in [from, to].
         * @invariant pure.
         * @complexity O(to - from).
         */
        std::vector<int> BuildSequence(int from, int to, const std::string& direction) {
            std::vector<int> seq;
            auto forward = [&] { for (int i = from; i <= to; ++i) seq.push_back(i); };
            auto reverse = [&] { for (int i = to; i <= from; ++i) seq.push_back(i); };

            if (direction == "reverse") {
                reverse();
            } else if (direction == "pingpong" || direction == "pingpong_reverse") {
                const bool reverseFirst = direction == "pingpong_reverse";
                if (reverseFirst) reverse(); else forward();
                //= return leg excludes both end frames so looping doesn't hold them twice.
                if (reverseFirst) { for (int i = from + 1; i < to; ++i) seq.push_back(i); }
                else              { for (int i = to - 1; i > from; --i) seq.push_back(i); }
            } else {
                forward();
            }
            return seq;
        }
    } //= namespace


    bool Atlas::LoadImpl(SDL_Renderer *r, const std::string &jsonPath)
    {
        Reset();

        std::ifstream file(jsonPath);
        if (!file)
        {
            SDL_Log("Can't open atlas '%s'", jsonPath.c_str());
            return false;
        }

        json j = json::parse(file, nullptr, /*exceptions=*/false);
        if (j.is_discarded() || !j.is_object() || !j.contains("frames") || !j.contains("meta")) {
            SDL_Log("'%s' is not an Aseprite JSON export", jsonPath.c_str());
            return false;
        }

        const json& meta = j["meta"];

        //= meta.image is whatever path Aseprite was given (often absolute), so
        //= only use the filename and expect the PNG to sit beside the JSON.
        const std::filesystem::path imageName = std::filesystem::path(meta.value("image", std::string())).filename();
        const auto imagePath = std::filesystem::path(jsonPath).parent_path() / imageName;

        if (!m_texture.Load(r, imagePath.string())) return false;

        //===== Frames (array: elements; hash: values, in file order) =====//
        std::vector<float> durations; //= seconds, parallel to m_frames
        for (const auto& fr : j["frames"]) {
            if (!fr.is_object() || !fr.contains("frame")) continue;

            SpriteFrame f;
            f.src       = ReadRect(fr["frame"]);
            f.sourceSize = {f.src.w, f.src.h};
            if (fr.contains("spriteSourceSize")) {
                const SDL_FRect s = ReadRect(fr["spriteSourceSize"]);
                f.offset = { s.x, s.y };
            }
            if (fr.contains("sourceSize")) {
                const SDL_FRect s = ReadRect(fr["sourceSize"]);
                f.sourceSize = {s.w, s.h};
            }
            m_frames.push_back(f);
            durations.push_back(std::max(fr.value("duration", 100), 1) / 1000.0f);
        }

        //===== Tags -> animations =====//
        if (meta.contains("frameTags") && meta["frameTags"].is_array()) {
            for (const auto& tag : meta["frameTags"]) {
                const std::string name = tag.value("name", std::string());
                const int from = tag.value("from", 0);
                const int to   = tag.value("to",   0);
                if (name.empty() || from < 0 || to < from || to >= FrameCount()) {
                    SDL_Log("Skipping tag '%s' (bad range %d-%d)", name.c_str(), from, to);
                    continue;
                }
                Animation anim;
                for (int idx : BuildSequence(from, to, tag.value("direction", std::string("forward")))) {
                    anim.frames.push_back({idx, durations[idx]});
                    anim.totalDuration += durations[idx];
                }
                m_animations[name] = std::move(anim);
            }
        }

        //===== Slices =====//
        if (meta.contains("slices") && meta["slices"].is_array()) {
            for (const auto& s : meta["slices"]) {
                const std::string name = s.value("name", std::string());
                if (name.empty() || !s.contains("keys")) continue;

                Slice slice;
                for (const auto& k : s["keys"]) {
                    SliceKey key;
                    key.frame = k.value("frame", 0);
                    if (k.contains("bounds")) key.bounds = ReadRect(k["bounds"]);
                    if (k.contains("pivot") && k["pivot"].is_object()) {
                        key.hasPivot = true;
                        key.pivot    = {k["pivot"].value("x", 0.0f), k["pivot"].value("y", 0.0f)};
                    }
                    slice.keys.push_back(key);
                }
                std::sort(slice.keys.begin(), slice.keys.end(),
                        [](const SliceKey& a, const SliceKey& b) { return a.frame < b.frame; });
                m_slices[name] = std::move(slice);
            }
        }
        return !m_frames.empty();
    }

    bool Atlas::Load(SDL_Renderer* r, const std::string& jsonPath) {
        try {
            if (LoadImpl(r, jsonPath)) return true;
        } catch (const nlohmann::json::exception& e) {
            SDL_Log("'%s': malformed Aseprite JSON (%s)", jsonPath.c_str(), e.what());
        }
        Reset(); //= every failure leaves the atlas empty
        return false;
    }

    bool Atlas::LoadGrid(SDL_Renderer *r, const std::string &imagePath, int cw, int ch) {
        Reset();
        if (cw <= 0 || ch <= 0) return false;
        if (!m_texture.Load(r, imagePath)) return false;
        for (int y = 0; y + ch <= m_texture.Height(); y += ch) {
            for (int x = 0; x + cw <= m_texture.Width(); x += cw) {
                SpriteFrame f;
                f.src = {(float)x, (float)y, (float)cw, (float)ch};
                f.sourceSize = {(float)cw, (float)ch};
                m_frames.push_back(f);
            }
        }
        if (m_frames.empty()) { Reset(); return false; }
        return true;
    }

    void Atlas::Reset() {
        m_texture.Reset();
        m_frames.clear();
        m_animations.clear();
        m_slices.clear();
    }

    const Animation* Atlas::FindAnimation(const std::string& tag) const {
        auto it = m_animations.find(tag);
        return it == m_animations.end() ? nullptr : &it->second;
    }

    const Slice* Atlas::FindSlice(const std::string& name) const {
        auto it = m_slices.find(name);
        return it == m_slices.end() ? nullptr : &it->second;
    }

    void Atlas::Draw(SDL_Renderer* r, int frame, float x, float y, bool flipX) const {
        if (frame < 0 || frame >= FrameCount()) return;
        const SpriteFrame& f = m_frames[frame];

        //= when flipped, the trimmed rect's offset inside the source mirrors too.
        const float ox = flipX ? f.sourceSize.x - f.offset.x - f.src.w : f.offset.x;
        const SDL_FRect dst{std::round(x), std::round(y), f.src.w, f.src.h};
        SDL_RenderTextureRotated(r, m_texture.Get(), &f.src, &dst, 0.0, nullptr,
                                flipX ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE);
    }

} //= namespace engine