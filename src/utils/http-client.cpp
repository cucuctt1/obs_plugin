#include "http-client.hpp"

#include <obs-module.h>

#ifdef _WIN32
#include <windows.h>
#include <winhttp.h>
#include <string>
#include <vector>

#pragma comment(lib, "winhttp.lib")
#else
#include <curl/curl.h>
#endif

namespace announcement::utils {

// ─── Windows: WinHTTP ──────────────────────────────────────────────

#ifdef _WIN32

HttpClient::HttpClient() {
    session_ = WinHttpOpen(
        L"OBS-Announcement/1.0",
        WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
        WINHTTP_NO_PROXY_NAME,
        WINHTTP_NO_PROXY_BYPASS,
        0
    );
}

HttpClient::~HttpClient() {
    if (session_) {
        WinHttpCloseHandle(session_);
    }
}

static auto wide(std::string_view s) -> std::wstring {
    if (s.empty()) return {};
    int len = MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);
    std::wstring w(len, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), &w[0], len);
    return w;
}

static auto narrow(std::wstring_view ws) -> std::string {
    if (ws.empty()) return {};
    int len = WideCharToMultiByte(CP_UTF8, 0, ws.data(), static_cast<int>(ws.size()),
                                  nullptr, 0, nullptr, nullptr);
    std::string s(len, '\0');
    WideCharToMultiByte(CP_UTF8, 0, ws.data(), static_cast<int>(ws.size()),
                        &s[0], len, nullptr, nullptr);
    return s;
}

static auto parse_url(std::string_view url) -> std::tuple<std::wstring, std::wstring, WORD, std::wstring> {
    URL_COMPONENTS uc = {};
    uc.dwStructSize = sizeof(uc);

    std::wstring wurl = wide(url);

    wchar_t host[256] = {};
    wchar_t path[1024] = {};

    uc.dwHostNameLength = 255;
    uc.lpszHostName = host;
    uc.dwUrlPathLength = 1023;
    uc.lpszUrlPath = path;

    WinHttpCrackUrl(wurl.c_str(), static_cast<DWORD>(wurl.size()), 0, &uc);

    std::wstring host_str(host, uc.dwHostNameLength);
    std::wstring path_str(path, uc.dwUrlPathLength);
    if (path_str.empty()) path_str = L"/";

    return {host_str, path_str, uc.nPort, L""};
}

auto HttpClient::get(std::string_view url, const std::vector<HttpHeader>& headers) -> HttpResponse {
    HttpResponse resp;
    if (!session_) return resp;

    auto [host, path, port, _] = parse_url(url);
    if (port == 0) port = (url.find("https://") == 0) ? 443 : 80;

    bool is_https = (port == 443);

    HINTERNET conn = WinHttpConnect(session_, host.c_str(), port, 0);
    if (!conn) return resp;

    HINTERNET req = WinHttpOpenRequest(conn, L"GET", path.c_str(), nullptr,
                                       WINHTTP_NO_REFERER,
                                       WINHTTP_DEFAULT_ACCEPT_TYPES,
                                       is_https ? WINHTTP_FLAG_SECURE : 0);
    if (!req) {
        WinHttpCloseHandle(conn);
        return resp;
    }

    // Add custom headers
    for (const auto& [name, value] : headers) {
        std::string hdr = name + ": " + value;
        std::wstring whdr = wide(hdr);
        WinHttpAddRequestHeaders(req, whdr.c_str(), static_cast<DWORD>(whdr.size()),
                                 WINHTTP_ADDREQ_FLAG_ADD);
    }

    WinHttpSendRequest(req, WINHTTP_NO_ADDITIONAL_HEADERS, 0,
                       WINHTTP_NO_REQUEST_DATA, 0, 0, 0);
    WinHttpReceiveResponse(req, nullptr);

    // Read status code
    DWORD status = 0;
    DWORD status_size = sizeof(status);
    WinHttpQueryHeaders(req, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                        WINHTTP_HEADER_NAME_BY_INDEX, &status, &status_size,
                        WINHTTP_NO_HEADER_INDEX);
    resp.status_code = static_cast<int>(status);

    // Read body
    DWORD bytes_available = 0;
    while (WinHttpQueryDataAvailable(req, &bytes_available) && bytes_available > 0) {
        std::vector<char> buf(bytes_available + 1, '\0');
        DWORD bytes_read = 0;
        if (WinHttpReadData(req, buf.data(), bytes_available, &bytes_read)) {
            resp.body.append(buf.data(), bytes_read);
        }
    }

    WinHttpCloseHandle(req);
    WinHttpCloseHandle(conn);
    return resp;
}

