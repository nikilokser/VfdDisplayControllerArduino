# VFD Display Controller — ESP32-C3

🇷🇺 [Русская версия](README.md)

An ESP32-C3 controller for a Futaba vacuum-fluorescent display with a built-in web interface, OpenWeatherMap weather integration, NTP time sync, and AI-powered phrase generation via an OpenAI-compatible LLM API.

---

## Hardware

| Component | Description |
|-----------|-------------|
| **MCU** | ESP32-C3 (any board) |
| **Display** | Futaba M202MD10C — 20×2 characters, VFD |
| **Interface** | UART, TX → pin 4, 9600 baud |

Wiring: ESP32-C3 `TX=4` → display RX. Power the display at 5 V / 12 V as per the datasheet.

---

## Features

### 🖥️ Display
- Top row — main text with horizontal scrolling (when text exceeds 20 characters)
- Bottom row — temperature on the left, current time on the right
- Cyrillic support via CP866 code page
- Temporary status messages that auto-clear after 5 seconds

### 📡 Wi-Fi
- Connects to your home network in STA mode
- Automatically falls back to an access point **`VFD-Control`** (password `12345678`) if connection fails
- Network credentials can be changed over the air via the web interface — no reflashing needed

### 🌐 Web Interface (port 80)
All settings are configured through a browser. The device IP address is shown on the display at startup.

| Section | What you configure |
|---------|--------------------|
| **Wi-Fi** | SSID and password |
| **Date & Time** | UTC offset (e.g. `+7`, `+3:30`) |
| **Weather** | City name, OpenWeatherMap API key |
| **Text** | Manual text or a phrase list for rotation |
| **Rotation** | Phrase interval (seconds), auto mode on/off |
| **LLM** | API URL, API key, model name, prompt |
| **LLM Context** | Which data to pass to the model (9 checkboxes) |
| **Night Mode** | Dim brightness during specific hours |
| **Display Off Schedule** | Blank the screen during specific hours |
| **WiFi Auto-Reconnect** | Retry on connection loss + periodic STA retry from AP mode |
| **Defaults** | Override factory defaults for text, timezone, prompts |

#### HTTP Endpoints
| URL | Method | Description |
|-----|--------|-------------|
| `/` | GET | Main settings page |
| `/save` | POST | Save and apply settings |
| `/status` | GET | JSON: Wi-Fi, time, weather, current phrase, display state |
| `/stats` | GET | JSON: uptime, heap, RSSI, LLM/weather counters |
| `/scan_wifi` | GET | JSON: list of available Wi-Fi networks |
| `/test_or` | GET | Test LLM phrase-batch generation |
| `/gen_phrase` | POST | Force-generate a new LLM phrase immediately |
| `/reboot` | POST | Reboot the device |
| `/defaults` | GET/POST | Manage persistent default settings |
| `/ota` | GET/POST | OTA firmware update page |

### 🕐 Time Sync (NTP)
- Servers: `pool.ntp.org`, `time.nist.gov`
- Configurable UTC offset supporting fractional zones (`+5:30`, `-3:00`)
- Time displayed as `HH:MM` on the bottom-right of the display

