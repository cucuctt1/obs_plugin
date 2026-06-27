#pragma once

#include <string>
#include <string_view>
#include <vector>
#include <obs-module.h>

namespace announcement {

/**
 * Manages plugin settings, persisted through OBS's config system.
 */
class Settings {
public:
    Settings();

    /// Load settings from OBS config.
    void load();

    /// Save settings to OBS config.
    void save();

    // ---- Auto-announce settings ----

    bool auto_announce_enabled = true;
    int  announce_delay_seconds = 5;  // Countdown before auto-announce

    // ---- Platform toggles ----

    bool platform_x_enabled = true;

    // ---- Twitch credentials ----

    std::string twitch_client_id;
    std::string twitch_broadcaster_id;  // Cached after first API call

    // ---- Template selection ----

    std::string active_template_name = "Gaming";
    bool auto_select_template = true;  // Auto-pick template based on category

    // ---- URL shortening ----

    bool url_shortening_enabled = false;
    std::string url_shortener_service_url;  // e.g., "https://short.en/"

    // ---- Emoji presets ----

    std::vector<std::string> emoji_presets = {
        "🔴", "🎮", "🔥", "🚀", "🎉",
        "💬", "⏱️", "🎨", "🎵", "💻",
        "⚡", "🏆", "👾", "🎯", "💀"
    };

private:
    obs_data_t* obs_settings_ = nullptr;
};

} // namespace announcement
