#include "SettingsStore.h"

#include "Config.h"

bool SettingsStore::begin()
{
  ready_ = prefs_.begin(AppConfig::NVS_NAMESPACE, false);
  if (!ready_)
  {
    Serial.println("[NVS] begin failed");
  }
  else
  {
    Serial.println("[NVS] begin ok");
  }
  return ready_;
}

AppSettings SettingsStore::load()
{
  AppSettings settings;
  settings.timezone = AppConfig::DEFAULT_TIMEZONE;
  settings.location = AppConfig::DEFAULT_LOCATION;
  settings.mainText = AppConfig::DEFAULT_TEXT;
  settings.phrases = AppConfig::DEFAULT_PHRASES;
  settings.rotateIntervalSec = AppConfig::DEFAULT_ROTATE_INTERVAL_SEC;
  settings.openRouterModel = AppConfig::DEFAULT_OPENROUTER_MODEL;
  settings.openRouterPrompt =
      "Придумай одну короткую фразу для VFD дисплея на русском языке. Не длиннее 80 символов. Без кавычек, без пояснений, только итоговая фраза.";

  if (!ready_)
  {
    return settings;
  }

  settings.wifiSsid = prefs_.getString("wifi_ssid", prefs_.getString("ssid", ""));
  settings.wifiPassword = prefs_.getString("wifi_pass", prefs_.getString("pass", ""));
  settings.timezone = prefs_.getString("tz", AppConfig::DEFAULT_TIMEZONE);
  settings.location = prefs_.getString("loc", AppConfig::DEFAULT_LOCATION);
  settings.weatherApiKey = prefs_.getString("wkey", "");
  settings.mainText = prefs_.getString("text", AppConfig::DEFAULT_TEXT);
  settings.phrases = prefs_.getString("phrases", AppConfig::DEFAULT_PHRASES);
  settings.autoMode = prefs_.getBool("auto", false);
  settings.rotateIntervalSec = prefs_.getUInt("rotsec", AppConfig::DEFAULT_ROTATE_INTERVAL_SEC);
  if (settings.rotateIntervalSec == 0)
    settings.rotateIntervalSec = AppConfig::DEFAULT_ROTATE_INTERVAL_SEC;
  settings.openRouterEnabled = prefs_.getBool("oren", false);
  settings.openRouterApiKey = prefs_.getString("orkey", "");
  settings.openRouterPrompt = prefs_.getString("orprompt", settings.openRouterPrompt);
  settings.openRouterModel = prefs_.getString("ormodel", AppConfig::DEFAULT_OPENROUTER_MODEL);
  settings.llmCtxLocation = prefs_.getBool("lcxloc", true);
  settings.llmCtxTime = prefs_.getBool("lcxtm", true);
  settings.llmCtxWeather = prefs_.getBool("lcxwth", true);
  settings.llmCtxWeatherDesc = prefs_.getBool("lcxwdsc", true);
  settings.llmCtxDayOfWeek = prefs_.getBool("lcxdow", false);
  settings.llmCtxSeason = prefs_.getBool("lcxssn", false);
  settings.llmCtxHumidity = prefs_.getBool("lcxhmd", false);
  settings.llmCtxWind = prefs_.getBool("lcxwnd", false);
  settings.llmCtxFeelsLike = prefs_.getBool("lcxflt", false);
  settings.nightModeEnabled = prefs_.getBool("nighten", false);
  settings.nightStartHour = prefs_.getUChar("nightst", 23);
  settings.nightEndHour = prefs_.getUChar("nightnd", 7);
  settings.displayOffEnabled = prefs_.getBool("doffon", false);
  settings.displayOffStartHour = prefs_.getUChar("doffst", 1);
  settings.displayOffEndHour = prefs_.getUChar("doffnd", 6);
  Serial.println("[NVS] load ssid='" + settings.wifiSsid + "' tz='" + settings.timezone + "' loc='" + settings.location +
                 "' pass_len=" + String(settings.wifiPassword.length()));
  return settings;
}

