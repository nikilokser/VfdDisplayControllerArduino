#pragma once

#include <Arduino.h>
#include <Preferences.h>

struct AppSettings
{
  String wifiSsid;
  String wifiPassword;
  String timezone;
  String location;
  String weatherApiKey;
  String mainText;
  String phrases;
  bool autoMode = false;
  uint32_t rotateIntervalSec = 20;
  bool openRouterEnabled = false;
  String llmUrl; // базовый URL OpenAI-совместимого API, напр. https://ai.sverk.tech/v1
  String openRouterApiKey;
  String openRouterPrompt;
  String openRouterModel;
  // Ночной режим
  bool nightModeEnabled = false;
  uint8_t nightStartHour = 23; // час начала ночи
  uint8_t nightEndHour = 7;    // час окончания ночи
  // Выключение дисплея по расписанию
  bool displayOffEnabled = false;
  uint8_t displayOffStartHour = 1; // час выключения
  uint8_t displayOffEndHour = 6;   // час включения
  // Контекст для LLM
  bool llmCtxLocation = true;
  bool llmCtxTime = true;
  bool llmCtxWeather = true;
  bool llmCtxWeatherDesc = true; // описание погоды (облачно, ясно)
  bool llmCtxDayOfWeek = false;
  bool llmCtxSeason = false;    // сезон года
  bool llmCtxHumidity = false;  // влажность
  bool llmCtxWind = false;      // скорость ветра
  bool llmCtxFeelsLike = false; // ощущаемая температура
  // Дисплей
  bool showFeelsLike = false; // показывать ощущаемую t° вместо реальной
};

struct AppDefaults
{
  String timezone;
  String location;
  String mainText;
  String phrases;
  uint32_t rotateIntervalSec = 0;
  String openRouterModel;
  String openRouterPrompt;
};

class SettingsStore
{
public:
  bool begin();
  AppSettings load();
  bool save(const AppSettings &settings);
  bool reload(AppSettings &settings);
  AppDefaults loadDefaults();
  bool saveDefaults(const AppDefaults &d);
  bool clearDefaults();
  bool isReady() const { return ready_; }

private:
  bool ready_ = false;
  Preferences prefs_;
};
