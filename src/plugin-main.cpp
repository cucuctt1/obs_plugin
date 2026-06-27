#include "plugin-main.hpp"
#include "auto-announcer.hpp"

#include <obs-module.h>
#include <obs-frontend-api.h>

#include <memory>

OBS_DECLARE_MODULE()
OBS_MODULE_USE_DEFAULT_LOCALE("announcement", "en-US")

namespace {

std::unique_ptr<announcement::AutoAnnouncer> g_announcer;

} // anonymous namespace

// ─── OBS Plugin Lifecycle ────────────────────────────────────────────

bool obs_module_load() {
    blog(LOG_INFO, "========================================");
    blog(LOG_INFO, "[announcement] OBS Announcement Plugin v%s", PLUGIN_VERSION);
    blog(LOG_INFO, "[announcement] Headless mode — stream start → X post in browser");
    blog(LOG_INFO, "[announcement] Configure in: obs-studio/basic/profiles/*/obs-announcement.json");
    blog(LOG_INFO, "========================================");

    g_announcer = std::make_unique<announcement::AutoAnnouncer>();
    g_announcer->initialize();

    // Log current settings
    auto& s = g_announcer->get_settings();
    blog(LOG_INFO, "[announcement] Settings: auto=%s delay=%ds platform_x=%s template=%s auto_tmpl=%s",
         s.auto_announce_enabled ? "ON" : "OFF",
         s.announce_delay_seconds,
         s.platform_x_enabled ? "ON" : "OFF",
         s.active_template_name.c_str(),
         s.auto_select_template ? "ON" : "OFF");

    bool authed = g_announcer->get_auth_manager().is_authenticated();
    blog(LOG_INFO, "[announcement] Twitch auth: %s",
         authed ? "Authenticated ✓" : "NOT authenticated — configure Client ID and login");

    blog(LOG_INFO, "[announcement] Plugin ready. Start streaming to trigger.");
    return true;
}

void obs_module_post_load() {
    // Everything is event-driven. No UI needed.
    blog(LOG_INFO, "[announcement] Listening for stream start events...");
}

void obs_module_unload() {
    blog(LOG_INFO, "[announcement] Unloading...");

    if (g_announcer) {
        g_announcer->shutdown();
        g_announcer.reset();
    }

    blog(LOG_INFO, "[announcement] Plugin unloaded");
}
