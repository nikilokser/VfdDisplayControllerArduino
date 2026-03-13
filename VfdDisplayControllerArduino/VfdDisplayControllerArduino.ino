#include <Arduino.h>
#include <HardwareSerial.h>
#include <WebServer.h>

#include "Config.h"
#include "DisplayManager.h"
#include "OpenRouterService.h"
#include "PhraseManager.h"
#include "SettingsStore.h"
#include "TimeService.h"
#include "WeatherService.h"
#include "WebUi.h"
#include "WifiManagerEx.h"

HardwareSerial vfdSerial(1);
WebServer server(AppConfig::HTTP_PORT);
SettingsStore settingsStore;
DisplayManager display;
WifiManagerEx wifiManager;
TimeService timeService;
WeatherService weatherService;
OpenRouterService openRouterService;
PhraseManager phraseManager;

AppSettings settings;
WeatherData weatherCache;
String statusMessage;
bool shouldReconnectWifi = false;
bool shouldRefreshWeather = false;
bool shouldReloadPhrases = false;
bool shouldForcePhrase = false;
bool nightModeActive = false;   // текущее состояние ночного режима
bool displayOffActive = false;  // дисплей полностью выключен
uint32_t statWeatherOk  = 0;    // успешных обновлений погоды
uint32_t statWeatherErr = 0;    // ошибок погоды
unsigned long lastWeatherUpdateMs = 0;
unsigned long lastClockUpdateMs = 0;
unsigned long wifiStableSinceMs = 0;

String formatBottomLeft() {
  if (!weatherCache.valid) return "--.-C";
  const float temp = settings.showFeelsLike ? weatherCache.feelsLike : weatherCache.temperatureC;
  return String(temp, 1) + "C";
}

void updateBottomRow() {
  const String left = formatBottomLeft();
  const String right = timeService.getTimeString();
  display.setBottomInfo(left, right);
}

void applyDisplayText(const String& text) {
  const String value = text.isEmpty() ? String(AppConfig::DEFAULT_TEXT) : text;
  display.setMainText(value);
}

// Возвращает true, если текущий час входит в ночной диапазон [nightStartHour, nightEndHour)
bool isNightNow() {
  if (!settings.nightModeEnabled) return false;
  const int hour = timeService.getHour();
  if (hour < 0) return false;  // время не синхронизировано — не димим
  const int s = settings.nightStartHour;
  const int e = settings.nightEndHour;
  if (s < e) {
    return hour >= s && hour < e;  // нет перехода через полуночь
  } else {
    return hour >= s || hour < e;  // переходит через полуночь (23:00 → 07:00)
  }
}

// Возвращает true, если дисплей должен быть выключен (пустой экран)
bool isDisplayOffNow() {
  if (!settings.displayOffEnabled) return false;
  const int hour = timeService.getHour();
  if (hour < 0) return false;
  const int s = settings.displayOffStartHour;
  const int e = settings.displayOffEndHour;
  if (s < e) {
    return hour >= s && hour < e;
  } else {
    return hour >= s || hour < e;
  }
}

void refreshWeatherIfNeeded(bool force = false) {
  if (!wifiManager.isConnected()) {
    weatherCache.valid = false;
    weatherCache.error = "No WiFi";
    updateBottomRow();
    return;
  }

  const unsigned long now = millis();
  if (!force && now - lastWeatherUpdateMs < AppConfig::WEATHER_UPDATE_INTERVAL_MS) {
    return;
  }

  lastWeatherUpdateMs = now;
  weatherCache = weatherService.update(settings.location, settings.weatherApiKey);
  if (weatherCache.valid) {
    ++statWeatherOk;
    // Не переписываем город и часовой пояс автоматически из ответа погоды.
    // Пользователь сам выбирает часовой пояс в форме, а город хранится ровно таким,
    // как был введён и сохранён.
    if (statusMessage == "Погода недоступна") {
      statusMessage = "";
      display.setStatusMessage("");
    }
  } else {
    ++statWeatherErr;
    statusMessage = "Погода недоступна";
    display.setStatusMessage(statusMessage);
  }
  updateBottomRow();
}

