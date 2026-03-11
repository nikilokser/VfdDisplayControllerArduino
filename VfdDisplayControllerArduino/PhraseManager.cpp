#include "PhraseManager.h"

#include "Config.h"

void PhraseManager::begin(const AppSettings &settings)
{
  if (AppConfig::SERIAL_LOG_ENABLED)
    Serial.println("[Phrases] begin");
  rebuildFromSettings(settings);
  if (settings.autoMode)
  {
    currentText_ = nextLocalPhrase();
    currentSource_ = "dictionary";
  }
  else
  {
    currentText_ = settings.mainText;
    currentSource_ = "manual";
  }
  lastSwitchMs_ = millis();
}

void PhraseManager::applySettings(const AppSettings &settings)
{
  if (AppConfig::SERIAL_LOG_ENABLED)
    Serial.println("[Phrases] applySettings");
  rebuildFromSettings(settings);
  if (settings.autoMode)
  {
    currentText_ = nextLocalPhrase();
    currentSource_ = "dictionary";
  }
  else
  {
    currentText_ = settings.mainText;
    currentSource_ = "manual";
  }
  lastSwitchMs_ = millis();
}

String PhraseManager::currentText() const
{
  return currentText_;
}

String PhraseManager::currentSource() const
{
  return currentSource_;
}

bool PhraseManager::shouldAdvance(const AppSettings &settings) const
{
  if (!settings.autoMode)
    return false;
  const unsigned long intervalMs = (settings.rotateIntervalSec == 0 ? AppConfig::DEFAULT_ROTATE_INTERVAL_SEC
                                                                    : settings.rotateIntervalSec) *
                                   1000UL;
  return millis() - lastSwitchMs_ >= intervalMs;
}

void PhraseManager::rebuildFromSettings(const AppSettings &settings)
{
  phrases_.clear();
  String source = settings.phrases;
  source.replace("\r\n", "\n");
  source.replace('\r', '\n');

  int start = 0;
  while (start <= source.length())
  {
    int end = source.indexOf('\n', start);
    if (end < 0)
      end = source.length();
    String line = source.substring(start, end);
    line.trim();
    if (!line.isEmpty())
      phrases_.push_back(line);
    start = end + 1;
  }

  if (phrases_.empty())
  {
    phrases_.push_back(AppConfig::DEFAULT_TEXT);
  }
  if (AppConfig::SERIAL_LOG_ENABLED)
  {
    Serial.println("[Phrases] dictionary size=" + String(static_cast<unsigned int>(phrases_.size())));
  }
  if (index_ >= phrases_.size())
    index_ = 0;
}

String PhraseManager::nextLocalPhrase()
{
  if (phrases_.empty())
    return AppConfig::DEFAULT_TEXT;
  const String value = phrases_[index_];
  if (AppConfig::SERIAL_LOG_ENABLED)
    Serial.println("[Phrases] local -> " + value);
  index_ = (index_ + 1) % phrases_.size();
  return value;
}

bool PhraseManager::readyForLlmRequest() const
{
  return millis() - lastLlmAttemptMs_ >= AppConfig::OPENROUTER_MIN_REFRESH_MS;
}

String PhraseManager::nextText(const AppSettings &settings, OpenRouterService &llm, const String &location,
                               const String &timeText, const WeatherData &weather, const String &dayOfWeek,
                               const String &season, String &infoMessage, bool forced)
{
  lastSwitchMs_ = millis();

  // В режиме ручного управления без принудительной генерации — просто возвращаем mainText
  if (!forced && !settings.autoMode)
  {
    currentText_ = settings.mainText;
    currentSource_ = "manual";
    infoMessage = "";
    return currentText_;
  }

  // При принудительном вызове (кнопка) пропускаем кулдаун; иначе проверяем его
  if (settings.openRouterEnabled && (forced || readyForLlmRequest()))
  {
    lastLlmAttemptMs_ = millis();
    const LlmResult llmResult = llm.generatePhrase(settings, location, timeText, weather, dayOfWeek, season);
    if (llmResult.ok)
    {
      currentText_ = llmResult.phrase;
      currentSource_ = "llm";
      infoMessage = "";
      ++llmOkCount_;
      if (AppConfig::SERIAL_LOG_ENABLED)
        Serial.println("[Phrases] source=llm");
      return currentText_;
    }
    ++llmErrCount_;
    infoMessage = "LLM fallback";
    if (AppConfig::SERIAL_LOG_ENABLED)
      Serial.println("[Phrases] llm failed, fallback to dictionary");
  }
  else
  {
    infoMessage = "";
  }

  currentText_ = nextLocalPhrase();
  currentSource_ = "dictionary";
  if (AppConfig::SERIAL_LOG_ENABLED)
    Serial.println("[Phrases] source=dictionary");
  return currentText_;
}
