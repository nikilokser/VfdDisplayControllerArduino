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
  bool justConnected();
  bool justDisconnected();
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
  String lastLog_;
};
