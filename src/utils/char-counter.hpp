#pragma once

#include <string_view>

namespace announcement::utils {

/**
 * Simple character counter result. See url-encoding.hpp for tweet_char_count()
 * which implements the full Twitter-aware counting logic.
 */

/// Returns the raw string length (in code points, not bytes).
/// For accurate tweet counting use utils::tweet_char_count().
inline auto raw_char_count(std::string_view text) -> int32_t {
    return static_cast<int32_t>(text.size());
}

} // namespace announcement::utils
