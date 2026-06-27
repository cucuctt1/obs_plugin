#pragma once

#include <string>
#include <string_view>
#include <functional>
#include <optional>

namespace announcement {

/**
 * OAuth 2.0 token data returned after successful authorization.
 */
struct OAuthTokens {
    std::string access_token;
    std::string refresh_token;
    std::string client_id;
    int64_t expires_in = 0;          // seconds until access token expires
    int64_t obtained_at = 0;         // unix timestamp when token was obtained

    /// Check if the access token is expired (with 60-second buffer).
    auto is_expired() const -> bool;

    /// Check if we have valid tokens.
    auto is_valid() const -> bool;
};

/**
 * Manages Twitch OAuth 2.0 authentication.
 *
 * Uses OAuth Authorization Code Flow with PKCE:
 * 1. User clicks "Login Twitch" in OBS UI
 * 2. Browser opens to Twitch authorization page
 * 3. After user approves, redirect to localhost callback
 * 4. Plugin starts a temporary HTTP server on localhost to capture the code
 * 5. Exchange code for tokens
 * 6. Store tokens securely in OBS config
 *
 * The refresh token is used to silently obtain new access tokens.
 */
class AuthManager {
public:
    /// Callback type for auth state changes.
    using AuthCallback = std::function<void(bool authenticated)>;

    AuthManager();

    /// Load saved tokens from OBS config.
    void load();

    /// Save current tokens to OBS config.
    void save();

    /// Begin the OAuth authorization flow (opens browser).
    void begin_auth_flow();

    /// Handle the OAuth callback (code exchange for tokens).
    void handle_callback(std::string_view code);

    /// Refresh the access token using the refresh token.
    auto refresh_access_token() -> bool;

    /// Get the current access token. Returns empty if not authenticated.
    auto get_access_token() const -> std::string;

    /// Get the client ID.
    auto get_client_id() const -> std::string;

    /// Check if we have a valid (non-expired) token.
    auto is_authenticated() const -> bool;

    /// Set a callback for auth state changes.
    void set_auth_callback(AuthCallback callback);

private:
    // Twitch OAuth endpoints
    static constexpr const char* AUTH_URL = "https://id.twitch.tv/oauth2/authorize";
    static constexpr const char* TOKEN_URL = "https://id.twitch.tv/oauth2/token";
    static constexpr const char* REDIRECT_URI = "http://localhost:8080/callback";
    static constexpr const char* CLIENT_ID = "";  // Must be set by user in settings

    // Scopes needed
    static constexpr const char* SCOPES = "channel:read:subscriptions";

    OAuthTokens tokens_;
    AuthCallback auth_callback_;

    /// Generate a PKCE code verifier and challenge.
    static auto generate_pkce_verifier() -> std::string;
    static auto generate_pkce_challenge(std::string_view verifier) -> std::string;

    /// Generate a random state parameter for CSRF protection.
    static auto generate_state() -> std::string;

    std::string code_verifier_;
    std::string state_;
};

} // namespace announcement
