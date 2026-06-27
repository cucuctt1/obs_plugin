#include "settings.hpp"

#include <obs-module.h>
#include <obs-frontend-api.h>
#include <util/config-file.h>

namespace announcement {

Settings::Settings() {
    load();
}

void Settings::load() {
    auto* config = obs_frontend_get_global_config();
    if (!config) return;

    auto_announce_enabled   = config_get_bool(config, "announcement", "auto_announce");
    announce_delay_seconds  = static_cast<int>(config_get_int(config, "announcement", "announce_delay"));
    if (announce_delay_seconds < 0) announce_delay_seconds = 5;

    platform_x_enabled      = config_get_bool(config, "announcement", "platform_x");

    twitch_client_id        = config_get_string(config, "announcement", "twitch_client_id");
    twitch_broadcaster_id   = config_get_string(config, "announcement", "twitch_broadcaster_id");

    active_template_name    = config_get_string(config, "announcement", "active_template");
    if (active_template_name.empty()) active_template_name = "Gaming";

    auto_select_template    = config_get_bool(config, "announcement", "auto_select_template");

    url_shortening_enabled  = config_get_bool(config, "announcement", "url_shortening");
    url_shortener_service_url = config_get_string(config, "announcement", "url_shortener_url");

    blog(LOG_INFO, "[announcement] Settings loaded from config");
}

void Settings::save() {
    auto* config = obs_frontend_get_global_config();
    if (!config) return;

    config_set_bool(config, "announcement", "auto_announce", auto_announce_enabled);
    config_set_int(config, "announcement", "announce_delay", announce_delay_seconds);
    config_set_bool(config, "announcement", "platform_x", platform_x_enabled);
    config_set_string(config, "announcement", "twitch_client_id", twitch_client_id.c_str());
    config_set_string(config, "announcement", "twitch_broadcaster_id", twitch_broadcaster_id.c_str());
    config_set_string(config, "announcement", "active_template", active_template_name.c_str());
    config_set_bool(config, "announcement", "auto_select_template", auto_select_template);
    config_set_bool(config, "announcement", "url_shortening", url_shortening_enabled);
    config_set_string(config, "announcement", "url_shortener_url", url_shortener_service_url.c_str());

    config_save_safe(config, "tmp", nullptr);

    blog(LOG_INFO, "[announcement] Settings saved to config");
}

} // namespace announcement
