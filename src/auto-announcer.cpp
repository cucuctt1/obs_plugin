#include "auto-announcer.hpp"
#include "twitter-intent.hpp"
#include "utils/url-encoding.hpp"
#include "utils/char-counter.hpp"

#include <obs-module.h>
#include <obs-frontend-api.h>

#include <chrono>
#include <thread>

namespace announcement {

// Singleton for the static OBS event callback
static AutoAnnouncer* g_instance = nullptr;

// ---- OBS Frontend Event Callback ----

void AutoAnnouncer::on_obs_frontend_event(obs_frontend_event event, void* data) {
    auto* self = static_cast<AutoAnnouncer*>(data);
    if (!self) return;

    switch (event) {
    case OBS_FRONTEND_EVENT_STREAMING_STARTING:
        blog(LOG_INFO, "[announcement] Stream starting — will fetch Twitch info and post");
        self->on_stream_starting();
        break;

    case OBS_FRONTEND_EVENT_STREAMING_STOPPING:
        blog(LOG_INFO, "[announcement] Stream stopping — cancelling any pending post");
        self->on_stream_stopping();
        break;

    default:
        break;
    }
}

// ---- AutoAnnouncer ----

AutoAnnouncer::AutoAnnouncer() {
    g_instance = this;
}

void AutoAnnouncer::initialize() {
    // Load persisted settings
    settings_.load();

    // Set Twitch API credentials from config
    twitch_api_.set_access_token(auth_manager_.get_access_token());
    twitch_api_.set_client_id(auth_manager_.get_client_id());

    // Register for OBS frontend events
    obs_frontend_add_event_callback(on_obs_frontend_event, this);

    blog(LOG_INFO, "[announcement] AutoAnnouncer initialized (auto-announce=%s, delay=%ds)",
         settings_.auto_announce_enabled ? "ON" : "OFF",
         settings_.announce_delay_seconds);
}

void AutoAnnouncer::shutdown() {
    cancel_countdown();
    obs_frontend_remove_event_callback(on_obs_frontend_event, this);
    blog(LOG_INFO, "[announcement] AutoAnnouncer shutdown");
}

// ---- Stream events ----

void AutoAnnouncer::on_stream_starting() {
    if (!settings_.auto_announce_enabled) {
        blog(LOG_INFO, "[announcement] Auto-announce disabled in settings — skipping");
        return;
    }

    if (!auth_manager_.is_authenticated()) {
        blog(LOG_WARNING, "[announcement] Not authenticated with Twitch — skipping auto-announce. "
                          "Configure Client ID and log in via plugin settings.");
        return;
    }

    // Start countdown (fires fetch_and_post when done)
    start_countdown();
}

void AutoAnnouncer::on_stream_stopping() {
    cancel_countdown();
}

// ---- Countdown ----

void AutoAnnouncer::start_countdown() {
    cancel_countdown(); // cancel any previous

    int delay = settings_.announce_delay_seconds;
    if (delay < 0) delay = 0;

    countdown_active_ = true;
    countdown_seconds_ = delay;

    blog(LOG_INFO, "[announcement] Countdown started: %d seconds until post", delay);

    if (delay == 0) {
        // No delay — post immediately on background thread
        countdown_active_ = false;
        std::thread([this]() {
            fetch_and_post();
        }).detach();
        return;
    }

    // Tick countdown on background thread
    std::thread([this, delay]() {
        for (int i = delay; i > 0 && countdown_active_; --i) {
            countdown_seconds_ = i;
            std::this_thread::sleep_for(std::chrono::seconds(1));
        }

        if (countdown_active_) {
            countdown_active_ = false;
            countdown_seconds_ = 0;
            fetch_and_post();
        }
    }).detach();
}

void AutoAnnouncer::cancel_countdown() {
    countdown_active_ = false;
    countdown_seconds_ = 0;
}

// ---- Post logic ----

void AutoAnnouncer::post_now() {
    // Fire-and-forget on background thread
    std::thread([this]() {
        fetch_and_post();
    }).detach();
}

void AutoAnnouncer::fetch_and_post() {
    if (fetching_.exchange(true)) {
        blog(LOG_INFO, "[announcement] Already fetching channel info — skipping duplicate");
        return;
    }

    // Ensure API credentials are current
    twitch_api_.set_access_token(auth_manager_.get_access_token());
    twitch_api_.set_client_id(auth_manager_.get_client_id());

    std::string broadcaster_id = settings_.twitch_broadcaster_id;

    if (broadcaster_id.empty()) {
        blog(LOG_WARNING, "[announcement] No Twitch broadcaster ID configured. "
                          "Set your Twitch username in plugin settings.");
        fetching_ = false;
        return;
    }

    blog(LOG_INFO, "[announcement] Fetching Twitch channel info for broadcaster_id=%s",
         broadcaster_id.c_str());

    // Synchronous fetch (we're already on a background thread)
    auto info = twitch_api_.fetch_channel_info_sync(broadcaster_id);

    if (!info) {
        blog(LOG_ERROR, "[announcement] Failed to fetch Twitch channel info");
        fetching_ = false;
        return;
    }

    last_channel_info_ = *info;

    blog(LOG_INFO, "[announcement] Channel info: title='%s', game='%s', url='%s'",
         info->title.c_str(), info->game_name.c_str(), info->channel_url().c_str());

    // Build the tweet
    std::string tweet = build_tweet(*info);

    // Log it
    blog(LOG_INFO, "[announcement] Generated tweet (%d chars):\n%s",
         utils::tweet_char_count(tweet), tweet.c_str());

    // Open X intent in default browser
    if (settings_.platform_x_enabled) {
        bool ok = TwitterIntent::open_tweet_intent(tweet);
        blog(LOG_INFO, "[announcement] Browser opened: %s", ok ? "YES" : "FAILED");
    }

    fetching_ = false;
}

auto AutoAnnouncer::build_tweet(const TwitchChannelInfo& info) -> std::string {
    TemplateVariables vars;
    vars.title = info.title;
    vars.category = info.game_name;
    vars.url = info.channel_url();
    vars.username = info.broadcaster_login;

    // Pick template
    std::string template_name = settings_.active_template_name;
    if (settings_.auto_select_template) {
        template_name = template_engine_.find_template_for_category(info.game_name);
    }

    auto tmpl = template_engine_.get_template(template_name);
    std::string content = tmpl ? tmpl->content
        : "🔴 LIVE NOW!\n\n{title}\n\n🎮 {category}\n\n{url}\n\n#twitch";

    return template_engine_.process(content, vars);
}

auto AutoAnnouncer::get_last_channel_info() const -> std::optional<TwitchChannelInfo> {
    return last_channel_info_;
}

} // namespace announcement
