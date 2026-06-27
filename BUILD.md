# OBS Announcement Plugin — Build Guide (Headless)

> **No Qt dependency.** No dock widget. No UI.  
> The plugin detects when you click "Start Streaming" in OBS, fetches your Twitch
> channel info, builds a pre-filled X (Twitter) post link, and opens it in your
> default browser. You press "Post" on X yourself.

---

## Prerequisites

| Dependency | Version | Purpose |
|---|---|---|
| CMake | ≥ 3.20 | Build system |
| C++ Compiler | C++20 | MSVC 2022, GCC 11+, Clang 14+ |
| Git | Any | Fetching nlohmann/json if not installed |
| OBS Studio | ≥ 28.0 | Plugin host + SDK (libobs, obs-frontend-api) |
| libcurl | ≥ 7.80 | Twitch API HTTP requests |
| nlohmann/json | ≥ 3.11 | JSON parsing (auto-fetched if missing) |

**Qt is NOT required.** The plugin uses only OBS's C API (`obs-module.h`, `obs-frontend-api.h`).

---

## 1. Windows (MSVC 2022)

### 1.1 Install Tools

```powershell
winget install Kitware.CMake
winget install Microsoft.VisualStudio.2022.BuildTools --override "--add Microsoft.VisualStudio.Workload.VCTools"
winget install Git.Git
```

### 1.2 Install libcurl

```powershell
# Via vcpkg (recommended)
git clone https://github.com/Microsoft/vcpkg.git
cd vcpkg
.\bootstrap-vcpkg.bat
.\vcpkg install curl[winssl]:x64-windows
.\vcpkg integrate install
```

Or download prebuilt: https://curl.se/windows/

### 1.3 Build OBS Studio from Source (for the SDK)

```powershell
git clone --recursive https://github.com/obsproject/obs-studio.git
cd obs-studio

cmake -B build -G "Visual Studio 17 2022" -A x64 `
    -DCMAKE_INSTALL_PREFIX=./build/install `
    -DENABLE_PLUGINS=ON `
    -DENABLE_UI=ON

cmake --build build --config Release --parallel
```

The SDK will be at:
- Headers: `obs-studio/libobs/`
- Frontend API: `obs-studio/UI/obs-frontend-api/`
- Lib: `obs-studio/build/libobs/Release/obs.lib`
- Frontend lib: `obs-studio/build/UI/obs-frontend-api/Release/obs-frontend-api.lib`

### 1.4 Build the Plugin

```powershell
cd d:\obs_plugin

cmake -B build -G "Visual Studio 17 2022" -A x64 `
    -DOBS_SDK_PATH="C:/path/to/obs-studio" `
    -DOBS_FRONTEND_API_PATH="C:/path/to/obs-studio/UI/obs-frontend-api" `
    -DCMAKE_TOOLCHAIN_FILE="C:/path/to/vcpkg/scripts/buildsystems/vcpkg.cmake"

cmake --build build --config Release
```

Plugin output: `build/Release/obs-announcement.dll`

### 1.5 Install

```powershell
Copy-Item build\Release\obs-announcement.dll "C:\Program Files\obs-studio\obs-plugins\64bit\"
Copy-Item -Recurse data\ "C:\Program Files\obs-studio\data\obs-plugins\obs-announcement\"
```

---

## 2. macOS

### 2.1 Install Tools

```bash
brew install cmake git curl pkg-config
```

### 2.2 Build OBS Studio

```bash
git clone --recursive https://github.com/obsproject/obs-studio.git
cd obs-studio

cmake -B build \
    -DCMAKE_INSTALL_PREFIX=./build/install \
    -DENABLE_PLUGINS=ON \
    -DENABLE_UI=ON

cmake --build build --config Release --parallel $(sysctl -n hw.ncpu)
```

### 2.3 Build the Plugin

```bash
cd /path/to/obs_plugin

cmake -B build \
    -DOBS_SDK_PATH="$HOME/obs-studio" \
    -DOBS_FRONTEND_API_PATH="$HOME/obs-studio/UI/obs-frontend-api" \
    -DCMAKE_BUILD_TYPE=Release

cmake --build build --parallel $(sysctl -n hw.ncpu)
```

### 2.4 Install

```bash
mkdir -p ~/Library/Application\ Support/obs-studio/plugins/obs-announcement/bin
cp build/obs-announcement.so ~/Library/Application\ Support/obs-studio/plugins/obs-announcement/bin/
cp -r data/ ~/Library/Application\ Support/obs-studio/plugins/obs-announcement/data/
```

---

## 3. Linux (Ubuntu 22.04+)

### 3.1 Install Dependencies

```bash
sudo apt update
sudo apt install -y build-essential cmake git pkg-config \
    libcurl4-openssl-dev nlohmann-json3-dev \
    libgl1-mesa-dev libx11-dev libxcb1-dev libxcb-composite0-dev \
    libxcb-randr0-dev libxcb-shm0-dev libxcb-xinerama0-dev \
    libxcb-xfixes0-dev libxcomposite-dev libxdamage-dev \
    libxfixes-dev libxrandr-dev libpci-dev libdrm-dev \
    libasound2-dev libpulse-dev libjack-jackd2-dev \
    libavcodec-dev libavdevice-dev libavformat-dev libavutil-dev \
    libswscale-dev libmbedtls-dev libjansson-dev
```

### 3.2 Build OBS Studio

