#pragma once
#include <Geode/Geode.hpp>
#include <algorithm>
#include <cmath>
#include <map>
#include <string>
#include <utility>
#include <vector>

using namespace geode::prelude;

// Official levels that get 5 extra coins. The coins are added at runtime to a
// local copy built from the level already installed in the player's own game,
// so no level data is ever shipped with the mod.
struct OfficialEntry {
    int levelID;
    char const* name;
    // x ranges (in object units) that are cube sections, where it is safe to
    // put coins above ground spikes.
    std::vector<std::pair<float, float>> cubeRanges;
};

inline std::vector<OfficialEntry> const& officialEntries() {
    static std::vector<OfficialEntry> e = {
        {1, "Stereo Madness",  {{500, 7900}, {12700, 22800}}},
        {2, "Back on Track",   {{500, 10400}, {17000, 24500}}},
        {3, "Polargeist",      {{500, 9500}, {13500, 21300}}},
        {6, "Can't Let Go",    {{500, 14300}}},
    };
    return e;
}

namespace coininject {
    struct Obj {
        std::map<std::string, std::string> kv;
        float num(char const* k, float def = 0.f) const {
            auto it = kv.find(k);
            return it == kv.end() ? def : (float)std::atof(it->second.c_str());
        }
        std::string str(char const* k) const {
            auto it = kv.find(k);
            return it == kv.end() ? "" : it->second;
        }
    };

    inline std::vector<std::string> split(std::string const& s, char sep) {
        std::vector<std::string> out;
        size_t start = 0;
        while (true) {
            auto pos = s.find(sep, start);
            if (pos == std::string::npos) { out.push_back(s.substr(start)); break; }
            out.push_back(s.substr(start, pos - start));
            start = pos + 1;
        }
        return out;
    }

    inline Obj parse(std::string const& s) {
        Obj o;
        auto parts = split(s, ',');
        for (size_t i = 0; i + 1 < parts.size(); i += 2) o.kv[parts[i]] = parts[i + 1];
        return o;
    }

    // Takes the decompressed level string and returns it with 5 coins added
    // above isolated ground spikes. Returns the input unchanged if it can't
    // find enough safe spots.
    inline std::string addCoins(std::string const& level,
                                std::vector<std::pair<float, float>> const& ranges) {
        auto parts = split(level, ';');
        if (parts.size() < 2) return level;

        std::vector<Obj> objs;
        std::vector<float> oldCoins;
        for (size_t i = 0; i < parts.size(); i++) {
            if (parts[i].empty()) continue;
            objs.push_back(parse(parts[i]));
            if (objs.back().str("1") == "1329") oldCoins.push_back(objs.back().num("2"));
        }

        std::vector<float> cands;
        for (auto const& o : objs) {
            if (o.str("1") != "8" || o.str("3") != "15") continue;
            if (o.kv.count("4") || o.kv.count("5") || o.kv.count("6")) continue;
            float x = o.num("2");
            bool inRange = false;
            for (auto const& r : ranges) if (x >= r.first && x <= r.second) inRange = true;
            if (!inRange) continue;
            bool nearCoin = false;
            for (float c : oldCoins) if (std::fabs(x - c) < 300.f) nearCoin = true;
            if (nearCoin) continue;
            bool overhead = false;
            for (auto const& p : objs) {
                float py = p.num("3");
                if (py > 45.f && py <= 240.f && std::fabs(p.num("2") - x) <= 45.f) {
                    auto id = p.str("1");
                    if (id == "1" || id == "2" || id == "3" || id == "4" || id == "5" ||
                        id == "6" || id == "7" || id == "40") { overhead = true; break; }
                }
            }
            if (!overhead) cands.push_back(x);
        }
        std::sort(cands.begin(), cands.end());
        cands.erase(std::unique(cands.begin(), cands.end()), cands.end());
        if (cands.size() < 5) return level;

        float lo = cands.front(), hi = cands.back();
        std::vector<float> picks;
        for (int t = 0; t < 5; t++) {
            float target = lo + (hi - lo) * (t + 0.5f) / 5.f;
            float best = -1.f; float bestDist = 1e9f;
            for (float c : cands) {
                bool ok = true;
                for (float p : picks) if (std::fabs(c - p) < 900.f) ok = false;
                if (!ok) continue;
                float d = std::fabs(c - target);
                if (d < bestDist) { bestDist = d; best = c; }
            }
            if (best < 0.f) return level; // couldn't space them out
            picks.push_back(best);
        }

        std::string out = level;
        if (out.empty() || out.back() != ';') out += ';';
        for (float x : picks) out += "1,1329,2," + std::to_string((int)x) + ",3,65;";
        return out;
    }
}