auto HttpClient::post(std::string_view url, std::string_view body,
                      const std::vector<HttpHeader>& headers) -> HttpResponse {
    HttpResponse resp;
    if (!session_) return resp;

    auto [host, path, port, _] = parse_url(url);
    if (port == 0) port = (url.find("https://") == 0) ? 443 : 80;

    bool is_https = (port == 443);

    HINTERNET conn = WinHttpConnect(session_, host.c_str(), port, 0);
    if (!conn) return resp;

    HINTERNET req = WinHttpOpenRequest(conn, L"POST", path.c_str(), nullptr,
                                       WINHTTP_NO_REFERER,
                                       WINHTTP_DEFAULT_ACCEPT_TYPES,
                                       is_https ? WINHTTP_FLAG_SECURE : 0);
    if (!req) {
        WinHttpCloseHandle(conn);
        return resp;
    }

    // Default content-type for POST
    std::wstring whdr = L"Content-Type: application/x-www-form-urlencoded";
    WinHttpAddRequestHeaders(req, whdr.c_str(), static_cast<DWORD>(whdr.size()),
                             WINHTTP_ADDREQ_FLAG_ADD);

    // Add custom headers
    for (const auto& [name, value] : headers) {
        std::string hdr = name + ": " + value;
        whdr = wide(hdr);
        WinHttpAddRequestHeaders(req, whdr.c_str(), static_cast<DWORD>(whdr.size()),
                                 WINHTTP_ADDREQ_FLAG_ADD);
    }

    std::string body_str(body);
    WinHttpSendRequest(req, WINHTTP_NO_ADDITIONAL_HEADERS, 0,
                       const_cast<char*>(body_str.data()),
                       static_cast<DWORD>(body_str.size()),
                       static_cast<DWORD>(body_str.size()), 0);
    WinHttpReceiveResponse(req, nullptr);

    DWORD status = 0;
    DWORD status_size = sizeof(status);
    WinHttpQueryHeaders(req, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                        WINHTTP_HEADER_NAME_BY_INDEX, &status, &status_size,
                        WINHTTP_NO_HEADER_INDEX);
    resp.status_code = static_cast<int>(status);

    DWORD bytes_available = 0;
    while (WinHttpQueryDataAvailable(req, &bytes_available) && bytes_available > 0) {
        std::vector<char> buf(bytes_available + 1, '\0');
        DWORD bytes_read = 0;
        if (WinHttpReadData(req, buf.data(), bytes_available, &bytes_read)) {
            resp.body.append(buf.data(), bytes_read);
        }
    }

    WinHttpCloseHandle(req);
    WinHttpCloseHandle(conn);
    return resp;
}

// ─── macOS/Linux: libcurl ─────────────────────────────────────────

#else

namespace {
    static size_t curl_write_cb(void* contents, size_t size, size_t nmemb, void* userp) {
        auto* str = static_cast<std::string*>(userp);
        size_t total = size * nmemb;
        str->append(static_cast<char*>(contents), total);
        return total;
    }
}

HttpClient::HttpClient() {
    curl_ = curl_easy_init();
}

HttpClient::~HttpClient() {
    if (curl_) curl_easy_cleanup(static_cast<CURL*>(curl_));
}

auto HttpClient::get(std::string_view url, const std::vector<HttpHeader>& headers) -> HttpResponse {
    HttpResponse resp;
    auto* curl = static_cast<CURL*>(curl_);
    if (!curl) return resp;

    curl_easy_setopt(curl, CURLOPT_URL, std::string(url).c_str());
    curl_easy_setopt(curl, CURLOPT_HTTPGET, 1L);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, curl_write_cb);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &resp.body);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 30L);
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);

    struct curl_slist* hdrs = nullptr;
    for (const auto& [name, value] : headers) {
        std::string h = name + ": " + value;
        hdrs = curl_slist_append(hdrs, h.c_str());
    }
    if (hdrs) curl_easy_setopt(curl, CURLOPT_HTTPHEADER, hdrs);

    CURLcode res = curl_easy_perform(curl);
    if (res == CURLE_OK) {
        long status = 0;
        curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &status);
        resp.status_code = static_cast<int>(status);
    }

    if (hdrs) curl_slist_free_all(hdrs);
    return resp;
}

auto HttpClient::post(std::string_view url, std::string_view body,
                      const std::vector<HttpHeader>& headers) -> HttpResponse {
    HttpResponse resp;
    auto* curl = static_cast<CURL*>(curl_);
    if (!curl) return resp;

    curl_easy_setopt(curl, CURLOPT_URL, std::string(url).c_str());
    curl_easy_setopt(curl, CURLOPT_POST, 1L);
    curl_easy_setopt(curl, CURLOPT_POSTFIELDS, std::string(body).c_str());
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, curl_write_cb);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &resp.body);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 30L);

    struct curl_slist* hdrs = nullptr;
    for (const auto& [name, value] : headers) {
        std::string h = name + ": " + value;
        hdrs = curl_slist_append(hdrs, h.c_str());
    }
    if (hdrs) curl_easy_setopt(curl, CURLOPT_HTTPHEADER, hdrs);

    CURLcode res = curl_easy_perform(curl);
    if (res == CURLE_OK) {
        long status = 0;
        curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &status);
        resp.status_code = static_cast<int>(status);
    }

    if (hdrs) curl_slist_free_all(hdrs);
    return resp;
}

#endif

} // namespace announcement::utils
