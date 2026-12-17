#pragma once
#include <Geode/Geode.hpp>
#include <array>
#include <string>

using namespace geode::prelude;

// Which door section is being played right now ("full" / "coins"), empty when
// the player is in a normal level. Used so achievements and custom cubes only
// ever apply inside levels opened from the door.
inline std::string g_doorSection;

struct Achievement {
    char const* id;
    char const* name;
    char const* description;
    char const* cube; // file name (without .png) in resources/cubes
};

inline constexpr std::array<Achievement, 3> ACHIEVEMENTS = {{
    {"knock",     "Knock Knock",  "Open the door for the first time.",        "cube_door"},
    {"full_clear","Full Version", "Complete a level in Full Version.",        "cube_full"},
    {"coin_hunt", "Coin Hunter",  "Complete a level in More Coins.",          "cube_coin"},
}};

inline bool achUnlocked(std::string const& id) {
    return Mod::get()->getSavedValue<bool>("ach-" + id, false);
}

inline void achUnlock(std::string const& id) {
    if (achUnlocked(id)) return;
    Mod::get()->setSavedValue<bool>("ach-" + id, true);
    for (auto const& a : ACHIEVEMENTS) {
        if (id == a.id) {
            Notification::create(
                std::string("Achievement: ") + a.name + " (new cube!)",
                NotificationIcon::Success)->show();
        }
    }
}

inline std::string equippedCube() {
    return Mod::get()->getSavedValue<std::string>("equipped-cube", "");
}

inline void setEquippedCube(std::string const& cube) {
    Mod::get()->setSavedValue<std::string>("equipped-cube", cube);
}
