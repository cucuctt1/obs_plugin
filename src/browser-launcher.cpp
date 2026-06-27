#include "browser-launcher.hpp"

#include <cstdlib>

#ifdef _WIN32
#include <windows.h>
#include <shellapi.h>
#include <string>
#endif

namespace announcement::utils {

auto open_browser(std::string_view url) -> bool {
#ifdef _WIN32
    std::wstring wide_url(url.begin(), url.end());
    HINSTANCE result = ShellExecuteW(
        nullptr,        // hwnd
        L"open",        // operation
        wide_url.c_str(), // file/URL
        nullptr,        // parameters
        nullptr,        // directory
        SW_SHOWNORMAL   // show command
    );
    // ShellExecute returns a value > 32 on success
    return reinterpret_cast<INT_PTR>(result) > 32;
#elif defined(__APPLE__)
    std::string cmd = "open \"" + std::string(url) + "\"";
    return std::system(cmd.c_str()) == 0;
#else
    std::string cmd = "xdg-open \"" + std::string(url) + "\"";
    return std::system(cmd.c_str()) == 0;
#endif
}

} // namespace announcement::utils
