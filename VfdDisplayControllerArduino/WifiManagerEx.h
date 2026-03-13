#pragma once

#include <Arduino.h>
#include <WiFi.h>

#include "SettingsStore.h"

class WifiManagerEx {
 public:
  void begin(const AppSettings& settings);
  void reconfigure(const AppSettings& settings);
  void loop();

  bool isConnected() const;
  bool isApMode() const;
  bool isReconnecting() const;  // труе пока пытаемся переподключиться после потери связи
  bool justConnected();
  bool justDisconnected();
  bool justFalledToAp();        // труе когда все попытки исчерпаны и упали в AP
  void reconnect();             // принудительное переподключение (WebUI)
  String ipString() const;
  String apIpString() const;
  String connectionSummary() const;

 private:
  enum class Mode { None, StaConnecting, StaConnected, ApOnly };

  void applySettings(const AppSettings& settings);
  void startSta();
  void startAp(const char* reason);
  void logState(const String& msg);

  AppSettings settings_;
  Mode mode_ = Mode::None;
  wl_status_t lastWifiStatus_ = WL_IDLE_STATUS;
  unsigned long connectStartMs_ = 0;
  bool justConnected_ = false;
  bool justDisconnected_ = false;
  bool justFalledToAp_ = false;
  bool reconnecting_ = false;          // текущая попытка — восстановление после потери
  int reconnectAttempts_ = 0;          // счётчик попыток в текущей серии
  unsigned long lastReconnectMs_ = 0;  // время перехода в AP (для таймера периодической попытки)
  String lastLog_;
};
