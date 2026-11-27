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
  uint32_t intervalSec = (settings.rotateIntervalSec == 0 ? AppConfig::DEFAULT_ROTATE_INTERVAL_SEC
                                                          : settings.rotateIntervalSec);
  // После сбоя LLM не ждём полного интервала ротации: повторяем запрос
  // через LLM_RETRY_INTERVAL_SEC (но не чаще, чем раз в ротацию).
  if (lastLlmFailed_ && llmQueue_.empty() && settings.openRouterEnabled &&
      AppConfig::LLM_RETRY_INTERVAL_SEC < intervalSec)
  {
    intervalSec = AppConfig::LLM_RETRY_INTERVAL_SEC;
  }
  return millis() - lastSwitchMs_ >= (unsigned long)intervalSec * 1000UL;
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

// Запоминаем показанные фразы (любого источника), чтобы LLM их не повторяла.
void PhraseManager::pushRecent(const String &text)
{
  if (text.isEmpty())
    return;
  recent_.push_back(text);
  while (recent_.size() > 3)
    recent_.erase(recent_.begin());
}

String PhraseManager::recentJoined() const
{
  String out;
  for (size_t i = 0; i < recent_.size(); ++i)
  {
    if (i > 0)
      out += ", ";
    out += "«" + recent_[i] + "»";
  }
  return out;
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

  // Ротация по очереди из пачки: новый запрос не нужен, пока пачка не кончилась
  if (settings.openRouterEnabled && !forced && !llmQueue_.empty())
  {
    currentText_ = llmQueue_.front();
    llmQueue_.erase(llmQueue_.begin());
    currentSource_ = "llm";
    infoMessage = "";
    pushRecent(currentText_);
    if (AppConfig::SERIAL_LOG_ENABLED)
      Serial.println("[Phrases] source=llm queue=" + String(llmQueue_.size()));
    return currentText_;
  }

  // Нужна новая пачка: принудительно (кнопка) либо очередь пуста и кулдаун прошёл
  if (settings.openRouterEnabled && (forced || readyForLlmRequest()))
  {
    lastLlmAttemptMs_ = millis();
    const LlmResult llmResult = llm.generatePhrase(settings, location, timeText, weather, dayOfWeek, season,
                                                   recentJoined());
    if (llmResult.ok && !llmResult.phrases.empty())
    {
      currentText_ = llmResult.phrases.front();
      llmQueue_.assign(llmResult.phrases.begin() + 1, llmResult.phrases.end());
      if (llmQueue_.size() > AppConfig::LLM_MAX_PHRASES_PER_BATCH)
        llmQueue_.resize(AppConfig::LLM_MAX_PHRASES_PER_BATCH);
      currentSource_ = "llm";
      infoMessage = "";
      ++llmOkCount_;
      lastLlmFailed_ = false;
      pushRecent(currentText_);
      if (AppConfig::SERIAL_LOG_ENABLED)
      {
        Serial.println("[Phrases] source=llm batch=" + String(llmResult.phrases.size()) +
                       " queue=" + String(llmQueue_.size()));
      }
      return currentText_;
    }
    ++llmErrCount_;
    lastLlmFailed_ = true;
    llmQueue_.clear();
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
  pushRecent(currentText_);
  if (AppConfig::SERIAL_LOG_ENABLED)
    Serial.println("[Phrases] source=dictionary");
  return currentText_;
}
