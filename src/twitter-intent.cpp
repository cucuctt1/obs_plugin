#include "twitter-intent.hpp"
#include "browser-launcher.hpp"
#include "utils/url-encoding.hpp"

#include <obs-module.h>

#ifdef _WIN32
#include <windows.h>
#endif

namespace announcement {

auto TwitterIntent::build_intent_url(std::string_view tweet_text) -> std::string {
    std::string encoded = utils::url_encode(tweet_text);
    return std::string(INTENT_BASE_URL) + "?text=" + encoded;
}

auto TwitterIntent::open_tweet_intent(std::string_view tweet_text) -> bool {
    std::string url = build_intent_url(tweet_text);
    blog(LOG_INFO, "[announcement] Opening tweet intent: %s", url.c_str());
    return utils::open_browser(url);
}

auto TwitterIntent::copy_to_clipboard(std::string_view text) -> bool {
#ifdef _WIN32
    if (!OpenClipboard(nullptr)) {
        blog(LOG_ERROR, "[announcement] Failed to open clipboard");
        return false;
    }

    EmptyClipboard();

    // Allocate global memory for the text (UTF-8 in this case)
    size_t size = text.size() + 1;
    HGLOBAL hGlobal = GlobalAlloc(GMEM_MOVEABLE, size);
    if (!hGlobal) {
        CloseClipboard();
        return false;
    }

    char* pGlobal = static_cast<char*>(GlobalLock(hGlobal));
    if (!pGlobal) {
        GlobalFree(hGlobal);
        CloseClipboard();
        return false;
    }

    std::memcpy(pGlobal, text.data(), size);
    GlobalUnlock(hGlobal);

    // Set clipboard data as text
    if (!SetClipboardData(CF_TEXT, hGlobal)) {
        GlobalFree(hGlobal);
        CloseClipboard();
        return false;
    }

    CloseClipboard();
    blog(LOG_INFO, "[announcement] Tweet text copied to clipboard");
    return true;
#else
    // On macOS/Linux, we can use OBS frontend API or system commands
    // For simplicity, return false and let the UI handle this via Qt
    blog(LOG_WARNING, "[announcement] Clipboard copy not implemented for this platform");
    return false;
#endif
}

} // namespace announcement
