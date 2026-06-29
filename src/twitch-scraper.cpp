#include "twitch-scraper.hpp"
#include "utils/http-client.hpp"

#include <obs-module.h>
#include <gumbo.h>
#include <nlohmann/json.hpp>

#include <cstring>
#include <string>

namespace announcement {

// ═══════════════════════════════════════════════════════════════════
//  Gumbo DOM helpers
// ═══════════════════════════════════════════════════════════════════

namespace {

/// Recursively extract all text content from a node tree.
auto collect_text(const GumboNode* node) -> std::string {
    if (node->type == GUMBO_NODE_TEXT) {
        return node->v.text.text;
    }
    if (node->type == GUMBO_NODE_ELEMENT &&
        node->v.element.tag != GUMBO_TAG_SCRIPT &&
        node->v.element.tag != GUMBO_TAG_STYLE) {

        std::string result;
        auto& children = node->v.element.children;
        for (unsigned i = 0; i < children.length; ++i) {
            result += collect_text(static_cast<const GumboNode*>(children.data[i]));
        }
        return result;
    }
    return {};
}

/// Get an attribute value from a Gumbo element, or empty string.
auto get_attr(const GumboElement* el, const char* name) -> const char* {
    if (!el || !name) return "";
    auto* vec = &el->attributes;
    for (unsigned i = 0; i < vec->length; ++i) {
        auto* attr = static_cast<const GumboAttribute*>(vec->data[i]);
        if (std::strcmp(attr->name, name) == 0) {
            return attr->value;
        }
    }
    return "";
}

/// Check if an element has an attribute with the given exact value.
auto has_attr_eq(const GumboElement* el, const char* name, const char* value) -> bool {
    auto* val = get_attr(el, name);
    return val && std::strcmp(val, value) == 0;
}

/// Check if an element has an attribute whose value starts with prefix.
auto has_attr_prefix(const GumboElement* el, const char* name, const char* prefix) -> bool {
    auto* val = get_attr(el, name);
    if (!val || !*val) return false;
    return std::strncmp(val, prefix, std::strlen(prefix)) == 0;
}

/// Get the child vector for a node, or nullptr if it has no children.
auto children_of(const GumboNode* node) -> const GumboVector* {
    if (!node) return nullptr;
    switch (node->type) {
    case GUMBO_NODE_DOCUMENT: return &node->v.document.children;
    case GUMBO_NODE_ELEMENT:  return &node->v.element.children;
    default:                  return nullptr;
    }
}

/// Depth-first search for an element by tag + exact attribute match.
auto find_by_tag_attr(const GumboNode* root, GumboTag tag,
                       const char* attr_name, const char* attr_value)
    -> const GumboNode* {
    if (!root) return nullptr;

    // Check if current node is the target element
    if (root->type == GUMBO_NODE_ELEMENT) {
        auto& el = root->v.element;
        if (el.tag == tag && has_attr_eq(&el, attr_name, attr_value)) {
            return root;
        }
    }

    // Recurse into children
    auto* kids = children_of(root);
    if (!kids) return nullptr;
    for (unsigned i = 0; i < kids->length; ++i) {
        auto* found = find_by_tag_attr(
            static_cast<const GumboNode*>(kids->data[i]),
            tag, attr_name, attr_value);
        if (found) return found;
    }
    return nullptr;
}

/// Depth-first search for an element by tag + attribute prefix match.
auto find_by_tag_attr_prefix(const GumboNode* root, GumboTag tag,
                              const char* attr_name, const char* attr_prefix)
    -> const GumboNode* {
    if (!root) return nullptr;

    if (root->type == GUMBO_NODE_ELEMENT) {
        auto& el = root->v.element;
        if (el.tag == tag && has_attr_prefix(&el, attr_name, attr_prefix)) {
            return root;
        }
    }

    auto* kids = children_of(root);
    if (!kids) return nullptr;
    for (unsigned i = 0; i < kids->length; ++i) {
        auto* found = find_by_tag_attr_prefix(
            static_cast<const GumboNode*>(kids->data[i]),
            tag, attr_name, attr_prefix);
        if (found) return found;
    }
    return nullptr;
}

/// Depth-first search for the first element with the given tag.
auto find_first_by_tag(const GumboNode* root, GumboTag tag)
    -> const GumboNode* {
    if (!root) return nullptr;

    if (root->type == GUMBO_NODE_ELEMENT && root->v.element.tag == tag) {
        return root;
    }

    auto* kids = children_of(root);
    if (!kids) return nullptr;
    for (unsigned i = 0; i < kids->length; ++i) {
        auto* found = find_first_by_tag(
            static_cast<const GumboNode*>(kids->data[i]), tag);
        if (found) return found;
    }
    return nullptr;
}

/// Extract text from a node found by tag + exact attribute.
auto text_by_tag_attr(const GumboNode* root, GumboTag tag,
                       const char* attr_name, const char* attr_value)
    -> std::string {
    auto* node = find_by_tag_attr(root, tag, attr_name, attr_value);
    if (!node) return {};
    auto text = collect_text(node);
    // Trim whitespace
    auto start = text.find_first_not_of(" \t\n\r");
    if (start == std::string::npos) return {};
    auto end = text.find_last_not_of(" \t\n\r");
    return text.substr(start, end - start + 1);
}

/// Extract text from a node found by tag + attribute prefix.
auto text_by_tag_attr_prefix(const GumboNode* root, GumboTag tag,
                              const char* attr_name, const char* attr_prefix)
    -> std::string {
    auto* node = find_by_tag_attr_prefix(root, tag, attr_name, attr_prefix);
    if (!node) return {};
    auto text = collect_text(node);
    auto start = text.find_first_not_of(" \t\n\r");
    if (start == std::string::npos) return {};
    auto end = text.find_last_not_of(" \t\n\r");
    return text.substr(start, end - start + 1);
}

/// Get attribute value from a node found by tag + attribute prefix.
auto attr_by_tag_attr_prefix(const GumboNode* root, GumboTag tag,
                              const char* attr_name, const char* attr_prefix,
                              const char* target_attr)
    -> std::string {
    auto* node = find_by_tag_attr_prefix(root, tag, attr_name, attr_prefix);
    if (!node || node->type != GUMBO_NODE_ELEMENT) return {};
    auto* val = get_attr(&node->v.element, target_attr);
    return val ? val : "";
}

/// Extract text from the first element with the given tag.
auto text_by_tag(const GumboNode* root, GumboTag tag) -> std::string {
    auto* node = find_first_by_tag(root, tag);
    if (!node) return {};
    auto text = collect_text(node);
    auto start = text.find_first_not_of(" \t\n\r");
    if (start == std::string::npos) return {};
    auto end = text.find_last_not_of(" \t\n\r");
    return text.substr(start, end - start + 1);
}

/// Find element by data-a-target attribute value (any tag).
auto find_by_data_target(const GumboNode* root, const char* target)
    -> const GumboNode* {
    if (!root) return nullptr;

    if (root->type == GUMBO_NODE_ELEMENT) {
        auto& el = root->v.element;
        if (has_attr_eq(&el, "data-a-target", target)) {
            return root;
        }
    }

    auto* kids = children_of(root);
    if (!kids) return nullptr;
    for (unsigned i = 0; i < kids->length; ++i) {
        auto* found = find_by_data_target(
            static_cast<const GumboNode*>(kids->data[i]), target);
        if (found) return found;
    }
    return nullptr;
}

/// Find first child element with given tag inside a parent node.
auto find_child_tag(const GumboNode* parent, GumboTag tag)
    -> const GumboNode* {
    if (!parent) return nullptr;
    auto* kids = children_of(parent);
    if (!kids) return nullptr;
    for (unsigned i = 0; i < kids->length; ++i) {
        auto* child = static_cast<const GumboNode*>(kids->data[i]);
        if (child->type == GUMBO_NODE_ELEMENT && child->v.element.tag == tag) {
            return child;
        }
    }
    return nullptr;
}

} // anonymous namespace

// ═══════════════════════════════════════════════════════════════════
//  TwitchScraper — GQL query builder
// ═══════════════════════════════════════════════════════════════════

auto TwitchScraper::build_gql_query(std::string_view username) -> std::string {
    return std::string();
}

// ═══════════════════════════════════════════════════════════════════
//  TwitchScraper — GQL fetch
// ═══════════════════════════════════════════════════════════════════

auto TwitchScraper::fetch_via_gql(std::string_view username)
    -> std::optional<TwitchChannelInfo> {

    blog(LOG_INFO, "[announcement] Trying GQL for %s", username.data());

    // Plain GQL query (no persisted query — more reliable)
    std::string query = R"({"query":"query{user(login:\")" + std::string(username)
        + R"(\"){displayName stream{title game{name}} lastBroadcast{title game{name}}}}"})";

    // Wrap in array for Twitch GQL endpoint
    std::string body = "[" + query + "]";

    utils::HttpClient client;
    auto resp = client.post(GQL_URL, body, {
        {"Client-Id", CLIENT_ID},
        {"Accept", "application/json"}
    });

    if (resp.status_code != 200 || resp.body.empty()) {
        blog(LOG_INFO, "[announcement] GQL failed: HTTP %d", resp.status_code);
        return std::nullopt;
    }

    try {
        auto json = nlohmann::json::parse(resp.body);

        TwitchChannelInfo info;
        info.broadcaster_login = username;

        // Navigate: [0].data.user
        if (json.is_array() && !json.empty()) {
            auto& first = json[0];
            if (first.contains("data") && first["data"].contains("user")) {
                auto& user = first["data"]["user"];

                // Streamer name
                if (user.contains("displayName"))
                    info.broadcaster_name = user["displayName"].get<std::string>();

                // Live stream info
                if (user.contains("stream") && !user["stream"].is_null()) {
                    auto& stream = user["stream"];
                    if (stream.contains("title"))
                        info.title = stream["title"].get<std::string>();
                    if (stream.contains("game") && !stream["game"].is_null())
                        info.game_name = stream["game"]["name"].get<std::string>();
                }

                // Fallback: last broadcast (for offline channels)
                if (info.title.empty() && user.contains("lastBroadcast") && !user["lastBroadcast"].is_null()) {
                    auto& last = user["lastBroadcast"];
                    if (last.contains("title"))
                        info.title = last["title"].get<std::string>();
                    if (last.contains("game") && !last["game"].is_null())
                        info.game_name = last["game"]["name"].get<std::string>();
                }
            }
        }

        if (info.broadcaster_name.empty())
            info.broadcaster_name = username;

        blog(LOG_INFO, "[announcement] GQL result: title='%s' game='%s' name='%s'",
             info.title.c_str(), info.game_name.c_str(), info.broadcaster_name.c_str());

        return info;
    } catch (const std::exception& e) {
        blog(LOG_ERROR, "[announcement] GQL parse error: %s", e.what());
        return std::nullopt;
    }
}

// ═══════════════════════════════════════════════════════════════════
//  TwitchScraper — HTML fallback
// ═══════════════════════════════════════════════════════════════════

auto TwitchScraper::fetch_via_html(std::string_view username)
    -> std::optional<TwitchChannelInfo> {

    std::string url = "https://www.twitch.tv/" + std::string(username);
    blog(LOG_INFO, "[announcement] HTML fallback: %s", url.c_str());

    utils::HttpClient client;
    auto resp = client.get(url, {
        {"User-Agent", "Mozilla/5.0 (Windows NT 10.0; Win64; x64)"},
        {"Accept",     "text/html,application/xhtml+xml"}
    });

    if (resp.status_code != 200 || resp.body.empty()) {
        blog(LOG_ERROR,
             "[announcement] Failed to download channel page: HTTP %d",
             resp.status_code);
        return std::nullopt;
    }

    blog(LOG_INFO,
         "[announcement] Downloaded %zu bytes from %s",
         resp.body.size(), url.c_str());

    // ── 2. Parse HTML ─────────────────────────────────────────
    auto* output = gumbo_parse_with_options(
        &kGumboDefaultOptions,
        resp.body.data(),
        resp.body.size());

    if (!output || !output->root) {
        blog(LOG_ERROR, "[announcement] Gumbo failed to parse HTML");
        if (output) gumbo_destroy_output(&kGumboDefaultOptions, output);
        return std::nullopt;
    }

    const GumboNode* root = static_cast<const GumboNode*>(output->root);

    // ── 3. Extract data ─────────────────────────────────────

    // Strategy 1: data-a-target selectors
    std::string title;
    auto* title_node = find_by_data_target(root, "stream-title");
    if (title_node) {
        title = collect_text(title_node);
        auto s = title.find_first_not_of(" \t\n\r");
        auto e = title.find_last_not_of(" \t\n\r");
        if (s != std::string::npos) title = title.substr(s, e - s + 1);
        else title.clear();
        blog(LOG_INFO, "[announcement] Found stream-title via data-a-target");
    } else {
        blog(LOG_INFO, "[announcement] data-a-target='stream-title' NOT found");
    }

    // Strategy 2: Offline hero — last stream title in home-offline-carousel
    if (title.empty()) {
        // Look for <p> inside the home-offline-hero carousel
        auto* hero = find_by_data_target(root, "home-offline-carousel");
        if (hero) {
            auto* p = find_child_tag(hero, GUMBO_TAG_P);
            if (p) {
                title = collect_text(p);
                auto s = title.find_first_not_of(" \t\n\r");
                auto e = title.find_last_not_of(" \t\n\r");
                if (s != std::string::npos) title = title.substr(s, e - s + 1);
                else title.clear();
                blog(LOG_INFO, "[announcement] Found title via offline hero");
            }
        }
    }

    // Game: <a data-a-target="stream-game-link"> contains <span> with game name
    std::string game_name;
    auto* game_link_node = find_by_data_target(root, "stream-game-link");
    if (game_link_node) {
        // Try <span> first (live page), then <p> (offline page)
        auto* child = find_child_tag(game_link_node, GUMBO_TAG_SPAN);
        if (!child) child = find_child_tag(game_link_node, GUMBO_TAG_P);
        if (child) {
            game_name = collect_text(child);
            auto s = game_name.find_first_not_of(" \t\n\r");
            auto e = game_name.find_last_not_of(" \t\n\r");
            if (s != std::string::npos) game_name = game_name.substr(s, e - s + 1);
            else game_name.clear();
            blog(LOG_INFO, "[announcement] Found game via stream-game-link");
        }
    } else {
        blog(LOG_INFO, "[announcement] data-a-target='stream-game-link' NOT found");
    }

    // Fallback game: a[href^='/directory/category/']
    if (game_name.empty()) {
        game_name = text_by_tag_attr_prefix(root, GUMBO_TAG_A,
            "href", "/directory/category/");
        if (!game_name.empty())
            blog(LOG_INFO, "[announcement] Found game via /directory/category/ link");
    }

    // Streamer name: first <h1>
    std::string streamer_name = text_by_tag(root, GUMBO_TAG_H1);

    gumbo_destroy_output(&kGumboDefaultOptions, output);

    // ── 4. Build result (always succeed — support offline channels) ──
    TwitchChannelInfo info;
    info.title             = title;
    info.game_name         = game_name;
    info.broadcaster_login = std::string(username);
    info.broadcaster_name  = streamer_name.empty()
        ? std::string(username) : streamer_name;
    info.broadcaster_id    = "";

    blog(LOG_INFO,
         "[announcement] Scraped: title='%s' game='%s' streamer='%s'",
         info.title.c_str(),
         info.game_name.c_str(),
         info.broadcaster_name.c_str());

    return info;
}

// ═══════════════════════════════════════════════════════════════════
//  TwitchScraper — main entry
// ═══════════════════════════════════════════════════════════════════

auto TwitchScraper::fetch_channel_info(std::string_view username)
    -> std::optional<TwitchChannelInfo> {

    // Try GQL first (works for both online & offline)
    auto result = fetch_via_gql(username);
    if (result) return result;

    // Fall back to HTML scraping
    blog(LOG_INFO, "[announcement] GQL failed, trying HTML scrape...");
    return fetch_via_html(username);
}

} // namespace announcement
