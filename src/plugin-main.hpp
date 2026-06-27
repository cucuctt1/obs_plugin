#pragma once

#include <obs-module.h>

/**
 * OBS Announcement Plugin (Headless)
 *
 * Detects when you click "Start Streaming" in OBS,
 * fetches your current Twitch stream title & category,
 * builds an X (Twitter) intent URL with a pre-filled post,
 * and opens it in your default browser.
 *
 * You press "Post" on X yourself — the plugin just opens the tab.
 *
 * No Qt dependency. Configuration via OBS global.ini config file.
 */

#define PLUGIN_NAME    "Announcement"
#define PLUGIN_VERSION "1.0.0"

bool obs_module_load();
void obs_module_unload();
void obs_module_post_load();
