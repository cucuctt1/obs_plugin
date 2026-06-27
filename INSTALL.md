# OBS Announcement Plugin — Installation Guide

## What It Does

When you click **Start Streaming** in OBS, the plugin:
1. Fetches your current Twitch stream title and category
2. Builds a pre-filled X (Twitter) post
3. Opens it in your default browser
4. You press **Post** on X yourself

No UI. No buttons. Fully automatic.

---

## Quick Install (Windows)

### Step 1: Copy the plugin file

Copy `obs-announcement.dll` to:

```
C:\Users\<YourName>\AppData\Roaming\obs-studio\plugins\obs-announcement\bin\64bit\
```

Or for all users (requires admin):

```
C:\Program Files\obs-studio\obs-plugins\64bit\
```

Also copy the `data\` folder to:

```
C:\Users\<YourName>\AppData\Roaming\obs-studio\plugins\obs-announcement\data\
```

### Step 2: Restart OBS Studio

Close and reopen OBS. The plugin loads automatically.

### Step 3: Verify it loaded

In OBS: **Help → Log Files → View Current Log**

Search for `[announcement]`. You should see:

```
[announcement] OBS Announcement Plugin v1.0.0
[announcement] Plugin ready. Start streaming to trigger.
```

### Step 4: Configure Twitch API

Open this file in Notepad:

```
%APPDATA%\obs-studio\global.ini
```

Add this section at the bottom:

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

#### Getting Twitch Client ID

1. Go to https://dev.twitch.tv/console/apps
2. Click **Register Your Application**
3. Name: `OBS Announce`
4. OAuth Redirect URL: `http://localhost:8080/callback`
5. Category: `Application Integration`
6. Click **Create**
7. Copy the **Client ID**

#### Getting Broadcaster ID

Option A — Use the Twitch CLI:
```
twitch token
twitch api get /users -q login=YOUR_USERNAME
```

Option B — Use curl in PowerShell:
```powershell
curl -H "Client-Id: YOUR_CLIENT_ID" "https://api.twitch.tv/helix/users?login=YOUR_USERNAME"
```
Copy the `"id"` from the response.

### Step 5: Done

Click **Start Streaming** in OBS. After your configured delay (default 5 seconds), your browser opens with a pre-filled tweet.

---

## Configuration Reference

| Setting | Values | Default | Description |
|---|---|---|---|
| `auto_announce` | `true` / `false` | `true` | Auto-post when stream starts |
| `announce_delay` | `0`–`60` | `5` | Seconds to wait before posting |
| `platform_x` | `true` / `false` | `true` | Enable X (Twitter) posting |
| `twitch_client_id` | string | (empty) | Twitch application Client ID |
| `twitch_broadcaster_id` | string | (empty) | Your numeric Twitch user ID |
| `active_template` | template name | `Gaming` | One of: Gaming, Just Chatting, Speedrun, Art, Music, Coding |
| `auto_select_template` | `true` / `false` | `true` | Auto-pick template based on your Twitch category |

---

## Template Variables

Your tweet template can use these:

| Variable | Replaced With |
|---|---|
| `{title}` | Your current Twitch stream title |
| `{category}` | Your current Twitch game/category |
| `{url}` | Your Twitch channel URL (`https://twitch.tv/...`) |
| `{username}` | Your Twitch username |
| `{date}` | Current date (YYYY-MM-DD) |
| `{time}` | Current time (HH:MM) |
| `{auto_hashtags}` | Auto-generated hashtag from category |

---

## Dependencies

**Zero extra installs needed.** The plugin only depends on:

| DLL | Provided By |
|---|---|
| `obs.dll` | OBS Studio (always present) |
| `obs-frontend-api.dll` | OBS Studio (always present) |
| `WINHTTP.dll` | Windows (built-in) |
| `SHELL32.dll` | Windows (built-in) |
| `KERNEL32.dll` | Windows (built-in) |

No Qt. No libcurl. No external runtime.

---

## Troubleshooting

### Plugin doesn't load
- Check OBS log: **Help → Log Files → View Current Log**
- Search for `[announcement]` — if missing, the DLL isn't loading
- Make sure the DLL is in the correct folder
- Check OBS is 64-bit (the plugin is 64-bit only)

### "NOT authenticated" in log
- Set `twitch_client_id` in `global.ini`
- Set `twitch_broadcaster_id` in `global.ini`
- Restart OBS after editing config

### Browser doesn't open
- Check OBS log for errors
- Make sure `platform_x=true` in config
- Check your default browser is set in Windows

### Wrong template / tweet content
- Edit templates via the config (templates are stored in plugin code)
- Check `active_template` setting matches an existing template name

---

## Uninstall

Delete these folders:

```
%APPDATA%\obs-studio\plugins\obs-announcement\
```

And remove the `[announcement]` section from `%APPDATA%\obs-studio\global.ini`.
