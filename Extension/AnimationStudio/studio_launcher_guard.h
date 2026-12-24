#pragma once
#include "Engine/Core/Json/json.h"
#include <string>

// ReSkate's own launcher puts base ReSkate's DLL back over the Animator Studio's while its "Install ReSkate updates" is on:
// the DLL is not the one its release pins, so it says "A ReSkate update is ready", and the studio is gone at the next start.
// Most players have that launcher with the studio's DLL copied in. So the setting is looked at while the game runs, the
// player is told, and KEEP THE STUDIO turns it off. Never by itself: the setting is the player's.
namespace dingosdk::anim_studio::launcher_guard {
// Whether a launcher with these saved settings (ReSkateLauncher.settings.json) puts base ReSkate back. On unless it is off,
// as the launcher reads it.
inline bool puts_base_back(const Json& settings) {
    return settings.is_object() && !(settings.contains("updates") && settings["updates"].is_boolean() && !settings["updates"].get<bool>());
}
// Whether the launcher waits behind the game, with the settings it read when it started.
inline bool stays_open(const Json& settings) {
    return settings.is_object() && settings.contains("close_on_launch") && settings["close_on_launch"].is_boolean() &&
           !settings["close_on_launch"].get<bool>();
}

inline constexpr const char* title = "RESKATE'S LAUNCHER WILL REMOVE THE STUDIO";
inline constexpr const char* reason =
    "\"Install ReSkate updates\" is on in ReSkate's launcher, so it puts base ReSkate back over the Animator Studio. KEEP THE STUDIO turns "
    "that off. The studio still updates itself, here in the game.";

void tick() noexcept;          // client tick
bool warning() noexcept;       // the launcher will put base ReSkate back
bool card_wanted() noexcept;   // the studio's card: a warning not put away yet
void not_now() noexcept;       // NOT NOW: no card until the next start
void keep_studio() noexcept;   // KEEP THE STUDIO
std::string error() noexcept;  // why KEEP THE STUDIO did not work, or nothing
}
