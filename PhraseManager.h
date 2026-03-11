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

  std::vector<String> phrases_;
  size_t index_ = 0;
  String currentText_;
  String currentSource_ = "manual";
  unsigned long lastSwitchMs_ = 0;
  unsigned long lastLlmAttemptMs_ = 0;
  uint32_t llmOkCount_ = 0;
  uint32_t llmErrCount_ = 0;
};
