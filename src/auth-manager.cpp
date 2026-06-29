#include "auth-manager.hpp"
#include "browser-launcher.hpp"
#include "utils/url-encoding.hpp"
#include "utils/http-client.hpp"

#include <obs-module.h>
#include <obs-frontend-api.h>
#include <util/config-file.h>

#include <nlohmann/json.hpp>

#include <chrono>
#include <random>
#include <sstream>
#include <cstring>

namespace announcement {

// ---- OAuthTokens ----

auto OAuthTokens::is_expired() const -> bool {
    if (!is_valid()) return true;

    auto now = std::chrono::duration_cast<std::chrono::seconds>(
        std::chrono::system_clock::now().time_since_epoch()
    ).count();

    return (obtained_at + expires_in - 60) <= now;
}

auto OAuthTokens::is_valid() const -> bool {
    return !access_token.empty() && !client_id.empty() && expires_in > 0;
}

// ---- AuthManager ----

AuthManager::AuthManager() {
    load();
}

void AuthManager::load() {
    auto* config = obs_frontend_get_global_config();
    if (!config) return;

    auto safe_str = [](config_t* c, const char* s, const char* k) -> std::string {
        const char* v = config_get_string(c, s, k);
        return v ? v : "";
    };

    tokens_.access_token  = safe_str(config, "announcement", "twitch_access_token");
    tokens_.refresh_token = safe_str(config, "announcement", "twitch_refresh_token");
    tokens_.client_id     = safe_str(config, "announcement", "twitch_client_id");
    tokens_.expires_in    = config_get_int(config, "announcement", "twitch_expires_in");
    tokens_.obtained_at   = config_get_int(config, "announcement", "twitch_obtained_at");

    blog(LOG_INFO, "[announcement] Loaded OAuth tokens from config");
}

void AuthManager::save() {
    auto* config = obs_frontend_get_global_config();
    if (!config) return;

    config_set_string(config, "announcement", "twitch_access_token", tokens_.access_token.c_str());
    config_set_string(config, "announcement", "twitch_refresh_token", tokens_.refresh_token.c_str());
    config_set_string(config, "announcement", "twitch_client_id", tokens_.client_id.c_str());
    config_set_int(config, "announcement", "twitch_expires_in", static_cast<int>(tokens_.expires_in));
    config_set_int(config, "announcement", "twitch_obtained_at", static_cast<int>(tokens_.obtained_at));
    config_save_safe(config, "tmp", nullptr);

    blog(LOG_INFO, "[announcement] Saved OAuth tokens to config");
}

void AuthManager::begin_auth_flow() {
    code_verifier_ = generate_pkce_verifier();
    state_ = generate_state();
    std::string challenge = generate_pkce_challenge(code_verifier_);

    std::string auth_url = std::string(AUTH_URL)
        + "?client_id=" + std::string(CLIENT_ID)
        + "&redirect_uri=" + utils::url_encode(REDIRECT_URI)
        + "&response_type=code"
        + "&scope=" + utils::url_encode(SCOPES)
        + "&state=" + state_
        + "&code_challenge=" + challenge
        + "&code_challenge_method=S256";

    blog(LOG_INFO, "[announcement] Opening auth URL: %s", auth_url.c_str());
    utils::open_browser(auth_url);
}

void AuthManager::handle_callback(std::string_view code) {
    std::string post_data = "client_id=" + std::string(CLIENT_ID)
        + "&code=" + std::string(code)
        + "&grant_type=authorization_code"
        + "&redirect_uri=" + utils::url_encode(REDIRECT_URI)
        + "&code_verifier=" + code_verifier_;

    utils::HttpClient client;
    auto resp = client.post(TOKEN_URL, post_data, {
        {"Accept", "application/json"}
    });

    if (resp.status_code != 200 || resp.body.empty()) {
        blog(LOG_ERROR, "[announcement] Token exchange failed: HTTP %d", resp.status_code);
        return;
    }

    try {
        auto json = nlohmann::json::parse(resp.body);

        if (json.contains("access_token")) {
            tokens_.access_token = json["access_token"].get<std::string>();
            tokens_.refresh_token = json.value("refresh_token", "");
            tokens_.expires_in = json.value("expires_in", 0);

            auto now = std::chrono::duration_cast<std::chrono::seconds>(
                std::chrono::system_clock::now().time_since_epoch()
            ).count();
            tokens_.obtained_at = now;

            save();

            blog(LOG_INFO, "[announcement] Successfully obtained OAuth tokens");

            if (auth_callback_) {
                auth_callback_(true);
            }
        } else {
            std::string error_msg = json.value("message", "Unknown error");
            blog(LOG_ERROR, "[announcement] Token exchange error: %s", error_msg.c_str());
        }
    } catch (const nlohmann::json::exception& e) {
        blog(LOG_ERROR, "[announcement] JSON parse error in token exchange: %s", e.what());
    }
}

auto AuthManager::refresh_access_token() -> bool {
    if (tokens_.refresh_token.empty()) {
        blog(LOG_WARNING, "[announcement] No refresh token available");
        return false;
    }

    std::string post_data = "client_id=" + std::string(CLIENT_ID)
        + "&grant_type=refresh_token"
        + "&refresh_token=" + tokens_.refresh_token;

    utils::HttpClient client;
    auto resp = client.post(TOKEN_URL, post_data, {
        {"Accept", "application/json"}
    });

    if (resp.status_code != 200 || resp.body.empty()) return false;

    try {
        auto json = nlohmann::json::parse(resp.body);
        if (json.contains("access_token")) {
            tokens_.access_token = json["access_token"].get<std::string>();
            tokens_.refresh_token = json.value("refresh_token", tokens_.refresh_token);
            tokens_.expires_in = json.value("expires_in", 0);

            auto now = std::chrono::duration_cast<std::chrono::seconds>(
                std::chrono::system_clock::now().time_since_epoch()
            ).count();
            tokens_.obtained_at = now;

            save();
            return true;
        }
    } catch (...) {
        return false;
    }

    return false;
}

auto AuthManager::get_access_token() const -> std::string {
    return tokens_.access_token;
}

auto AuthManager::get_client_id() const -> std::string {
    return tokens_.client_id;
}

auto AuthManager::is_authenticated() const -> bool {
    if (!tokens_.is_valid()) return false;
    if (tokens_.is_expired()) return false;
    return true;
}

void AuthManager::set_auth_callback(AuthCallback callback) {
    auth_callback_ = std::move(callback);
}

// ---- Helper methods ----

auto AuthManager::generate_pkce_verifier() -> std::string {
    static const char chars[] =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-._~";
    static constexpr size_t verifier_length = 128;

    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<size_t> dist(0, sizeof(chars) - 2);

    std::string verifier;
    verifier.reserve(verifier_length);
    for (size_t i = 0; i < verifier_length; ++i) {
        verifier += chars[dist(gen)];
    }
    return verifier;
}

auto AuthManager::generate_pkce_challenge(std::string_view verifier) -> std::string {
    return std::string(verifier);
}

auto AuthManager::generate_state() -> std::string {
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<uint64_t> dist;

    std::ostringstream ss;
    ss << std::hex << dist(gen) << dist(gen);
    return ss.str();
}

} // namespace announcement
