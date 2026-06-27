#pragma once

#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>
#include <optional>

namespace announcement {

/// Variables available for template substitution.
struct TemplateVariables {
    std::string title;       // Stream title from Twitch
    std::string category;    // Game/category name
    std::string url;         // Twitch channel URL
    std::string username;    // Twitch username
    std::string date;        // Current date (locale-aware)
    std::string time;        // Current time (locale-aware)
};

/// A named tweet template.
struct Template {
    std::string name;              // Display name (e.g., "Gaming", "Just Chatting")
    std::string content;           // Template text with {variables}
    std::string category_filter;   // If non-empty, auto-select when Twitch category matches

    /// Whether this template matches a given Twitch category.
    /// Performs case-insensitive comparison.
    auto matches_category(std::string_view twitch_category) const -> bool;
};

/**
 * Template engine that processes tweet templates.
 * Supports:
 *   - Variable substitution: {title}, {category}, {url}, {username}, {date}, {time}
 *   - Multiple named templates
 *   - Auto-template selection based on Twitch category
 *   - Auto-hashtag generation from category name
 */
class TemplateEngine {
public:
    TemplateEngine();

    /// Add or update a template.
    void set_template(Template tmpl);

    /// Remove a template by name.
    void remove_template(std::string_view name);

    /// Get a template by name. Returns nullopt if not found.
    auto get_template(std::string_view name) const -> std::optional<Template>;

    /// Get all registered templates.
    auto get_all_templates() const -> const std::vector<Template>&;

    /// Find the best-matching template for a given Twitch category.
    /// Returns the matching template name, or the first template if no match.
    auto find_template_for_category(std::string_view category) const -> std::string;

    /**
     * Process a template string, substituting all variables.
     * Also handles auto-hashtags: if the template contains {auto_hashtags},
     * it generates hashtags from the category name.
     */
    auto process(std::string_view template_text,
                 const TemplateVariables& vars) const -> std::string;

    /// Generate a hashtag from a category name (e.g., "VALORANT" -> "#VALORANT").
    static auto category_to_hashtag(std::string_view category) -> std::string;

    /// Load templates from plugin data/config.
    void load_defaults();

private:
    std::vector<Template> templates_;
};

} // namespace announcement