void refreshPhraseNow(bool forced = false) {
  String info;
  const String dayOfWeek = timeService.getDayOfWeekString();
  const String season    = timeService.getSeasonString();
  const String next = phraseManager.nextText(settings, openRouterService, settings.location,
                                             timeService.getTimeString(), weatherCache, dayOfWeek, season, info, forced);
  applyDisplayText(next);
  if (!info.isEmpty()) {
    statusMessage = info;
    display.setStatusMessage(info);
  }
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println();
  Serial.println("[BOOT] ESP32 VFD starting");

  vfdSerial.begin(AppConfig::VFD_BAUD, SERIAL_8N1, -1, AppConfig::VFD_TX_PIN);
  display.begin(vfdSerial);
  display.setMainText("Booting...");
  display.setBottomInfo("--.-C", "--:--");

  const bool nvsOk = settingsStore.begin();
  settings = settingsStore.load();
  Serial.println(String("[BOOT] NVS ready=") + (nvsOk ? "true" : "false"));

  phraseManager.begin(settings);
  applyDisplayText(phraseManager.currentText());

  wifiManager.begin(settings);

  static WebUi webUi(server, settingsStore, settings, display, wifiManager, timeService,
                     weatherCache, phraseManager, statusMessage, shouldReconnectWifi,
                     shouldRefreshWeather, shouldReloadPhrases, shouldForcePhrase,
                     statWeatherOk, statWeatherErr);
  webUi.begin();

  updateBottomRow();
  Serial.println("[BOOT] " + wifiManager.connectionSummary());
  if (wifiManager.isApMode()) {
    statusMessage = "AP MODE " + wifiManager.apIpString();
    display.setStatusMessage(statusMessage);
  }
}

void loop() {
  server.handleClient();
  display.loop();
  wifiManager.loop();

  const unsigned long now = millis();
  if (now - lastClockUpdateMs >= AppConfig::CLOCK_REFRESH_INTERVAL_MS) {
    lastClockUpdateMs = now;
    updateBottomRow();
    // Проверяем смену ночного режима каждую секунду
    const bool nowNight = isNightNow();
    if (nowNight != nightModeActive) {
      nightModeActive = nowNight;
      display.setNightMode(nightModeActive);
      if (AppConfig::SERIAL_LOG_ENABLED)
        Serial.println(String("[Night] ") + (nightModeActive ? "ON" : "OFF"));
    }
    // Проверяем выключение дисплея по расписанию
    const bool nowOff = isDisplayOffNow();
    if (nowOff != displayOffActive) {
      displayOffActive = nowOff;
      display.setBlank(displayOffActive);
      if (AppConfig::SERIAL_LOG_ENABLED)
        Serial.println(String("[DisplayOff] ") + (displayOffActive ? "ON" : "OFF"));
    }
  }

  if (wifiManager.justConnected()) {
    wifiStableSinceMs = millis();
    timeService.begin(settings.timezone);
    statusMessage = "WiFi OK " + wifiManager.ipString();
    display.setStatusMessage(statusMessage);
    shouldRefreshWeather = false;
    Serial.println("[NET] connected: " + wifiManager.connectionSummary());
  }

  if (wifiManager.justDisconnected()) {
    wifiStableSinceMs = 0;
    weatherCache.valid = false;
    if (wifiManager.isReconnecting()) {
      statusMessage = "Переподключение...";
    } else {
      statusMessage = "AP MODE " + wifiManager.apIpString();
    }
    display.setStatusMessage(statusMessage);
    updateBottomRow();
    Serial.println("[NET] connection lost");
  }

  if (wifiManager.justFalledToAp()) {
    statusMessage = "AP MODE " + wifiManager.apIpString();
    display.setStatusMessage(statusMessage);
    Serial.println("[NET] all reconnect attempts failed, AP only");
  }

  if (shouldReconnectWifi) {
    shouldReconnectWifi = false;
    wifiManager.reconnect();
    statusMessage = "Переподключение...";
    display.setStatusMessage(statusMessage);
  }

  if (shouldRefreshWeather) {
    shouldRefreshWeather = false;
    refreshWeatherIfNeeded(true);
  }

  if (wifiManager.isConnected() && wifiStableSinceMs != 0 && millis() - wifiStableSinceMs >= 5000 &&
      (lastWeatherUpdateMs == 0 || millis() - lastWeatherUpdateMs >= AppConfig::WEATHER_UPDATE_INTERVAL_MS)) {
    refreshWeatherIfNeeded(lastWeatherUpdateMs == 0);
  }

  if (shouldReloadPhrases) {
    shouldReloadPhrases = false;
    phraseManager.applySettings(settings);
    applyDisplayText(phraseManager.currentText());
  }

  if (shouldForcePhrase) {
    shouldForcePhrase = false;
    refreshPhraseNow(true);  // forced=true: обходит autoMode и кулдаун
  }

  if (phraseManager.shouldAdvance(settings)) {
    if (!nightModeActive && !displayOffActive) {
      refreshPhraseNow();
    }
  }
}
