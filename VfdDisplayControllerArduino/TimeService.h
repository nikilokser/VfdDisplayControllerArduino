#pragma once

#include <Arduino.h>

class TimeService
{
public:
  void begin(const String &utcOffset);
  String getTimeString() const;
  int getHour() const;               // -1 если время не синхронизировано
  String getDayOfWeekString() const; // "" если время не синхронизировано
  String getSeasonString() const;    // "" если время не синхронизировано
  bool isSynced() const;

private:
  static long parseOffsetSeconds(const String &utcOffset);

  String timezone_;
  long offsetSeconds_ = 0;
};
