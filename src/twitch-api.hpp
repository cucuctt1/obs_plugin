#pragma once

#include <string>
#include <string_view>
#include <optional>
#include <functional>

namespace announcement {

/**
 * Result of a Twitch Helix API channel query.
 */
struct TwitchChannelInfo {
    std::string title;        // Stream title
    std::string game_name;    // Category / game name
    std::string broadcaster_id;
    std::string broadcaster_name;
    std::string broadcaster_login;

    /// Build the channel URL (https://twitch.tv/username).
    auto channel_url() const -> std::string;
};

/**
 * Twitch Helix API client.
 * Handles all communication with the Twitch API for retrieving channel data.
 *
 * Endpoints used:
 *   GET /helix/channels?broadcaster_id=...   -> channel title, game
 *   GET /helix/users                          -> get broadcaster ID from username
 */
class TwitchAPI {
public:
    using ChannelCallback = std::function<void(std::optional<TwitchChannelInfo>)>;

    TwitchAPI();

    /// Set the access token (called after auth or token refresh).
    void set_access_token(std::string_view token);

    /// Set the client ID.
    void set_client_id(std::string_view client_id);

    /**
     * Fetch channel info by broadcaster ID.
     * Asynchronously calls the Twitch Helix API and invokes callback with result.
     */
    void fetch_channel_info(std::string_view broadcaster_id, ChannelCallback callback);

    /**
     * Fetch channel info by username (login).
     * First resolves the user ID, then fetches channel info.
     */
    void fetch_channel_info_by_login(std::string_view login, ChannelCallback callback);

    /// Synchronous version - blocks until complete. Use with caution.
    auto fetch_channel_info_sync(std::string_view broadcaster_id) -> std::optional<TwitchChannelInfo>;

    /// Get the broadcaster ID for a given username.
    auto get_user_id(std::string_view login) -> std::optional<std::string>;

private:
    std::string access_token_;
    std::string client_id_;

    static constexpr const char* HELIX_URL = "https://api.twitch.tv/helix/";

    /// Perform a GET request to the Twitch API.
    auto helix_get(std::string_view endpoint, std::string_view query_params) -> std::string;

    /// Parse channel info from JSON response.
    static auto parse_channel_response(std::string_view json_str) -> std::optional<TwitchChannelInfo>;

    /// Parse user ID from users endpoint response.
    static auto parse_user_id_response(std::string_view json_str) -> std::optional<std::string>;
};

} // namespace announcement
