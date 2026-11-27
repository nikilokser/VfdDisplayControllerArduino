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
    constexpr unsigned long OPENROUTER_MIN_REFRESH_MS = 30UL * 1000UL; // кулдаун между запросами к LLM
    constexpr unsigned long LLM_HTTP_TIMEOUT_MS = 60000; // vLLM иногда задумывается под нагрузкой >30 c
    constexpr size_t DISPLAY_COLS = 20;
    constexpr size_t DISPLAY_ROWS = 2;
    constexpr size_t MAX_PHRASE_LENGTH = 160;

    // LLM: базовый URL OpenAI-совместимого API. Хранится в настройках (NVS llmurl),
    // это значение используется если поле пустое.
    constexpr char DEFAULT_LLM_URL[] = "https://ai.sverk.tech/v1";
    // GLM на reasoning_effort=low: ~2-3 c на пачку фраз. Qwen отключает thinking только
    // через "none" (см. OpenRouterService::generatePhrase).
    constexpr char DEFAULT_OPENROUTER_MODEL[] = "glm-5.3-flash-local-abl";
    constexpr char DEFAULT_LLM_PROMPT[] =
        "Сделай 6 разных фраз от меня для моей девушки: 2 обычных тёплых комплимента, "
        "2 флиртовые подкатки, 2 откровенно пошлые. Без штампов, разные по структуре и длине.";
    constexpr char LLM_SYSTEM_PROMPT[] =
        "Ты пишешь короткие записки для девушки от её парня; их показывает домашний "
        "вакуумно-люминесцентный дисплей. Пиши от лица парня («я» — это он), обращайся к ней на «ты». "
        "Тон задаёт запрос: тёплые фразы — нежные и живые, пошлые — грубые, развратные и прямые, "
        "можно с матом, без стеснения и эвфемизмов. Пиши только по-русски, без латиницы и англицизмов. "
        "Сам дисплей — просто табло, говорящий всегда он; изредка можно обыграть экран (сегменты, "
        "люминофор, яркость), но не от его лица. Верни только JSON-массив строк, без markdown и "
        "пояснений. Каждая фраза не длиннее 80 символов.";
    constexpr size_t LLM_MAX_PHRASES_PER_BATCH = 12;
    constexpr uint32_t LLM_RETRY_INTERVAL_SEC = 300; // повторная попытка запроса после сбоя

    constexpr char NVS_NAMESPACE[] = "vfdcfg";
    constexpr char DEFAULT_TIMEZONE[] = "+7";
    constexpr char DEFAULT_LOCATION[] = "Tomsk";
    constexpr char DEFAULT_TEXT[] = "Привет мир!";
    constexpr char DEFAULT_PHRASES[] =
        "Приятного дня\nУлыбнись миру\nТы молодец\nВсё получится\nКаждый день - новый шанс";
    constexpr uint32_t DEFAULT_ROTATE_INTERVAL_SEC = 3600; // фраза меняется раз в час
    constexpr char NTP_SERVER_1[] = "pool.ntp.org";
    constexpr char NTP_SERVER_2[] = "time.nist.gov";
} // namespace AppConfig
