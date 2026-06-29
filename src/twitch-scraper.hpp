#pragma once

#include "twitch-api.hpp"        // for TwitchChannelInfo

#include <string>
#include <string_view>
#include <optional>

namespace announcement {

/**
 * Scrapes Twitch channel pages for stream metadata.
 *
 * Downloads the HTML of a Twitch channel page (twitch.tv/{username})
 * and extracts stream title, game/category, and broadcaster info
 * directly from the DOM — no API keys or OAuth required.
 *
 * Uses gumbo-parser internally for HTML5 parsing.
 */
class TwitchScraper {
public:
    TwitchScraper() = default;

    /**
     * Download and scrape a Twitch channel page.
     *
     * @param username  Twitch username (login), e.g. "shroud"
     * @returns Channel info if successful, std::nullopt on failure.
     */
    auto fetch_channel_info(std::string_view username)
        -> std::optional<TwitchChannelInfo>;

private:
    static constexpr const char* GQL_URL     = "https://gql.twitch.tv/gql";
    static constexpr const char* CLIENT_ID   = "kimne78kx3ncx6brgo4mv6wki5h1ko";
    static constexpr const char* CHANNEL_URL = "https://twitch.tv/";

    /// Fetch via GQL (primary — works for both online/offline).
    auto fetch_via_gql(std::string_view username) -> std::optional<TwitchChannelInfo>;

    /// Fallback: scrape HTML from channel page.
    auto fetch_via_html(std::string_view username) -> std::optional<TwitchChannelInfo>;

    /// Build the GQL query for stream + lastBroadcast info.
    static auto build_gql_query(std::string_view username) -> std::string;
};

} // namespace announcement
