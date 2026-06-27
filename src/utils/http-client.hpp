#pragma once

#include <string>
#include <string_view>
#include <vector>
#include <utility>

namespace announcement::utils {

/// Simple HTTP response.
struct HttpResponse {
    int status_code = 0;
    std::string body;
};

/// A header name-value pair.
using HttpHeader = std::pair<std::string, std::string>;

/**
 * Minimal HTTP client using WinHTTP (Windows) / libcurl (macOS/Linux).
 * Zero external dependencies on Windows — WinHTTP is built into the OS.
 */
class HttpClient {
public:
    HttpClient();
    ~HttpClient();

    HttpClient(const HttpClient&) = delete;
    HttpClient& operator=(const HttpClient&) = delete;

    /// Perform a GET request.
    auto get(std::string_view url,
             const std::vector<HttpHeader>& headers = {}) -> HttpResponse;

    /// Perform a POST request with URL-encoded form data.
    auto post(std::string_view url,
              std::string_view body,
              const std::vector<HttpHeader>& headers = {}) -> HttpResponse;

private:
#ifdef _WIN32
    void* session_ = nullptr; // HINTERNET
#else
    void* curl_ = nullptr;    // CURL*
#endif
};

} // namespace announcement::utils
