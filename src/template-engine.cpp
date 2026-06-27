#include "template-engine.hpp"

#include <algorithm>
#include <cctype>
#include <ctime>
#include <regex>
#include <sstream>
#include <iomanip>

namespace announcement {

// ---- Template struct ----

auto Template::matches_category(std::string_view twitch_category) const -> bool {
    if (category_filter.empty()) return false;

    std::string filter_lower(category_filter);
    std::string cat_lower(twitch_category);

    auto to_lower = [](char c) -> char {
        return static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    };

    std::transform(filter_lower.begin(), filter_lower.end(), filter_lower.begin(), to_lower);
    std::transform(cat_lower.begin(), cat_lower.end(), cat_lower.begin(), to_lower);

    // Support wildcard matching: "*" matches anything
    if (filter_lower == "*") return true;

    return cat_lower.find(filter_lower) != std::string::npos;
}

// ---- TemplateEngine ----

TemplateEngine::TemplateEngine() {
    load_defaults();
}

void TemplateEngine::set_template(Template tmpl) {
    // Replace existing template with same name, or add new
    auto it = std::find_if(templates_.begin(), templates_.end(),
        [&](const Template& t) { return t.name == tmpl.name; });

    if (it != templates_.end()) {
        *it = std::move(tmpl);
    } else {
        templates_.push_back(std::move(tmpl));
    }
}

void TemplateEngine::remove_template(std::string_view name) {
    templates_.erase(
        std::remove_if(templates_.begin(), templates_.end(),
            [name](const Template& t) { return t.name == name; }),
        templates_.end()
    );
}

auto TemplateEngine::get_template(std::string_view name) const -> std::optional<Template> {
    for (const auto& t : templates_) {
        if (t.name == name) return t;
    }
    return std::nullopt;
}

auto TemplateEngine::get_all_templates() const -> const std::vector<Template>& {
    return templates_;
}

auto TemplateEngine::find_template_for_category(std::string_view category) const -> std::string {
    for (const auto& t : templates_) {
        if (t.matches_category(category)) {
            return t.name;
        }
    }
    // Fallback to first template
    if (!templates_.empty()) {
        return templates_.front().name;
    }
    return "";
}

auto TemplateEngine::category_to_hashtag(std::string_view category) -> std::string {
    std::string tag;
    tag.reserve(category.size() + 1);

    for (char c : category) {
        if (std::isalnum(static_cast<unsigned char>(c))) {
            tag += c;
        }
        // Spaces and special chars get removed (camel case style)
        // e.g., "Just Chatting" -> "JustChatting"
    }

    if (!tag.empty()) {
        return "#" + tag;
    }
    return "";
}

auto TemplateEngine::process(std::string_view template_text,
                             const TemplateVariables& vars) const -> std::string {
    std::string result(template_text);

    // Get current date/time
    auto now = std::time(nullptr);
    std::tm tm_now;

#ifdef _WIN32
    localtime_s(&tm_now, &now);
#else
    localtime_r(&now, &tm_now);
#endif

    // Format: YYYY-MM-DD
    std::ostringstream date_ss;
    date_ss << std::put_time(&tm_now, "%Y-%m-%d");
    std::string date_str = date_ss.str();

    // Format: HH:MM
    std::ostringstream time_ss;
    time_ss << std::put_time(&tm_now, "%H:%M");
    std::string time_str = time_ss.str();

    // Variable substitution map
    static const std::vector<std::pair<std::string_view, std::string TemplateVariables::*>> subs = {
        {"{title}",    &TemplateVariables::title},
        {"{category}", &TemplateVariables::category},
        {"{url}",      &TemplateVariables::url},
        {"{username}", &TemplateVariables::username},
        {"{date}",     nullptr},  // special: use date_str
        {"{time}",     nullptr},  // special: use time_str
    };

    // Replace known variables
    for (const auto& [pattern, member_ptr] : subs) {
        size_t pos = 0;
        std::string replacement;

        if (pattern == "{date}") {
            replacement = date_str;
        } else if (pattern == "{time}") {
            replacement = time_str;
        } else {
            replacement = vars.*member_ptr;
        }

        while ((pos = result.find(pattern, pos)) != std::string::npos) {
            result.replace(pos, pattern.size(), replacement);
            pos += replacement.size();
        }
    }

    // Handle {auto_hashtags} - generate hashtag from category
    {
        std::string auto_tag = category_to_hashtag(vars.category);
        std::string_view pattern = "{auto_hashtags}";
        size_t pos = 0;
        while ((pos = result.find(pattern, pos)) != std::string::npos) {
            result.replace(pos, pattern.size(), auto_tag);
            pos += auto_tag.size();
        }
    }

    return result;
}

void TemplateEngine::load_defaults() {
    templates_.clear();

    templates_.push_back({
        "Gaming",
        "🔴 LIVE NOW!\n\n{title}\n\n🎮 {category}\n\nWatch:\n{url}\n\n#twitch #streaming",
        ""  // Default, no specific category filter
    });

    templates_.push_back({
        "Just Chatting",
        "💬 LIVE - Just Chatting!\n\n{title}\n\nCome hang out and chat!\n{url}\n\n#JustChatting #Twitch",
        "just chatting"
    });

    templates_.push_back({
        "Speedrun",
        "⏱️ SPEEDRUN ATTEMPT!\n\n{title}\n\n🎮 {category}\n\nWatch the madness:\n{url}\n\n#Speedrun #Twitch",
        "speedrun"
    });

    templates_.push_back({
        "Art",
        "🎨 Creating art LIVE!\n\n{title}\n\n🎮 {category}\n\nWatch the creative process:\n{url}\n\n#Art #Twitch",
        "art"
    });

    templates_.push_back({
        "Music",
        "🎵 Making music LIVE!\n\n{title}\n\n🎮 {category}\n\nListen in:\n{url}\n\n#Music #Twitch",
        "music"
    });

    templates_.push_back({
        "Coding",
        "💻 Coding LIVE!\n\n{title}\n\n🎮 {category}\n\nWatch me build:\n{url}\n\n#Coding #Programming #Twitch",
        "coding"
    });
}

} // namespace announcement
