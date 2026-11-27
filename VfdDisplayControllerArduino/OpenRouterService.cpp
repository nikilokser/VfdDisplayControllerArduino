#include "OpenRouterService.h"

#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>

#include "Config.h"

String OpenRouterService::trimPhrase(const String &value)
{
  String text = value;
  text.trim();
  text.replace("\r", " ");
  text.replace("\n", " ");
  text.replace("\t", " ");
  while (text.indexOf("  ") >= 0)
    text.replace("  ", " ");
  if (text.startsWith("\"") && text.endsWith("\"") && text.length() >= 2)
  {
    text = text.substring(1, text.length() - 1);
  }
  if (text.length() > AppConfig::MAX_PHRASE_LENGTH)
  {
    text = text.substring(0, AppConfig::MAX_PHRASE_LENGTH);
  }
  return text;
}

String OpenRouterService::jsonEscape(const String &value)
{
  String out;
  out.reserve(value.length() + 16);
  for (size_t i = 0; i < value.length(); ++i)
  {
    char c = value[i];
    switch (c)
    {
    case '"':
      out += "\\\"";
      break;
    case '\\':
      out += "\\\\";
      break;
    case '\n':
      out += "\\n";
      break;
    case '\r':
      out += "\\r";
      break;
    case '\t':
      out += "\\t";
      break;
    default:
      out += c;
      break;
    }
  }
  return out;
}

// Приводит настройку к полному URL чата:
// "ai.sverk.tech/v1" -> "https://ai.sverk.tech/v1/chat/completions"
String OpenRouterService::buildChatUrl(const String &rawUrl)
{
  String url = rawUrl;
  url.trim();
  if (url.isEmpty())
    url = AppConfig::DEFAULT_LLM_URL;
  if (!url.startsWith("http://") && !url.startsWith("https://"))
    url = String("https://") + url;
  while (url.endsWith("/"))
    url.remove(url.length() - 1);
  if (!url.endsWith("/chat/completions"))
    url += "/chat/completions";
  return url;
}

String OpenRouterService::httpPost(const String &url, const String &apiKey, const String &body, int &statusCode, String &errorText)
{
  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient http;

  http.setConnectTimeout(AppConfig::LLM_HTTP_TIMEOUT_MS);
  http.setTimeout(AppConfig::LLM_HTTP_TIMEOUT_MS);

  if (!http.begin(client, url))
  {
    errorText = "HTTP begin failed";
    statusCode = 0;
    if (AppConfig::SERIAL_LOG_ENABLED)
      Serial.println("[LLM] HTTP begin failed");
    return "";
  }

  http.addHeader("Content-Type", "application/json");
  http.addHeader("Authorization", String("Bearer ") + apiKey);

  statusCode = http.POST(body);
  String response = http.getString();
  http.end();

  if (statusCode <= 0)
  {
    errorText = http.errorToString(statusCode);
    if (AppConfig::SERIAL_LOG_ENABLED)
    {
      Serial.println("[LLM] POST failed: " + errorText);
    }
    return "";
  }

  return response;
}

