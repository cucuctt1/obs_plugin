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
        blog(LOG_INFO, "[announcement] Stream starting");
        self->on_trigger();
        break;

    case OBS_FRONTEND_EVENT_STREAMING_STOPPING:
        blog(LOG_INFO, "[announcement] Stream stopping — cancelling");
        self->cancel_countdown();
        break;

    case OBS_FRONTEND_EVENT_RECORDING_STARTING:
        if (self->settings_.debug_record_trigger) {
            blog(LOG_INFO, "[announcement] Recording starting (debug trigger)");
            self->on_trigger();
        }
        break;

    case OBS_FRONTEND_EVENT_RECORDING_STOPPING:
        if (self->settings_.debug_record_trigger) {
            blog(LOG_INFO, "[announcement] Recording stopping — cancelling");
            self->cancel_countdown();
        }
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
    settings_.load();

    // Register for OBS frontend events
    obs_frontend_add_event_callback(on_obs_frontend_event, this);

    blog(LOG_INFO, "[announcement] AutoAnnouncer initialized (auto=%s delay=%ds channel=%s)",
         settings_.auto_announce_enabled ? "ON" : "OFF",
         settings_.announce_delay_seconds,
         settings_.twitch_username.empty() ? "(not set)" : settings_.twitch_username.c_str());
}

void AutoAnnouncer::shutdown() {
    cancel_countdown();
    obs_frontend_remove_event_callback(on_obs_frontend_event, this);
    blog(LOG_INFO, "[announcement] AutoAnnouncer shutdown");
}

// ---- Stream events ----

void AutoAnnouncer::on_trigger() {
    if (!settings_.auto_announce_enabled) {
        blog(LOG_INFO, "[announcement] Auto-announce disabled — skipping");
        return;
    }

    if (settings_.twitch_username.empty()) {
        blog(LOG_WARNING, "[announcement] No twitch_username configured. "
                          "Add 'twitch_username=YOUR_NAME' to [announcement] in global.ini");
        return;
    }

    start_countdown();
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
        blog(LOG_INFO, "[announcement] Already fetching — skipping duplicate");
        return;
    }

    std::string username = settings_.twitch_username;
    if (username.empty()) {
        blog(LOG_WARNING, "[announcement] No twitch_username configured");
        fetching_ = false;
        return;
    }

    blog(LOG_INFO, "[announcement] Scraping https://twitch.tv/%s", username.c_str());

    auto info = twitch_scraper_.fetch_channel_info(username);

    if (!info) {
        blog(LOG_ERROR, "[announcement] Failed to scrape channel — may be offline or Twitch HTML changed");
        fetching_ = false;
        return;
    }

    last_channel_info_ = *info;

    blog(LOG_INFO, "[announcement] Channel: title='%s' game='%s' url='%s'",
         info->title.c_str(), info->game_name.c_str(), info->channel_url().c_str());

    std::string tweet = build_tweet(*info);
    blog(LOG_INFO, "[announcement] Tweet (%d chars):\n%s",
         utils::tweet_char_count(tweet), tweet.c_str());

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
        : "🔴 LIVE NOW!\n\n{title}\n\n🎮 {category}\n\nWatch:{url}\n#twitch #streaming";

    return template_engine_.process(content, vars);
}

auto AutoAnnouncer::get_last_channel_info() const -> std::optional<TwitchChannelInfo> {
    return last_channel_info_;
}

} // namespace announcement
