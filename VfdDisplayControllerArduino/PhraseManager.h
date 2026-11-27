#pragma once

#include <Arduino.h>
#include <vector>

#include "OpenRouterService.h"
#include "SettingsStore.h"

class PhraseManager
{
public:
  void begin(const AppSettings &settings);
  void applySettings(const AppSettings &settings);
  String currentText() const;
  String currentSource() const;
  bool shouldAdvance(const AppSettings &settings) const;
  String nextText(const AppSettings &settings, OpenRouterService &llm, const String &location,
                  const String &timeText, const WeatherData &weather, const String &dayOfWeek,
                  const String &season, String &infoMessage, bool forced = false);
  uint32_t llmOkCount() const { return llmOkCount_; }
  uint32_t llmErrCount() const { return llmErrCount_; }

private:
  void rebuildFromSettings(const AppSettings &settings);
  String nextLocalPhrase();
  bool readyForLlmRequest() const;
  void pushRecent(const String &text);
  String recentJoined() const;

  std::vector<String> phrases_;
  std::vector<String> llmQueue_; // оставшиеся фразы из последней пачки LLM
  std::vector<String> recent_;   // последние показанные фразы (анти-повтор для LLM)
  size_t index_ = 0;
  String currentText_;
  String currentSource_ = "manual";
  unsigned long lastSwitchMs_ = 0;
  unsigned long lastLlmAttemptMs_ = 0;
  bool lastLlmFailed_ = false;
  uint32_t llmOkCount_ = 0;
  uint32_t llmErrCount_ = 0;
};
