#pragma once

#include <string>
#include <string_view>

namespace announcement::utils {

/**
 * Open the given URL in the user's default web browser.
 * Uses platform-specific APIs:
 *   - Windows: ShellExecuteW
 *   - macOS: open command
 *   - Linux: xdg-open
 *
 * @return true if the browser was launched successfully.
 */
auto open_browser(std::string_view url) -> bool;

} // namespace announcement::utils