LlmResult OpenRouterService::generatePhrase(const AppSettings &settings, const String &location,
                                            const String &timeText, const WeatherData &weather,
                                            const String &dayOfWeek, const String &season,
                                            const String &recentPhrases)
{
  LlmResult result;
  if (AppConfig::SERIAL_LOG_ENABLED)
    Serial.println("[LLM] generatePhrase called");
  if (!settings.openRouterEnabled)
  {
    result.error = "disabled";
    if (AppConfig::SERIAL_LOG_ENABLED)
      Serial.println("[LLM] disabled in settings");
    return result;
  }
  if (settings.openRouterApiKey.isEmpty())
  {
    result.error = "no api key";
    if (AppConfig::SERIAL_LOG_ENABLED)
      Serial.println("[LLM] missing API key");
    return result;
  }

  String model = settings.openRouterModel;
  model.trim();
  if (model.isEmpty())
  {
    model = AppConfig::DEFAULT_OPENROUTER_MODEL;
  }
  String prompt = settings.openRouterPrompt;
  if (prompt.isEmpty())
  {
    prompt = AppConfig::DEFAULT_LLM_PROMPT;
  }

  String contextParts;
  if (settings.llmCtxLocation && !location.isEmpty())
    contextParts += " место=" + location + ",";
  if (settings.llmCtxTime && !timeText.isEmpty())
    contextParts += " время=" + timeText + ",";
  if (settings.llmCtxWeather && weather.valid)
  {
    char tbuf[12];
    dtostrf(weather.temperatureC, 4, 1, tbuf);
    contextParts += " темп=" + String(tbuf) + "\u00b0C,";
  }
  if (settings.llmCtxWeatherDesc && weather.valid && !weather.description.isEmpty())
    contextParts += " погода=" + weather.description + ",";
  if (settings.llmCtxHumidity && weather.valid)
    contextParts += " влажность=" + String((int)weather.humidity) + "%,";
  if (settings.llmCtxWind && weather.valid)
    contextParts += " ветер=" + String(weather.windSpeed, 1) + "м/с,";
  if (settings.llmCtxFeelsLike && weather.valid)
  {
    char fbuf[12];
    dtostrf(weather.feelsLike, 4, 1, fbuf);
    contextParts += " ощущается=" + String(fbuf) + "\u00b0C,";
  }
  if (settings.llmCtxDayOfWeek && !dayOfWeek.isEmpty())
    contextParts += " день=" + dayOfWeek + ",";
  if (settings.llmCtxSeason && !season.isEmpty())
    contextParts += " сезон=" + season + ",";
  if (contextParts.endsWith(","))
    contextParts.remove(contextParts.length() - 1);

  String userMessage = prompt;
  if (!recentPhrases.isEmpty())
  {
    userMessage += "\nНе повторяй последние показанные фразы: " + recentPhrases + ".";
  }
  if (!contextParts.isEmpty())
  {
    userMessage += "\nКонтекст:" + contextParts + ".";
  }

  // reasoning_effort подбирается по имени модели: qwen умеет гасить thinking только
  // значением "none" (иначе сгорают сотни токенов и контент пустой), а glm достаточно
  // "low" — с "none" он начинает думать прямо в content.
  String reasoningEffort = "low";
  String modelLower = model;
  modelLower.toLowerCase();
  if (modelLower.indexOf("qwen") >= 0)
  {
    reasoningEffort = "none";
  }

  String body = String("{") +
                "\"model\":\"" + jsonEscape(model) + "\"," +
                "\"messages\":[" +
                "{\"role\":\"system\",\"content\":\"" + jsonEscape(AppConfig::LLM_SYSTEM_PROMPT) + "\"}," +
                "{\"role\":\"user\",\"content\":\"" + jsonEscape(userMessage) + "\"}" +
                "]," +
                "\"temperature\":0.9," +
                "\"max_tokens\":600," +
                "\"reasoning_effort\":\"" + reasoningEffort + "\"" +
                "}";

  if (AppConfig::SERIAL_LOG_ENABLED)
  {
    Serial.println("[LLM] model=" + model + " effort=" + reasoningEffort);
  }

  int statusCode = 0;
  String errorText;
  const String response = httpPost(buildChatUrl(settings.llmUrl), settings.openRouterApiKey, body, statusCode, errorText);
  if (response.isEmpty())
  {
    result.error = errorText.isEmpty() ? "empty response" : errorText;
    if (AppConfig::SERIAL_LOG_ENABLED)
      Serial.println("[LLM] request failed: " + result.error);
    return result;
  }

  if (AppConfig::SERIAL_LOG_ENABLED)
    Serial.println("[LLM] raw: " + response);
  DynamicJsonDocument doc(16384);
  DeserializationError err = deserializeJson(doc, response);
  if (err)
  {
    result.error = String("json: ") + err.c_str();
    if (AppConfig::SERIAL_LOG_ENABLED)
      Serial.println("[LLM] JSON parse failed: " + result.error);
    return result;
  }

  if (statusCode < 200 || statusCode >= 300 || doc.containsKey("error"))
  {
    result.error = doc["error"]["message"].as<String>();
    if (result.error.isEmpty() || result.error == "null")
    {
      result.error = String("http ") + statusCode + ": " + response;
    }
    else
    {
      // Клеим сырой ответ и код, чтобы увидеть больше деталей (metadata и т.д.)
      result.error += " (HTTP " + String(statusCode) + ")\nRaw: " + response;
    }
    if (AppConfig::SERIAL_LOG_ENABLED)
      Serial.println("[LLM] API error: " + result.error);
    return result;
  }

  if (!doc.containsKey("choices") || doc["choices"].size() == 0)
  {
    result.error = "No choices. Raw: " + response;
    return result;
  }

  String text;
  if (!doc["choices"][0]["message"]["content"].isNull())
  {
    text = doc["choices"][0]["message"]["content"].as<String>();
  }

  if (text.isEmpty() || text == "null")
  {
    result.error = "Content is null. Finish reason: " + doc["choices"][0]["finish_reason"].as<String>() + "\n\nRaw:\n" + response;
    return result;
  }

  // Ответ модели — JSON-массив строк. Модели иногда оборачивают его в markdown
  // или добавляют текст вокруг, поэтому вырезаем от первой '[' до последней ']'.
  const int arrStart = text.indexOf('[');
  const int arrEnd = text.lastIndexOf(']');
  if (arrStart >= 0 && arrEnd > arrStart)
  {
    const String arrText = text.substring(arrStart, arrEnd + 1);
    DynamicJsonDocument arrDoc(6144);
    const DeserializationError arrErr = deserializeJson(arrDoc, arrText);
    if (arrErr)
    {
      result.error = String("json array: ") + arrErr.c_str() + "\nRaw: " + response;
      if (AppConfig::SERIAL_LOG_ENABLED)
        Serial.println("[LLM] array parse failed: " + result.error);
      return result;
    }
    for (JsonVariant v : arrDoc.as<JsonArray>())
    {
      String phrase = v.as<String>();
      phrase = trimPhrase(phrase);
      if (!phrase.isEmpty())
        result.phrases.push_back(phrase);
      if (result.phrases.size() >= AppConfig::LLM_MAX_PHRASES_PER_BATCH)
        break;
    }
  }
  else
  {
    // Модель вернула одну фразу без массива — принимаем её как пачку из одной.
    const String single = trimPhrase(text);
    if (!single.isEmpty())
      result.phrases.push_back(single);
  }

  if (result.phrases.empty())
  {
    result.error = "no phrases in response. Raw: " + response;
    if (AppConfig::SERIAL_LOG_ENABLED)
      Serial.println("[LLM] empty phrase list");
    return result;
  }

  result.ok = true;
  result.rawResponse = response; // Сохраняем сырой ответ для вывода в веб-интерфейсе
  if (AppConfig::SERIAL_LOG_ENABLED)
    Serial.println("[LLM] phrases -> " + String(result.phrases.size()));
  return result;
}
