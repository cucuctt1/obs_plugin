# OBS Announcement Plugin v1.0.0

> 🔴 **Headless.** Detects stream start in OBS → fetches Twitch title/category → opens browser with pre-filled X (Twitter) post. You press "Post" yourself.

## Quick Install

1. Download [`obs-announcement-v1.0.0.zip`](#) from assets below
2. Extract to `%APPDATA%\obs-studio\` (merge folders)
3. Restart OBS
4. Configure your Twitch API keys (see below)
5. Click **Start Streaming** → browser opens with tweet

## How It Works

```
"Start Streaming" clicked → wait N seconds →
fetch Twitch API (title + game) → build tweet template →
open https://twitter.com/intent/tweet?text=... in browser
```

## Configuration

Edit `%APPDATA%\obs-studio\global.ini` and add:

```ini
[announcement]
auto_announce=true
announce_delay=5
platform_x=true
twitch_client_id=YOUR_TWITCH_CLIENT_ID
twitch_broadcaster_id=YOUR_TWITCH_USER_ID
active_template=Gaming
auto_select_template=true
```

### Getting Twitch Credentials

1. Go to https://dev.twitch.tv/console/apps
2. Register a new app → OAuth redirect: `http://localhost:8080/callback`
3. Copy **Client ID**
4. Get your numeric **Broadcaster ID**:

```powershell
curl -H "Client-Id: YOUR_ID" "https://api.twitch.tv/helix/users?login=YOUR_USERNAME"
```

## Templates

Built-in templates with `{title}`, `{category}`, `{url}`, `{username}`, `{date}`, `{time}`, `{auto_hashtags}`:

| Template | Auto-selects for |
|---|---|
| Gaming | (default) |
| Just Chatting | Just Chatting |
| Speedrun | Speedrun |
| Art | Art |
| Music | Music |
| Coding | Coding |

## Dependencies

**Zero.** Only needs what comes with OBS: `obs.dll`, `obs-frontend-api.dll`, and Windows built-ins. No Qt, no libcurl, no external runtimes.

## Requirements

- OBS Studio 28.0+ (64-bit)
- Windows 10+

## Build from Source

```bash
git clone https://github.com/yourname/obs-announcement.git
cd obs-announcement
cmake -B build -DOBS_SDK_PATH=/path/to/obs-studio
cmake --build build --config Release
```

See [`BUILD.md`](BUILD.md) for full instructions.
