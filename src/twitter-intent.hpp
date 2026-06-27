#pragma once

#include <string>
#include <string_view>

namespace announcement {

/**
 * Builds X (Twitter) intent URLs for pre-populated tweets.
 *
 * Uses the Web Intent API:
 *   https://twitter.com/intent/tweet?text=<encoded_text>
 *
 * The URL-encoded text is pre-populated in the tweet composer.
 * The user must press "Post" manually on X.
 */
class TwitterIntent {
public:
    /**
     * Build a tweet intent URL from the given text.
     * The text is URL-encoded for safe inclusion as a query parameter.
     *
     * @param tweet_text The full tweet text to pre-populate.
     * @return The complete https://twitter.com/intent/tweet?text=... URL.
     */
    static auto build_intent_url(std::string_view tweet_text) -> std::string;

    /**
     * Build and open the tweet intent URL in the default browser.
     * @return true if the browser was launched successfully.
     */
    static auto open_tweet_intent(std::string_view tweet_text) -> bool;

    /**
     * Copy tweet text to clipboard (platform-specific).
     * Uses OBS frontend API where available.
     */
    static auto copy_to_clipboard(std::string_view text) -> bool;

    /// Base URL for Twitter/X intent.
    static constexpr const char* INTENT_BASE_URL = "https://twitter.com/intent/tweet";

    /// Maximum tweet length.
    static constexpr int32_t MAX_TWEET_LENGTH = 280;
};

} // namespace announcement
