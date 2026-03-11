#pragma once

#include <Arduino.h>

#include "SettingsStore.h"
#include "WeatherService.h"

struct LlmResult
{
  bool ok = false;
  String phrase;
  String error;
  String rawResponse;
};

class OpenRouterService
{
public:
  LlmResult generatePhrase(const AppSettings &settings, const String &location, const String &timeText,
                           const WeatherData &weather, const String &dayOfWeek = "", const String &season = "");

private:
  static String trimPhrase(const String &value);
  static String jsonEscape(const String &value);
  String httpPost(const String &apiKey, const String &body, int &statusCode, String &errorText);
};
