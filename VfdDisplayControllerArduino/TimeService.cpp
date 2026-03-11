#include "TimeService.h"

#include <time.h>

#include "Config.h"

long TimeService::parseOffsetSeconds(const String &utcOffset)
{
  String s = utcOffset;
  s.trim();
  if (s.isEmpty())
    return 0;

  int sign = 1;
  if (s[0] == '+')
  {
    s.remove(0, 1);
  }
  else if (s[0] == '-')
  {
    sign = -1;
    s.remove(0, 1);
  }

  int hours = 0;
  int minutes = 0;
  const int colon = s.indexOf(':');
  if (colon >= 0)
  {
    hours = s.substring(0, colon).toInt();
    minutes = s.substring(colon + 1).toInt();
  }
  else
  {
    hours = s.toInt();
  }

  if (hours > 14)
    hours = 14;
  if (minutes < 0)
    minutes = 0;
  if (minutes > 59)
    minutes = 59;

  return sign * (hours * 3600L + minutes * 60L);
}

void TimeService::begin(const String &utcOffset)
{
  timezone_ = utcOffset;
  offsetSeconds_ = parseOffsetSeconds(utcOffset);
  configTime(0, 0, AppConfig::NTP_SERVER_1, AppConfig::NTP_SERVER_2);
}

String TimeService::getTimeString() const
{
  time_t now = time(nullptr);
  if (now < 100000)
  {
    return "--:--";
  }
  now += offsetSeconds_;
  struct tm timeInfo;
  gmtime_r(&now, &timeInfo);
  char buffer[6];
  strftime(buffer, sizeof(buffer), "%H:%M", &timeInfo);
  return String(buffer);
}

int TimeService::getHour() const
{
  time_t now = time(nullptr);
  if (now < 100000)
    return -1;
  now += offsetSeconds_;
  struct tm timeInfo;
  gmtime_r(&now, &timeInfo);
  return timeInfo.tm_hour;
}

String TimeService::getDayOfWeekString() const
{
  time_t now = time(nullptr);
  if (now < 100000)
    return "";
  now += offsetSeconds_;
  struct tm timeInfo;
  gmtime_r(&now, &timeInfo);
  const char *days[] = {"Воскресенье", "Понедельник", "Вторник",
                        "Среда", "Четверг", "Пятница", "Суббота"};
  return String(days[timeInfo.tm_wday]);
}

String TimeService::getSeasonString() const
{
  time_t now = time(nullptr);
  if (now < 100000)
    return "";
  now += offsetSeconds_;
  struct tm timeInfo;
  gmtime_r(&now, &timeInfo);
  const int month = timeInfo.tm_mon + 1; // 1-12
  if (month == 12 || month <= 2)
    return "зима";
  if (month <= 5)
    return "весна";
  if (month <= 8)
    return "лето";
  return "осень";
}

bool TimeService::isSynced() const
{
  return time(nullptr) > 100000;
}
