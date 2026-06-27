#include "url-encoding.hpp"

#include <algorithm>
#include <cctype>
#include <iomanip>
#include <regex>
#include <sstream>

namespace announcement::utils {

auto url_encode(std::string_view input) -> std::string {
    std::ostringstream escaped;
    escaped.fill('0');
    escaped << std::hex;

    for (unsigned char c : input) {
        // Unreserved characters per RFC 3986
        if (std::isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') {
            escaped << c;
        } else if (c == ' ') {
            escaped << "%20";
        } else {
            escaped << std::uppercase;
            escaped << '%' << std::setw(2) << static_cast<int>(c);
            escaped << std::nouppercase;
        }
    }

    return escaped.str();
}

auto url_decode(std::string_view input) -> std::string {
    std::string result;
    result.reserve(input.size());

    for (size_t i = 0; i < input.size(); ++i) {
        if (input[i] == '%' && i + 2 < input.size()) {
            auto hex_to_int = [](char c) -> int {
                if (c >= '0' && c <= '9') return c - '0';
                if (c >= 'A' && c <= 'F') return c - 'A' + 10;
                if (c >= 'a' && c <= 'f') return c - 'a' + 10;
                return 0;
            };
            int high = hex_to_int(input[i + 1]);
            int low = hex_to_int(input[i + 2]);
            result += static_cast<char>((high << 4) | low);
            i += 2;
        } else if (input[i] == '+') {
            result += ' ';
        } else {
            result += input[i];
        }
    }

    return result;
}

auto tweet_char_count(std::string_view text) -> int32_t {
    // Use a regex to find all URLs in the text
    // Each URL (http/https) counts as 23 characters for t.co shortening
    static const std::regex url_regex(
        R"(https?://[^\s]+)",
        std::regex::icase | std::regex::optimize
    );

    int32_t total = 0;
    std::string text_str(text);
    auto words_begin = std::sregex_iterator(text_str.begin(), text_str.end(), url_regex);
    auto words_end = std::sregex_iterator();

    size_t last_end = 0;
    for (auto it = words_begin; it != words_end; ++it) {
        // Count characters between URLs normally
        std::string non_url(text_str.begin() + last_end, text_str.begin() + it->position());
        total += static_cast<int32_t>(non_url.size());

        // Each URL counts as 23 characters per Twitter's t.co shortening
        total += 23;

        last_end = it->position() + it->length();
    }

    // Count remaining characters after last URL
    std::string remaining(text_str.begin() + last_end, text_str.end());
    total += static_cast<int32_t>(remaining.size());

    return total;
}

} // namespace announcement::utils
