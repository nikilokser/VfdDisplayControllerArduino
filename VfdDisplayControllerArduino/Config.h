#pragma once

#include <Arduino.h>

namespace AppConfig
{
    constexpr uint8_t VFD_TX_PIN = 4;
    constexpr uint32_t VFD_BAUD = 9600;

    constexpr char AP_SSID[] = "VFD-Control";
    constexpr char AP_PASSWORD[] = "12345678";

    constexpr uint16_t HTTP_PORT = 80;
    constexpr bool SERIAL_LOG_ENABLED = true;
    constexpr bool SERIAL_RENDER_PREVIEW = false;

    constexpr unsigned long WIFI_CONNECT_TIMEOUT_MS = 8000;
    constexpr int WIFI_MAX_RECONNECT_ATTEMPTS = 3;           // попыток переподключения перед падением в AP
    constexpr unsigned long WIFI_AP_RETRY_INTERVAL_MS = 60000UL; // периодическая попытка STA из AP режима
    constexpr unsigned long WEATHER_UPDATE_INTERVAL_MS = 10UL * 60UL * 1000UL;
    constexpr unsigned long CLOCK_REFRESH_INTERVAL_MS = 1000;
    constexpr unsigned long DISPLAY_SCROLL_INTERVAL_MS = 300;
    constexpr unsigned long STATUS_MESSAGE_TTL_MS = 5000;
    constexpr unsigned long OPENROUTER_MIN_REFRESH_MS = 30UL * 1000UL;
    constexpr unsigned long OPENROUTER_HTTP_TIMEOUT_MS = 15000;
    constexpr size_t DISPLAY_COLS = 20;
    constexpr size_t DISPLAY_ROWS = 2;
    constexpr size_t MAX_PHRASE_LENGTH = 160;

    constexpr char NVS_NAMESPACE[] = "vfdcfg";
    constexpr char DEFAULT_TIMEZONE[] = "+7";
    constexpr char DEFAULT_LOCATION[] = "Tomsk";
    constexpr char DEFAULT_TEXT[] = "Привет мир!";
    constexpr char DEFAULT_PHRASES[] =
        "Приятного дня\nУлыбнись миру\nТы молодец\nВсё получится\nКаждый день - новый шанс";
    constexpr uint32_t DEFAULT_ROTATE_INTERVAL_SEC = 20;
    // Модель по умолчанию. Используем конкретную бесплатную модель без reasoning (вместо openrouter/free, которая может выдать reasoning)
    constexpr char DEFAULT_OPENROUTER_MODEL[] = "meta-llama/llama-3.2-3b-instruct:free";
    constexpr char WEATHER_HOST[] = "api.open-meteo.com";
    constexpr char GEOCODE_HOST[] = "geocoding-api.open-meteo.com";
    constexpr char OPENROUTER_HOST[] = "openrouter.ai";
    constexpr char NTP_SERVER_1[] = "pool.ntp.org";
    constexpr char NTP_SERVER_2[] = "time.nist.gov";
} // namespace AppConfig
