#pragma once

#include <Arduino.h>

#include <vector>

#include "SettingsStore.h"
#include "WeatherService.h"

struct LlmResult
{
  bool ok = false;
  std::vector<String> phrases; // пачка фраз из одного запроса
  String error;
  String rawResponse;
};

class OpenRouterService
{
public:
  LlmResult generatePhrase(const AppSettings &settings, const String &location, const String &timeText,
                           const WeatherData &weather, const String &dayOfWeek = "", const String &season = "",
                           const String &recentPhrases = "");

private:
  static String trimPhrase(const String &value);
  static String jsonEscape(const String &value);
  static String buildChatUrl(const String &rawUrl);
  String httpPost(const String &url, const String &apiKey, const String &body, int &statusCode, String &errorText);
};