```bash
git clone --recursive https://github.com/obsproject/obs-studio.git
cd obs-studio

cmake -B build \
    -DCMAKE_INSTALL_PREFIX=/usr \
    -DENABLE_PLUGINS=ON \
    -DENABLE_UI=ON \
    -DCMAKE_BUILD_TYPE=Release

cmake --build build --parallel $(nproc)
sudo cmake --install build
```

### 3.3 Build & Install the Plugin

```bash
cd /path/to/obs_plugin

cmake -B build \
    -DOBS_SDK_PATH="/usr/include/obs" \
    -DOBS_FRONTEND_API_PATH="/usr/include/obs" \
    -DCMAKE_BUILD_TYPE=Release

cmake --build build --parallel $(nproc)

# Install
mkdir -p ~/.config/obs-studio/plugins/obs-announcement/bin/64bit
cp build/obs-announcement.so ~/.config/obs-studio/plugins/obs-announcement/bin/64bit/
cp -r data/ ~/.config/obs-studio/plugins/obs-announcement/data/
```

---

## 4. Configuration

Settings are stored in OBS's global config file. Edit these entries under the
`[announcement]` section:

### 4.1 OBS Config Location

| OS | Path |
|---|---|
| Windows | `%APPDATA%\obs-studio\global.ini` |
| macOS | `~/Library/Application Support/obs-studio/global.ini` |
| Linux | `~/.config/obs-studio/global.ini` |

### 4.2 Config Keys

```ini
[announcement]
# Auto-announce when you click "Start Streaming"
auto_announce=true

# Seconds to wait after stream starts before posting (0 = instant)
announce_delay=5

# Enable X (Twitter) posting
platform_x=true

# Twitch API credentials (REQUIRED — get from https://dev.twitch.tv/console)
twitch_client_id=your_client_id_here

# Your Twitch user ID or username for channel lookup
twitch_broadcaster_id=your_twitch_user_id

# Active template name (one of: Gaming, Just Chatting, Speedrun, Art, Music, Coding)
active_template=Gaming

# Auto-select template based on your current Twitch category
auto_select_template=true

# OAuth tokens (populated automatically after OAuth login)
twitch_access_token=
twitch_refresh_token=
twitch_expires_in=0
twitch_obtained_at=0
```

### 4.3 Getting Twitch Credentials

1. Go to https://dev.twitch.tv/console/apps
2. Register a new application
3. Set OAuth redirect URL to `http://localhost:8080/callback`
4. Copy the **Client ID**
5. To get your **Broadcaster ID**, use the Twitch CLI or API:
   ```bash
   curl -H "Client-Id: YOUR_CLIENT_ID" \
        -H "Authorization: Bearer YOUR_TOKEN" \
        "https://api.twitch.tv/helix/users?login=YOUR_TWITCH_USERNAME"
   ```

### 4.4 OAuth Login (one-time)

The plugin stores OAuth tokens in OBS config automatically after the OAuth flow.
To trigger login programmatically (for now, edit config manually or use a helper).

---

## 5. How It Works

```
User clicks "Start Streaming" in OBS
        │
        ▼
Plugin detects OBS_FRONTEND_EVENT_STREAMING_STARTING
        │
        ▼
Wait [announce_delay] seconds (configurable, default 5)
        │
        ▼
Fetch Twitch channel info (title, game) via Helix API
        │
        ▼
Process template: {title} → "Road to Radiant"
                  {category} → "VALORANT"
                  {url} → "https://twitch.tv/username"
        │
        ▼
Build X intent URL:
  https://twitter.com/intent/tweet?text=🔴%20LIVE%20NOW!%0A...
        │
        ▼
Open default browser (ShellExecute / open / xdg-open)
        │
        ▼
User presses "Post" on X
```

---

## 6. CMake Options

| Option | Default | Description |
|---|---|---|
| `OBS_SDK_PATH` | `C:/obs-studio` | OBS Studio source/SDK root |
| `OBS_FRONTEND_API_PATH` | (inferred) | Path to `obs-frontend-api.h` |
| `CMAKE_BUILD_TYPE` | — | `Release`, `Debug`, `RelWithDebInfo` |
| `CMAKE_TOOLCHAIN_FILE` | — | vcpkg toolchain (Windows) |

---

## 7. Troubleshooting

### Plugin not loading
Check OBS log: **Help → Log Files → View Current Log**. Search for `[announcement]`.

### "NOT authenticated"
Set `twitch_client_id` and run the OAuth flow. Check that tokens are in `global.ini`.

### "No broadcaster ID"
Set `twitch_broadcaster_id` to your numeric Twitch user ID (not username).

### Browser doesn't open
- Windows: ensure the URL is valid (check OBS log)
- Linux: install `xdg-utils` (`sudo apt install xdg-utils`)
- macOS: should work out of the box

### libcurl not found
- Windows: use vcpkg and pass `CMAKE_TOOLCHAIN_FILE`
- macOS: `brew install curl`
- Linux: `sudo apt install libcurl4-openssl-dev`

### Template variables not replaced
Make sure your template uses `{title}`, `{category}`, `{url}` — exact case matters.

---

## 8. Development

```bash
# First build
cmake -B build -DOBS_SDK_PATH=... -DCMAKE_BUILD_TYPE=Release
cmake --build build

# Incremental rebuild after code changes
cmake --build build

# Debug build
cmake -B build-debug -DOBS_SDK_PATH=... -DCMAKE_BUILD_TYPE=Debug
cmake --build build-debug
```

Copy the built `.dll`/`.so` to OBS's plugin directory and restart OBS to test.
Watch the OBS log for `[announcement]` messages.
