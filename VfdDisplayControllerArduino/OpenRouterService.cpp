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

String OpenRouterService::httpPost(const String &apiKey, const String &body, int &statusCode, String &errorText)
{
  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient http;

  http.setConnectTimeout(AppConfig::OPENROUTER_HTTP_TIMEOUT_MS);
  http.setTimeout(AppConfig::OPENROUTER_HTTP_TIMEOUT_MS);

  String url = String("https://") + AppConfig::OPENROUTER_HOST + "/api/v1/chat/completions";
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
  http.addHeader("HTTP-Referer", "https://esp32.local");
  http.addHeader("X-OpenRouter-Title", "ESP32 VFD");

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
                                            const String &dayOfWeek, const String &season)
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
    prompt = "Придумай одну короткую фразу для VFD дисплея на русском языке. Не длиннее 80 символов. Без кавычек, без пояснений, только итоговая фраза.";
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
  if (!contextParts.isEmpty())
  {
    userMessage += "\nКонтекст:" + contextParts + ".";
  }

  String body = String("{") +
                "\"model\":\"" + jsonEscape(model) + "\"," +
                "\"messages\":[" +
                "{\"role\":\"system\",\"content\":[{\"type\":\"text\",\"text\":\"Ты генерируешь короткие фразы для вакуумно-люминесцентного дисплея. Верни только одну фразу на русском языке без кавычек и без объяснений.\"}]}," +
                "{\"role\":\"user\",\"content\":[{\"type\":\"text\",\"text\":\"" + jsonEscape(userMessage) + "\"}]}" +
                "]," +
                "\"temperature\":0.9," +
                "\"max_tokens\":120," +
                "\"reasoning\":{\"max_tokens\":2000}" +
                "}";

  if (AppConfig::SERIAL_LOG_ENABLED)
  {
    Serial.println("[LLM] model=" + model);
  }

  int statusCode = 0;
  String errorText;
  const String response = httpPost(settings.openRouterApiKey, body, statusCode, errorText);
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
    // Некоторые модели (особенно reasoning/thinking) могут возвращать content: null,
    // но при этом текст лежит внутри reasoning.
    if (doc["choices"][0]["message"].containsKey("reasoning"))
    {
      text = doc["choices"][0]["message"]["reasoning"].as<String>();
    }
  }

  if (text.isEmpty() || text == "null")
  {
    result.error = "Content is null. Finish reason: " + doc["choices"][0]["finish_reason"].as<String>() + "\n\nRaw:\n" + response;
    return result;
  }

  text = trimPhrase(text);
  if (text.isEmpty())
  {
    result.error = "empty phrase";
    if (AppConfig::SERIAL_LOG_ENABLED)
      Serial.println("[LLM] empty phrase in response");
    return result;
  }

  result.ok = true;
  result.phrase = text;
  result.rawResponse = response; // Сохраняем сырой ответ для вывода в веб-интерфейсе
  if (AppConfig::SERIAL_LOG_ENABLED)
    Serial.println("[LLM] phrase -> " + result.phrase);
  return result;
}
