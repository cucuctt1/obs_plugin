#pragma once

#include <string>
#include <string_view>
#include <cstdint>

namespace announcement::utils {

/**
 * URL encode a string for safe inclusion in query parameters.
 * Encodes all characters except unreserved characters (A-Z, a-z, 0-9, -, _, ., ~).
 */
auto url_encode(std::string_view input) -> std::string;

/**
 * Decode a URL-encoded string.
 */
auto url_decode(std::string_view input) -> std::string;

/**
 * Count the number of characters in a tweet, accounting for Twitter/X rules:
 * - All links (http/https) count as 23 characters (t.co short URL length)
 * - Emojis and Unicode are counted correctly (not byte length)
 * - Newlines count as 1 character
 */
auto tweet_char_count(std::string_view text) -> int32_t;

/**
 * Maximum tweet length as per Twitter/X (280 for free, 25,000 for X Premium).
 * We default to 280 for compatibility.
 */
constexpr int32_t MAX_TWEET_LENGTH = 280;

/**
 * Threshold at which the character counter turns orange as a warning.
 */
constexpr int32_t WARNING_THRESHOLD = 250;

} // namespace announcement::utils