### 🌤️ Weather (OpenWeatherMap)
- Requires a free API key from [openweathermap.org](https://openweathermap.org)
- Two-step request: geocoding by city name → weather data by coordinates
- Updates every **10 minutes**
- Available weather data:

| Field | Description |
|-------|-------------|
| `temperatureC` | Air temperature, °C |
| `feelsLike` | Feels-like temperature, °C |
| `humidity` | Relative humidity, % |
| `windSpeed` | Wind speed, m/s |
| `description` | Localized description ("clear sky", "broken clouds", "light rain") |

You can choose to display **real temperature** or **feels-like temperature** on the bottom row via a checkbox in the web interface.

### 🤖 AI Phrase Generation (LLM)
- OpenAI-compatible chat API; the base URL is configurable in the web UI (default `https://ai.sverk.tech/v1`)
- Default model: `glm-5.3-flash-local-abl` (fast, Russian-native; the firmware sends it `reasoning_effort: low`)
- Alternative: `qwen3.8-flash-uncensored` — the firmware detects it by name and sends `reasoning_effort: none`
- One request returns a **batch of ~6 phrases** shown one per rotation; a new request is made only when the batch runs out
- The last 3 shown phrases are passed to the model with a "do not repeat" instruction
- Maximum phrase length: 160 characters
- Cooldown between requests: 30 seconds; on failure the retry happens after 5 minutes (not after the full rotation interval)
- Phrase rotation is paused during night mode and display-off hours, so no LLM requests are sent then
- "Generate phrase" button in the web UI triggers an immediate new batch

#### Configurable LLM Context
Each data point is independently toggled by a checkbox:

| Checkbox | Data | Example in prompt |
|----------|------|-------------------|
| **City** | City name from settings | `location=Tomsk` |
| **Time** | Current time HH:MM | `time=14:35` |
| **Temperature** | Air temperature | `temp=4.1°C` |
| **Weather description** | Text description | `weather=broken clouds` |
| **Humidity** | Air humidity | `humidity=72%` |
| **Wind** | Wind speed | `wind=3.5m/s` |
| **Feels like** | Apparent temperature | `feels=-2.0°C` |
| **Day of week** | Day name | `day=Wednesday` |
| **Season** | Current season | `season=winter` |

Example context line sent to the model:
```
Context: location=Tomsk, time=14:35, temp= 4.1°C, weather=broken clouds, humidity=72%, day=Wednesday, season=winter.
```

### 💡 Night Mode
- Dims the display to `Dimming::Minimum` during configured hours
- Supports midnight crossover (e.g. 23:00 → 07:00)
- Phrase rotation is automatically paused

### ⏹️ Display Off Schedule
- Screen is cleared with 20 spaces per row and switched to minimum brightness
- Configurable start and end hours
- Supports midnight crossover
- Phrase rotation is paused; all other processes (weather, time) keep running

### 📡 WiFi Auto-Reconnect
- On connection loss the device immediately attempts to reconnect (up to 3 retries) before falling back to AP mode
- Display shows "Reconnecting..." during attempts
- While in AP mode the device silently retries connecting to your network every 60 seconds

### 🔄 Display Text Modes

**Manual mode** — shows a fixed text string entered in the "Main text" field.

**Auto mode** — cycles through phrases from the local dictionary (one phrase per line). If LLM is enabled, it shows phrases from a batch fetched with a single request (one per rotation). On LLM failure, it falls back to the dictionary automatically.

### 📊 Device Statistics
`/stats` endpoint (auto-refreshes in the web UI every 5 seconds):

| Field | Description |
|-------|-------------|
| `uptime` | Device uptime (days, hours, minutes) |
| `free_heap` | Free heap memory, bytes |
| `min_free_heap` | Minimum heap ever recorded |
| `rssi` | Wi-Fi signal strength, dBm |
| `ntp_synced` | Whether NTP time is synced |
| `llm_ok / llm_err` | Successful / failed LLM requests |
| `weather_ok / weather_err` | Successful / failed weather requests |
| `display_state` | Current display state (active / night / off) |

### ⬆️ OTA Firmware Update
No USB cable needed — update over the browser:
1. In Arduino IDE: **Sketch → Export Compiled Binary** → get a `.bin` file
2. Open `http://<device-ip>/ota` in your browser
3. Select the `.bin` file → click Upload
4. The device reboots automatically

### 🛠️ Default Settings Page (`/defaults`)
A dedicated page to configure persistent fallback values used when no settings are stored in NVS:
- Timezone, city, default text, phrase dictionary
- Rotation interval, LLM model, LLM prompt
- Stored in a separate NVS namespace (`vfddef`) — untouched by regular saves
- "Reset to factory" button clears all custom defaults

---

## Setup

### 1. Required Libraries (Arduino IDE)
- `FutabaVfdM202MD10C`
- `ArduinoJson` v6
- `WiFiClientSecure` (included in ESP32 Arduino Core)
- `WebServer` (included in ESP32 Arduino Core)
- `Preferences` (included in ESP32 Arduino Core)
- `Update` (included in ESP32 Arduino Core)

> **Repository structure:** the sketch source files are in the `VfdDisplayControllerArduino/` subfolder.
> Open in Arduino IDE via: `File → Open → …/VfdDisplayControllerArduino/VfdDisplayControllerArduino/VfdDisplayControllerArduino.ino`

### 2. First Boot
1. Flash the firmware to the ESP32-C3
2. The device creates an access point **`VFD-Control`** (password `12345678`)
3. Connect to it and open `http://192.168.4.1`
4. Enter your home Wi-Fi credentials, city, and API keys
5. Click **Save**, then **Reboot**
6. The device IP address will appear on the display

### 3. API Keys
| Service | Where to get | Cost |
|---------|--------------|------|
| **OpenWeatherMap** | [openweathermap.org/api](https://openweathermap.org/api) → Free tier | Free (1000 req/day) |
| **LLM** | an OpenAI-compatible API key (default `ai.sverk.tech`) | depends on the provider |

### 4. Default Values
| Setting | Value |
|---------|-------|
| UTC offset | `+7` |
| City | `Tomsk` |
| Rotation interval | 3600 sec (1 hour) |
| LLM model | `glm-5.3-flash-local-abl` |
| LLM API URL | `https://ai.sverk.tech/v1` |
| Weather update interval | every 10 min |
| AP SSID | `VFD-Control` |
| AP password | `12345678` |

---

## Code Architecture

```
VfdDisplayControllerArduino.ino  — entry point, setup()/loop(), global objects
Config.h                         — all compile-time constants
DisplayManager.h/.cpp            — display control, scrolling, brightness
WeatherService.h/.cpp            — OpenWeatherMap requests
TimeService.h/.cpp               — NTP, UTC offset, time/date helpers
OpenRouterService.h/.cpp         — LLM HTTP requests (OpenAI-compatible API)
PhraseManager.h/.cpp             — phrase rotation, LLM calls, request counters
SettingsStore.h/.cpp             — NVS (Preferences) load/save, custom defaults
WebUi.h/.cpp                     — HTTP server, HTML page, API endpoints
WifiManagerEx.h/.cpp             — Wi-Fi STA/AP mode, auto-switching
Utf8Cp866.h/.cpp                 — UTF-8 → CP866 transcoding for Cyrillic
```

### Phrase Generation Data Flow
```
loop()
  └─ phraseManager.shouldAdvance()
       └─ phraseManager.nextText()
            ├─ openRouterService.generatePhrase()   ← when LLM is enabled
            │    └─ builds context from WeatherData + TimeService
            │    └─ POST /api/v1/chat/completions
            └─ nextLocalPhrase()                    ← fallback / LLM disabled
                 └─ phrase list from settings
```

---

## NVS Storage

All settings are stored in flash under the `vfdcfg` namespace. Custom defaults use the `vfddef` namespace.

| NVS key | Setting |
|---------|---------|
| `wifi_ssid` / `wifi_pass` | Wi-Fi credentials |
| `tz` | UTC offset |
| `loc` | City name |
| `wkey` | Weather API key |
| `oren` / `llmurl` / `orkey` / `ormodel` / `orprompt` | LLM settings (enabled, API URL, key, model, prompt) |
| `lcxloc` / `lcxtm` / `lcxwth` / `lcxwdsc` | LLM context flags: location / time / temp / weather desc |
| `lcxhmd` / `lcxwnd` / `lcxflt` / `lcxdow` / `lcxssn` | LLM context flags: humidity / wind / feels-like / day / season |
| `tmpfl` | Show feels-like temperature on display |
| `nighten` / `nightst` / `nightnd` | Night mode |
| `doffon` / `doffst` / `doffnd` | Display off schedule |
| `auto` / `rotsec` | Auto mode, rotation interval |
| `text` / `phrases` | Manual text, phrase dictionary |
