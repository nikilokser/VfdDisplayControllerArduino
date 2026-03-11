#include "WeatherService.h"

#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>

#include "Config.h"

String WeatherService::urlEncode(const String &value)
{
  String encoded;
  char hex[4];
  for (size_t i = 0; i < value.length(); ++i)
  {
    const char c = value[i];
    if (isalnum(static_cast<unsigned char>(c)) || c == '-' || c == '_' || c == '.' || c == '~')
    {
      encoded += c;
    }
    else if (c == ' ')
    {
      encoded += "%20";
    }
    else
    {
      snprintf(hex, sizeof(hex), "%%%02X", static_cast<unsigned char>(c));
      encoded += hex;
    }
  }
  return encoded;
}

String WeatherService::httpGet(const char *url)
{
  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient http;
  http.setConnectTimeout(8000);
  http.setTimeout(12000);
  if (!http.begin(client, url))
  {
    if (AppConfig::SERIAL_LOG_ENABLED)
      Serial.println(String("[Weather] HTTP begin failed: ") + url);
    return "";
  }
  http.addHeader("Accept", "application/json");
  http.addHeader("Accept-Encoding", "identity");
  const int code = http.GET();
  String body;
  if (code > 0)
  {
    body = http.getString();
  }
  if (AppConfig::SERIAL_LOG_ENABLED && code != 200)
  {
    Serial.println(String("[Weather] HTTP code ") + String(code) + " for " + url);
  }
  http.end();
  return code == 200 ? body : "";
}

WeatherData WeatherService::update(const String &location, const String &apiKey)
{
  WeatherData data;

  if (apiKey.isEmpty())
  {
    data.error = "No API key";
    if (AppConfig::SERIAL_LOG_ENABLED)
      Serial.println("[Weather] No OpenWeatherMap API key");
    return data;
  }

  if (AppConfig::SERIAL_LOG_ENABLED)
    Serial.println("[Weather] update for location: " + location);

  // Шаг 1: геокодинг OWM — получаем точные координаты города
  String geoUrl = "https://api.openweathermap.org/geo/1.0/direct?q=" + urlEncode(location) + "&limit=1&appid=" + apiKey;
  const String geoBody = httpGet(geoUrl.c_str());

  float lat = 0.0f, lon = 0.0f;
  String resolvedName;

  if (!geoBody.isEmpty())
  {
    DynamicJsonDocument geoDoc(4096);
    DeserializationError geoErr = deserializeJson(geoDoc, geoBody);
    if (!geoErr && geoDoc.is<JsonArray>() && geoDoc.as<JsonArray>().size() > 0)
    {
      JsonObject place = geoDoc[0];
      lat = place["lat"] | 0.0f;
      lon = place["lon"] | 0.0f;
      resolvedName = place["local_names"]["ru"].as<String>();
      if (resolvedName.isEmpty() || resolvedName == "null")
        resolvedName = place["name"].as<String>();
      if (AppConfig::SERIAL_LOG_ENABLED)
        Serial.println("[Weather] Geocoded: " + resolvedName + " lat=" + String(lat, 4) + " lon=" + String(lon, 4));
    }
  }

  // Шаг 2: запрос погоды — по координатам если геокодинг сработал, иначе по названию
  String weatherUrl;
  if (lat != 0.0f || lon != 0.0f)
  {
    char latBuf[12], lonBuf[12];
    dtostrf(lat, 4, 4, latBuf);
    dtostrf(lon, 4, 4, lonBuf);
    weatherUrl = "https://api.openweathermap.org/data/2.5/weather?lat=" + String(latBuf) + "&lon=" + String(lonBuf) + "&units=metric&lang=ru&appid=" + apiKey;
  }
  else
  {
    if (AppConfig::SERIAL_LOG_ENABLED)
      Serial.println("[Weather] Geocoding failed, fallback to name search");
    weatherUrl = "https://api.openweathermap.org/data/2.5/weather?q=" + urlEncode(location) + "&units=metric&lang=ru&appid=" + apiKey;
  }

  const String body = httpGet(weatherUrl.c_str());
  if (body.isEmpty())
  {
    data.error = "Weather fetch failed";
    if (AppConfig::SERIAL_LOG_ENABLED)
      Serial.println("[Weather] fetch failed");
    return data;
  }

  DynamicJsonDocument doc(16384);
  DeserializationError err = deserializeJson(doc, body);
  if (err)
  {
    data.error = String("Weather parse: ") + err.c_str();
    if (AppConfig::SERIAL_LOG_ENABLED)
      Serial.println("[Weather] parse failed: " + data.error);
    return data;
  }

  int cod = doc["cod"] | 0;
  if (cod != 200)
  {
    data.error = doc["message"].as<String>();
    if (data.error.isEmpty())
      data.error = "OWM cod " + String(cod);
    return data;
  }

  JsonObject mainObj = doc["main"];
  if (mainObj.isNull())
  {
    data.error = "Weather main missing";
    if (AppConfig::SERIAL_LOG_ENABLED)
      Serial.println("[Weather] main block missing");
    return data;
  }

  data.temperatureC = mainObj["temp"] | 0.0f;
  data.resolvedLocation = resolvedName.isEmpty() ? doc["name"].as<String>() : resolvedName;
  data.description = doc["weather"][0]["description"].as<String>();
  data.humidity = mainObj["humidity"] | 0.0f;
  data.feelsLike = mainObj["feels_like"] | 0.0f;
  JsonObject windObj = doc["wind"];
  if (!windObj.isNull())
    data.windSpeed = windObj["speed"] | 0.0f;

  data.valid = true;
  if (AppConfig::SERIAL_LOG_ENABLED)
  {
    Serial.println("[Weather] OWM temperature=" + String(data.temperatureC, 1) + " C resolved=" + data.resolvedLocation);
  }
  return data;
}
