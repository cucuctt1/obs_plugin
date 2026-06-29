#pragma once

#include "twitch-api.hpp"
#include "twitch-scraper.hpp"
#include "auth-manager.hpp"
#include "template-engine.hpp"
#include "settings.hpp"

#include <obs-module.h>
#include <obs-frontend-api.h>

#include <chrono>
#include <memory>
#include <string>
#include <atomic>

namespace announcement {

/**
 * Headless orchestrator for the announcement plugin.
 *
 * Responsibilities:
 * - Detects OBS stream start events via obs_frontend_add_event_callback
 * - Fetches current Twitch channel info when stream starts
 * - Processes tweet templates with live data
 * - Waits for configurable countdown, then opens X/Twitter intent URL in browser
 *
 * No UI — purely event-driven. Settings are configured via OBS's
 * native obs_properties_t dialog.
 */
class AutoAnnouncer {
public:
    AutoAnnouncer();

    /// Initialize, register OBS frontend event handlers.
    void initialize();

    /// Shutdown, unregister handlers.
    void shutdown();

    /// Manually trigger: fetch Twitch info → build tweet → open browser (no countdown).
    void post_now();

    /// Access settings (saved to OBS config).
    auto get_settings() -> Settings& { return settings_; }
    auto get_auth_manager() -> AuthManager& { return auth_manager_; }
    auto get_template_engine() -> TemplateEngine& { return template_engine_; }
    auto get_twitch_scraper() -> TwitchScraper& { return twitch_scraper_; }

    /// Get most recently fetched channel info.
    auto get_last_channel_info() const -> std::optional<TwitchChannelInfo>;

    /// Countdown remaining (0 when idle or done).
    auto countdown_remaining() const -> int { return countdown_seconds_.load(); }

private:
    Settings settings_;
    AuthManager auth_manager_;
    TemplateEngine template_engine_;
    TwitchScraper twitch_scraper_;

    // OBS event handler
    static void on_obs_frontend_event(obs_frontend_event event, void* data);

    void on_trigger();

    // Countdown (runs on background thread)
    void start_countdown();
    void cancel_countdown();

    // Core logic
    void fetch_and_post();
    auto build_tweet(const TwitchChannelInfo& info) -> std::string;

    // State
    std::optional<TwitchChannelInfo> last_channel_info_;
    std::atomic<bool> fetching_{false};
    std::atomic<bool> countdown_active_{false};
    std::atomic<int>  countdown_seconds_{0};

    // Countdown thread handle (detached; cancellation via atomic flag)
    // The thread is fire-and-forget; we don't join it.
};

} // namespace announcement
