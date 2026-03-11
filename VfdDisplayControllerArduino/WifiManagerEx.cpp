#include "WifiManagerEx.h"

#include "Config.h"

void WifiManagerEx::applySettings(const AppSettings& settings) {
  settings_ = settings;
}

void WifiManagerEx::logState(const String& msg) {
  if (!AppConfig::SERIAL_LOG_ENABLED) return;
  if (msg == lastLog_) return;
  lastLog_ = msg;
  Serial.println(msg);
}

void WifiManagerEx::startAp(const char* reason) {
  WiFi.disconnect(true, true);
  delay(100);
  WiFi.mode(WIFI_AP);
  delay(100);
  WiFi.softAP(AppConfig::AP_SSID, AppConfig::AP_PASSWORD);
  mode_ = Mode::ApOnly;
  lastWifiStatus_ = WL_IDLE_STATUS;
  logState(String("[WiFi] AP mode: ") + reason + " IP=" + WiFi.softAPIP().toString());
}

void WifiManagerEx::startSta() {
  if (settings_.wifiSsid.isEmpty()) {
    startAp("no-ssid");
    return;
  }
  WiFi.disconnect(true, true);
  delay(100);
  WiFi.mode(WIFI_STA);
  delay(100);
  WiFi.begin(settings_.wifiSsid.c_str(), settings_.wifiPassword.c_str());
  mode_ = Mode::StaConnecting;
  connectStartMs_ = millis();
  lastWifiStatus_ = WiFi.status();
  logState("[WiFi] STA connect start: " + settings_.wifiSsid);
}

void WifiManagerEx::begin(const AppSettings& settings) {
  applySettings(settings);
  WiFi.persistent(false);
  WiFi.setSleep(false);
  WiFi.setAutoReconnect(false);
  justConnected_ = false;
  justDisconnected_ = false;
  lastLog_ = "";
  startSta();
}

void WifiManagerEx::reconfigure(const AppSettings& settings) {
  applySettings(settings);
  logState("[WiFi] settings updated; waiting for manual reboot");
}

void WifiManagerEx::loop() {
  justConnected_ = false;
  justDisconnected_ = false;

  if (mode_ == Mode::StaConnecting) {
    const wl_status_t st = WiFi.status();
    if (st != lastWifiStatus_) {
      lastWifiStatus_ = st;
      logState("[WiFi] STA status=" + String((int)st));
    }

    if (st == WL_CONNECTED) {
      mode_ = Mode::StaConnected;
      justConnected_ = true;
      logState("[WiFi] connected, IP=" + WiFi.localIP().toString());
      return;
    }

    if (millis() - connectStartMs_ >= AppConfig::WIFI_CONNECT_TIMEOUT_MS) {
      startAp("connect-timeout");
      return;
    }
    return;
  }

  if (mode_ == Mode::StaConnected) {
    const wl_status_t st = WiFi.status();
    if (st != WL_CONNECTED) {
      justDisconnected_ = true;
      startAp("station-lost");
    }
  }
}

bool WifiManagerEx::isConnected() const {
  return mode_ == Mode::StaConnected && WiFi.status() == WL_CONNECTED;
}

bool WifiManagerEx::isApMode() const {
  return mode_ == Mode::ApOnly;
}

bool WifiManagerEx::justConnected() {
  const bool v = justConnected_;
  justConnected_ = false;
  return v;
}

bool WifiManagerEx::justDisconnected() {
  const bool v = justDisconnected_;
  justDisconnected_ = false;
  return v;
}

String WifiManagerEx::ipString() const {
  return WiFi.localIP().toString();
}

String WifiManagerEx::apIpString() const {
  return WiFi.softAPIP().toString();
}

String WifiManagerEx::connectionSummary() const {
  if (isConnected()) {
    return "WiFi " + WiFi.SSID() + " / " + WiFi.localIP().toString();
  }
  return "AP " + String(AppConfig::AP_SSID) + " / " + WiFi.softAPIP().toString();
}
