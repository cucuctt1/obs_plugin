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

    // ---- Twitch channel ----

    std::string twitch_username;         // Twitch username (login) for channel scraping
    std::string twitch_client_id;        // (deprecated, kept for legacy config compat)
    std::string twitch_broadcaster_id;   // (deprecated, kept for legacy config compat)

    // ---- Template selection ----

    std::string active_template_name = "Gaming";
    bool auto_select_template = true;  // Auto-pick template based on category

    // ---- URL shortening ----

    bool url_shortening_enabled = false;
    std::string url_shortener_service_url;  // e.g., "https://short.en/"

    // ---- Debug ----

    bool debug_record_trigger = true;  // Also trigger on "Start Recording" for testing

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
