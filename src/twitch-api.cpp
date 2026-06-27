#include "twitch-api.hpp"
#include "utils/http-client.hpp"

#include <obs-module.h>
#include <nlohmann/json.hpp>

#include <thread>

namespace announcement {

// ---- TwitchChannelInfo ----

auto TwitchChannelInfo::channel_url() const -> std::string {
    if (!broadcaster_login.empty()) {
        return "https://twitch.tv/" + broadcaster_login;
    }
    if (!broadcaster_name.empty()) {
        return "https://twitch.tv/" + broadcaster_name;
    }
    return "";
}

// ---- TwitchAPI ----

TwitchAPI::TwitchAPI() = default;

void TwitchAPI::set_access_token(std::string_view token) {
    access_token_ = token;
}

void TwitchAPI::set_client_id(std::string_view client_id) {
    client_id_ = client_id;
}

auto TwitchAPI::parse_channel_response(std::string_view json_str) -> std::optional<TwitchChannelInfo> {
    try {
        auto json = nlohmann::json::parse(json_str);
        if (!json.contains("data") || json["data"].empty()) {
            return std::nullopt;
        }

        auto& data = json["data"][0];
        TwitchChannelInfo info;
        info.title = data.value("title", "");
        info.game_name = data.value("game_name", "");
        info.broadcaster_id = data.value("broadcaster_id", "");
        info.broadcaster_name = data.value("broadcaster_name", "");
        info.broadcaster_login = data.value("broadcaster_login", "");

        return info;
    } catch (const nlohmann::json::exception& e) {
        blog(LOG_ERROR, "[announcement] JSON parse error in channel response: %s", e.what());
        return std::nullopt;
    }
}

auto TwitchAPI::parse_user_id_response(std::string_view json_str) -> std::optional<std::string> {
    try {
        auto json = nlohmann::json::parse(json_str);
        if (!json.contains("data") || json["data"].empty()) {
            return std::nullopt;
        }
        return json["data"][0].value("id", "");
    } catch (...) {
        return std::nullopt;
    }
}

void TwitchAPI::fetch_channel_info(std::string_view broadcaster_id, ChannelCallback callback) {
    std::thread([this, id = std::string(broadcaster_id), cb = std::move(callback)]() {
        auto result = fetch_channel_info_sync(id);
        cb(std::move(result));
    }).detach();
}

void TwitchAPI::fetch_channel_info_by_login(std::string_view login, ChannelCallback callback) {
    std::thread([this, l = std::string(login), cb = std::move(callback)]() {
        auto user_id = get_user_id(l);
        if (!user_id) {
            cb(std::nullopt);
            return;
        }
        auto result = fetch_channel_info_sync(*user_id);
        cb(std::move(result));
    }).detach();
}

auto TwitchAPI::fetch_channel_info_sync(std::string_view broadcaster_id) -> std::optional<TwitchChannelInfo> {
    std::string full_url = std::string(HELIX_URL) + "channels?broadcaster_id=" + std::string(broadcaster_id);

    utils::HttpClient client;
    auto resp = client.get(full_url, {
        {"Authorization", "Bearer " + access_token_},
        {"Client-Id", client_id_},
        {"Accept", "application/json"}
    });

    if (resp.status_code != 200 || resp.body.empty()) {
        blog(LOG_ERROR, "[announcement] Twitch API channels request failed: HTTP %d", resp.status_code);
        return std::nullopt;
    }

    return parse_channel_response(resp.body);
}

auto TwitchAPI::get_user_id(std::string_view login) -> std::optional<std::string> {
    std::string full_url = std::string(HELIX_URL) + "users?login=" + std::string(login);

    utils::HttpClient client;
    auto resp = client.get(full_url, {
        {"Authorization", "Bearer " + access_token_},
        {"Client-Id", client_id_},
        {"Accept", "application/json"}
    });

    if (resp.status_code != 200 || resp.body.empty()) {
        blog(LOG_ERROR, "[announcement] Twitch API users request failed: HTTP %d", resp.status_code);
        return std::nullopt;
    }

    return parse_user_id_response(resp.body);
}

} // namespace announcement
