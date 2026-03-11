#pragma once

#include <Arduino.h>

struct WeatherData
{
  bool valid = false;
  float temperatureC = 0.0f;
  String description;
  String error;
  String resolvedLocation;
  String timezone;
  float latitude = 0.0f;
  float longitude = 0.0f;
  float humidity = 0.0f;  // влажность, %
  float windSpeed = 0.0f; // скорость ветра, м/с
  float feelsLike = 0.0f; // ощущаемая температура, °C
};

class WeatherService
{
public:
  WeatherData update(const String &location, const String &apiKey);

private:
  String httpGet(const char *url);
  static String urlEncode(const String &value);
};
