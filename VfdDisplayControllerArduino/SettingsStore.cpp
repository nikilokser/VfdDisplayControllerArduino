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
  const AppDefaults defs = loadDefaults();
  settings.timezone = defs.timezone;
  settings.location = defs.location;
  settings.mainText = defs.mainText;
  settings.phrases = defs.phrases;
  settings.rotateIntervalSec = defs.rotateIntervalSec;
  settings.openRouterModel = defs.openRouterModel;
  settings.openRouterPrompt = defs.openRouterPrompt;

  if (!ready_)
  {
    return settings;
  }

  settings.wifiSsid = prefs_.getString("wifi_ssid", prefs_.getString("ssid", ""));
  settings.wifiPassword = prefs_.getString("wifi_pass", prefs_.getString("pass", ""));
  settings.timezone = prefs_.getString("tz", defs.timezone.c_str());
  settings.location = prefs_.getString("loc", defs.location.c_str());
  settings.weatherApiKey = prefs_.getString("wkey", "");
  settings.mainText = prefs_.getString("text", defs.mainText.c_str());
  settings.phrases = prefs_.getString("phrases", defs.phrases.c_str());
  settings.autoMode = prefs_.getBool("auto", false);
  settings.rotateIntervalSec = prefs_.getUInt("rotsec", defs.rotateIntervalSec);
  if (settings.rotateIntervalSec == 0)
    settings.rotateIntervalSec = defs.rotateIntervalSec;
  settings.openRouterEnabled = prefs_.getBool("oren", false);
  settings.llmUrl = prefs_.getString("llmurl", "");
  settings.openRouterApiKey = prefs_.getString("orkey", "");
  settings.openRouterPrompt = prefs_.getString("orprompt", defs.openRouterPrompt.c_str());
  settings.openRouterModel = prefs_.getString("ormodel", defs.openRouterModel.c_str());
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
  settings.showFeelsLike = prefs_.getBool("tmpfl", false);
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
  ok &= prefs_.putString("llmurl", settings.llmUrl) >= 0;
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
  ok &= prefs_.putBool("tmpfl", settings.showFeelsLike) == 1;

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

AppDefaults SettingsStore::loadDefaults()
{
  AppDefaults d;
  d.timezone = AppConfig::DEFAULT_TIMEZONE;
  d.location = AppConfig::DEFAULT_LOCATION;
  d.mainText = AppConfig::DEFAULT_TEXT;
  d.phrases = AppConfig::DEFAULT_PHRASES;
  d.rotateIntervalSec = AppConfig::DEFAULT_ROTATE_INTERVAL_SEC;
  d.openRouterModel = AppConfig::DEFAULT_OPENROUTER_MODEL;
  d.openRouterPrompt = AppConfig::DEFAULT_LLM_PROMPT;
  Preferences defPrefs;
  if (!defPrefs.begin("vfddef", true))
    return d;
  d.timezone = defPrefs.getString("tz", d.timezone.c_str());
  d.location = defPrefs.getString("loc", d.location.c_str());
  d.mainText = defPrefs.getString("text", d.mainText.c_str());
  d.phrases = defPrefs.getString("phrases", d.phrases.c_str());
  const uint32_t rot = defPrefs.getUInt("rotsec", d.rotateIntervalSec);
  d.rotateIntervalSec = rot ? rot : AppConfig::DEFAULT_ROTATE_INTERVAL_SEC;
  d.openRouterModel = defPrefs.getString("ormodel", d.openRouterModel.c_str());
  d.openRouterPrompt = defPrefs.getString("orprompt", d.openRouterPrompt.c_str());
  defPrefs.end();
  return d;
}

bool SettingsStore::saveDefaults(const AppDefaults &d)
{
  Preferences defPrefs;
  if (!defPrefs.begin("vfddef", false))
    return false;
  bool ok = true;
  ok &= defPrefs.putString("tz", d.timezone) >= 0;
  ok &= defPrefs.putString("loc", d.location) >= 0;
  ok &= defPrefs.putString("text", d.mainText) >= 0;
  ok &= defPrefs.putString("phrases", d.phrases) >= 0;
  ok &= defPrefs.putUInt("rotsec", d.rotateIntervalSec) == 4;
  ok &= defPrefs.putString("ormodel", d.openRouterModel) >= 0;
  ok &= defPrefs.putString("orprompt", d.openRouterPrompt) >= 0;
  defPrefs.end();
  return ok;
}

bool SettingsStore::clearDefaults()
{
  Preferences defPrefs;
  if (!defPrefs.begin("vfddef", false))
    return false;
  defPrefs.clear();
  defPrefs.end();
  return true;
}