bool SettingsStore::reload(AppSettings &settings)
{
  if (!ready_)
    return false;
  settings = load();
  return true;
}

bool SettingsStore::save(const AppSettings &settings)
{
  if (!ready_)
  {
    Serial.println("[NVS] save skipped: store not ready");
    return false;
  }

  bool ok = true;
  ok &= prefs_.putString("wifi_ssid", settings.wifiSsid) >= 0;
  ok &= prefs_.putString("wifi_pass", settings.wifiPassword) >= 0;
  ok &= prefs_.putString("tz", settings.timezone) >= 0;
  ok &= prefs_.putString("loc", settings.location) >= 0;
  ok &= prefs_.putString("wkey", settings.weatherApiKey) >= 0;
  ok &= prefs_.putString("text", settings.mainText) >= 0;
  ok &= prefs_.putString("phrases", settings.phrases) >= 0;
  ok &= prefs_.putBool("auto", settings.autoMode) == 1;
  ok &= prefs_.putUInt("rotsec", settings.rotateIntervalSec) == 4;
  ok &= prefs_.putBool("oren", settings.openRouterEnabled) == 1;
  ok &= prefs_.putString("orkey", settings.openRouterApiKey) >= 0;
  ok &= prefs_.putString("orprompt", settings.openRouterPrompt) >= 0;
  ok &= prefs_.putString("ormodel", settings.openRouterModel) >= 0;
  ok &= prefs_.putBool("lcxloc", settings.llmCtxLocation) == 1;
  ok &= prefs_.putBool("lcxtm", settings.llmCtxTime) == 1;
  ok &= prefs_.putBool("lcxwth", settings.llmCtxWeather) == 1;
  ok &= prefs_.putBool("lcxwdsc", settings.llmCtxWeatherDesc) == 1;
  ok &= prefs_.putBool("lcxdow", settings.llmCtxDayOfWeek) == 1;
  ok &= prefs_.putBool("lcxssn", settings.llmCtxSeason) == 1;
  ok &= prefs_.putBool("lcxhmd", settings.llmCtxHumidity) == 1;
  ok &= prefs_.putBool("lcxwnd", settings.llmCtxWind) == 1;
  ok &= prefs_.putBool("lcxflt", settings.llmCtxFeelsLike) == 1;
  ok &= prefs_.putBool("nighten", settings.nightModeEnabled) == 1;
  ok &= prefs_.putUChar("nightst", settings.nightStartHour) == 1;
  ok &= prefs_.putUChar("nightnd", settings.nightEndHour) == 1;
  ok &= prefs_.putBool("doffon", settings.displayOffEnabled) == 1;
  ok &= prefs_.putUChar("doffst", settings.displayOffStartHour) == 1;
  ok &= prefs_.putUChar("doffnd", settings.displayOffEndHour) == 1;

  prefs_.end();
  ready_ = prefs_.begin(AppConfig::NVS_NAMESPACE, false);

  const String ssid2 = prefs_.getString("wifi_ssid", "");
  const String pass2 = prefs_.getString("wifi_pass", "");
  const String tz2 = prefs_.getString("tz", "");
  const String loc2 = prefs_.getString("loc", "");
  const String text2 = prefs_.getString("text", "");
  const bool verified = ready_ &&
                        (ssid2 == settings.wifiSsid && pass2 == settings.wifiPassword &&
                         tz2 == settings.timezone && loc2 == settings.location && text2 == settings.mainText);

  Serial.println(String("[NVS] save ") + (ok ? "write-ok" : "write-failed") +
                 String(", verify ") + (verified ? "ok" : "failed") +
                 ", ssid='" + ssid2 + "' pass_len=" + String(pass2.length()) +
                 " tz='" + tz2 + "' loc='" + loc2 + "'");
  return ok && verified;
}
