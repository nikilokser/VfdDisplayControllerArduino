#include "WebUi.h"

#include <Update.h>
#include <WiFi.h>

#include "Config.h"

WebUi::WebUi(WebServer &server,
             SettingsStore &store,
             AppSettings &settings,
             DisplayManager &display,
             WifiManagerEx &wifi,
             TimeService &timeService,
             WeatherData &weatherCache,
             PhraseManager &phrases,
             String &statusMessage,
             bool &shouldReconnectWifi,
             bool &shouldRefreshWeather,
             bool &shouldReloadPhrases,
             bool &shouldForcePhrase,
             uint32_t &statWeatherOk,
             uint32_t &statWeatherErr)
    : server_(server),
      store_(store),
      settings_(settings),
      display_(display),
      wifi_(wifi),
      timeService_(timeService),
      weatherCache_(weatherCache),
      phrases_(phrases),
      statusMessage_(statusMessage),
      shouldReconnectWifi_(shouldReconnectWifi),
      shouldRefreshWeather_(shouldRefreshWeather),
      shouldReloadPhrases_(shouldReloadPhrases),
      shouldForcePhrase_(shouldForcePhrase),
      statWeatherOk_(statWeatherOk),
      statWeatherErr_(statWeatherErr) {}

String WebUi::esc(const String &value)
{
  String out = value;
  out.replace("&", "&amp;");
  out.replace("<", "&lt;");
  out.replace(">", "&gt;");
  out.replace("\"", "&quot;");
  return out;
}

String WebUi::jsonEsc(const String &value)
{
  String out;
  for (size_t i = 0; i < value.length(); ++i)
  {
    const char c = value[i];
    switch (c)
    {
    case '\\':
      out += "\\\\";
      break;
    case '"':
      out += "\\\"";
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

void WebUi::begin()
{
  server_.on("/", HTTP_GET, [this]()
             { handleRoot(); });
  server_.on("/save", HTTP_POST, [this]()
             { handleSave(); });
  server_.on("/status", HTTP_GET, [this]()
             { handleStatus(); });
  server_.on("/scan_wifi", HTTP_GET, [this]()
             { handleScanWifi(); });
  server_.on("/reboot", HTTP_POST, [this]()
             { handleReboot(); });
  server_.on("/test_or", HTTP_GET, [this]()
             { handleTestOpenRouter(); });
  server_.on("/gen_phrase", HTTP_POST, [this]()
             { handleGenPhrase(); });
  server_.on("/defaults", [this]()
             { handleDefaults(); });
  server_.on("/stats", HTTP_GET, [this]()
             { handleStats(); });
  server_.on("/ota", HTTP_GET, [this]()
             { handleOtaPage(); });
  server_.on(
      "/ota", HTTP_POST,
      [this]()
      {
        const bool ok = !Update.hasError();
        server_.sendHeader("Connection", "close");
        server_.send(ok ? 200 : 500, "text/plain", ok ? "OTA OK. Rebooting..." : "OTA failed");
        delay(300);
        ESP.restart();
      },
      [this]()
      { handleOtaUpload(); });
  server_.begin();
}

void WebUi::handleRoot()
{
  server_.send(200, "text/html; charset=utf-8", htmlPage());
}

void WebUi::handleSave()
{
  const String oldSsid = settings_.wifiSsid;
  const String oldPassword = settings_.wifiPassword;
  const String postedSsid = server_.arg("ssid");
  const String postedPassword = server_.arg("password");

  settings_.wifiSsid = postedSsid.isEmpty() ? oldSsid : postedSsid;
  settings_.wifiPassword = postedPassword.isEmpty() ? oldPassword : postedPassword;

  const String postedTimezone = server_.arg("timezone");
  const String postedLocation = server_.arg("location");
  settings_.timezone = postedTimezone.isEmpty() ? settings_.timezone : postedTimezone;
  settings_.location = postedLocation.isEmpty() ? settings_.location : postedLocation;
  settings_.weatherApiKey = server_.arg("weather_api_key");
  settings_.mainText = server_.arg("main_text");
  settings_.phrases = server_.arg("phrases");
  settings_.rotateIntervalSec = server_.arg("rotate_interval_sec").toInt();
  settings_.autoMode = server_.hasArg("auto_mode");
  settings_.openRouterEnabled = server_.hasArg("openrouter_enabled");
  settings_.llmUrl = server_.arg("llm_url");
  settings_.openRouterApiKey = server_.arg("openrouter_api_key");
  settings_.openRouterPrompt = server_.arg("openrouter_prompt");
  settings_.openRouterModel = server_.arg("openrouter_model");

  settings_.llmCtxLocation = server_.hasArg("llm_ctx_loc");
  settings_.llmCtxTime = server_.hasArg("llm_ctx_time");
  settings_.llmCtxWeather = server_.hasArg("llm_ctx_weather");
  settings_.llmCtxWeatherDesc = server_.hasArg("llm_ctx_wdsc");
  settings_.llmCtxDayOfWeek = server_.hasArg("llm_ctx_dow");
  settings_.llmCtxSeason = server_.hasArg("llm_ctx_ssn");
  settings_.llmCtxHumidity = server_.hasArg("llm_ctx_hmd");
  settings_.llmCtxWind = server_.hasArg("llm_ctx_wnd");
  settings_.llmCtxFeelsLike = server_.hasArg("llm_ctx_flt");
  settings_.showFeelsLike = server_.hasArg("show_feels_like");

  settings_.nightModeEnabled = server_.hasArg("night_mode");
  const int nightStart = server_.arg("night_start").toInt();
  const int nightEnd = server_.arg("night_end").toInt();
  settings_.nightStartHour = (uint8_t)constrain(nightStart, 0, 23);
  settings_.nightEndHour = (uint8_t)constrain(nightEnd, 0, 23);

  settings_.displayOffEnabled = server_.hasArg("display_off");
  const int doffStart = server_.arg("display_off_start").toInt();
  const int doffEnd = server_.arg("display_off_end").toInt();
  settings_.displayOffStartHour = (uint8_t)constrain(doffStart, 0, 23);
  settings_.displayOffEndHour = (uint8_t)constrain(doffEnd, 0, 23);

  if (settings_.timezone.isEmpty())
    settings_.timezone = AppConfig::DEFAULT_TIMEZONE;
  if (settings_.location.isEmpty())
    settings_.location = AppConfig::DEFAULT_LOCATION;
  if (settings_.mainText.isEmpty())
    settings_.mainText = AppConfig::DEFAULT_TEXT;
  if (settings_.phrases.isEmpty())
    settings_.phrases = AppConfig::DEFAULT_PHRASES;
  if (settings_.rotateIntervalSec == 0)
    settings_.rotateIntervalSec = AppConfig::DEFAULT_ROTATE_INTERVAL_SEC;
  if (settings_.openRouterModel.isEmpty())
    settings_.openRouterModel = AppConfig::DEFAULT_OPENROUTER_MODEL;

  const bool wifiChanged = (settings_.wifiSsid != oldSsid) || (settings_.wifiPassword != oldPassword);
  Serial.println("[WebUI] save: ssid='" + settings_.wifiSsid + "' pass_len=" + String(settings_.wifiPassword.length()) +
                 " wifiChanged=" + String(wifiChanged ? "true" : "false"));

  const bool savedOk = store_.save(settings_);
  phrases_.applySettings(settings_);
  shouldReloadPhrases_ = true;
  shouldRefreshWeather_ = true;
  shouldReconnectWifi_ = false;
  wifi_.reconfigure(settings_);
  timeService_.begin(settings_.timezone);

  if (!savedOk)
  {
    statusMessage_ = "Ошибка сохранения в память";
  }
  else if (wifiChanged)
  {
    statusMessage_ = "Сохранено. Для нового Wi‑Fi нажмите Перезагрузить.";
  }
  else
  {
    statusMessage_ = "Сохранено и применено без перезагрузки.";
  }
  display_.setStatusMessage(statusMessage_);

  server_.sendHeader("Location", "/");
  server_.send(303);
}

void WebUi::handleStatus()
{
  String json = "{";
  json += "\"wifi\":\"" + jsonEsc(wifi_.connectionSummary()) + "\",";
  json += "\"time\":\"" + jsonEsc(timeService_.getTimeString()) + "\",";
  json += "\"weather_ok\":" + String(weatherCache_.valid ? "true" : "false") + ",";
  json += "\"temperature\":" + String(weatherCache_.temperatureC, 1) + ",";
  json += "\"source\":\"" + jsonEsc(phrases_.currentSource()) + "\",";
  json += "\"current_text\":\"" + jsonEsc(phrases_.currentText()) + "\",";
  json += "\"status\":\"" + jsonEsc(statusMessage_) + "\",";
  json += "\"city\":\"" + jsonEsc(settings_.location) + "\",";
  json += "\"timezone\":\"" + jsonEsc(settings_.timezone) + "\",";
  json += "\"ap_mode\":" + String(wifi_.isApMode() ? "true" : "false") + ",";
  json += "\"display_top\":\"" + jsonEsc(display_.getTopText()) + "\",";
  json += "\"display_bottom_left\":\"" + jsonEsc(display_.getBottomLeft()) + "\",";
  json += "\"display_bottom_right\":\"" + jsonEsc(display_.getBottomRight()) + "\",";
  json += "\"feels_like\":" + String(weatherCache_.feelsLike, 1);
  json += "}";
  server_.send(200, "application/json; charset=utf-8", json);
}

void WebUi::handleStats()
{
  unsigned long ms = millis();
  unsigned long secs = ms / 1000UL;
  unsigned long mins = secs / 60UL;
  unsigned long hrs = mins / 60UL;
  unsigned long days = hrs / 24UL;
  String uptime = String(days) + "д " + String(hrs % 24) + "ч " + String(mins % 60) + "м";

  const int32_t rssi = WiFi.RSSI();
  String rssiStr = wifi_.isConnected() ? (String(rssi) + " dBm") : "нет";

  String nightState;
  if (!settings_.nightModeEnabled && !settings_.displayOffEnabled)
    nightState = "работа";
  else if (settings_.displayOffEnabled)
    nightState = "по расписанию";
  else
    nightState = "ночной/dim";

  String json = "{";
  json += "\"uptime\":\"" + uptime + "\",";
  json += "\"free_heap\":" + String(ESP.getFreeHeap()) + ",";
  json += "\"min_free_heap\":" + String(ESP.getMinFreeHeap()) + ",";
  json += "\"rssi\":\"" + rssiStr + "\",";
  json += "\"ntp_synced\":" + String(timeService_.isSynced() ? "true" : "false") + ",";
  json += "\"llm_ok\":" + String(phrases_.llmOkCount()) + ",";
  json += "\"llm_err\":" + String(phrases_.llmErrCount()) + ",";
  json += "\"weather_ok\":" + String(statWeatherOk_) + ",";
  json += "\"weather_err\":" + String(statWeatherErr_) + ",";
  json += "\"display_state\":\"" + nightState + "\"";
  json += "}";
  server_.send(200, "application/json; charset=utf-8", json);
}

void WebUi::handleScanWifi()
{
  int count = WiFi.scanNetworks();
  String json = "{\"networks\":[";
  for (int i = 0; i < count; ++i)
  {
    const String ssid = WiFi.SSID(i);
    if (ssid.isEmpty())
      continue;
    if (json.charAt(json.length() - 1) != '[')
      json += ',';
    json += "{";
    json += "\"ssid\":\"" + jsonEsc(ssid) + "\",";
    json += "\"rssi\":" + String(WiFi.RSSI(i)) + ",";
    json += "\"open\":" + String(WiFi.encryptionType(i) == WIFI_AUTH_OPEN ? "true" : "false");
    json += "}";
  }
  json += "]}";
  WiFi.scanDelete();
  server_.send(200, "application/json; charset=utf-8", json);
}

void WebUi::handleReboot()
{
  server_.send(200, "text/plain; charset=utf-8", "Rebooting...");
  delay(300);
  ESP.restart();
}

void WebUi::handleTestOpenRouter()
{
  if (!settings_.openRouterEnabled)
  {
    server_.send(400, "text/plain; charset=utf-8", "LLM выключен в настройках");
    return;
  }

  if (settings_.openRouterApiKey.isEmpty())
  {
    server_.send(400, "text/plain; charset=utf-8", "API ключ LLM не задан");
    return;
  }

  OpenRouterService orService;
  LlmResult res = orService.generatePhrase(settings_, settings_.location, timeService_.getTimeString(), weatherCache_);

  if (res.ok && !res.phrases.empty())
  {
    String out = "Успех! Получено фраз: " + String(res.phrases.size()) + "\n";
    for (size_t i = 0; i < res.phrases.size(); ++i)
      out += String(i + 1) + ". " + res.phrases[i] + "\n";
    out += "\n--- Сырой JSON ответ ---\n" + res.rawResponse;
    server_.send(200, "text/plain; charset=utf-8", out);
  }
  else
  {
    server_.send(500, "text/plain; charset=utf-8", "Ошибка LLM:\n" + res.error);
  }
}

void WebUi::handleGenPhrase()
{
  if (!settings_.openRouterEnabled)
  {
    server_.send(400, "text/plain; charset=utf-8", "LLM выключен в настройках");
    return;
  }
  if (settings_.openRouterApiKey.isEmpty())
  {
    server_.send(400, "text/plain; charset=utf-8", "API ключ LLM не задан");
    return;
  }
  shouldForcePhrase_ = true;
  server_.send(200, "text/plain; charset=utf-8", "Запрос на генерацию отправлен.\nФраза появится на экране через несколько секунд.");
}

void WebUi::handleDefaults()
{
  if (server_.method() == HTTP_POST)
  {
    if (server_.hasArg("reset_factory"))
    {
      store_.clearDefaults();
    }
    else
    {
      AppDefaults d = store_.loadDefaults();
      if (server_.hasArg("def_tz"))
        d.timezone = server_.arg("def_tz");
      if (server_.hasArg("def_loc"))
        d.location = server_.arg("def_loc");
      if (server_.hasArg("def_text"))
        d.mainText = server_.arg("def_text");
      if (server_.hasArg("def_phrases"))
        d.phrases = server_.arg("def_phrases");
      if (server_.hasArg("def_ormodel"))
        d.openRouterModel = server_.arg("def_ormodel");
      if (server_.hasArg("def_orprompt"))
        d.openRouterPrompt = server_.arg("def_orprompt");
      const int rot = server_.arg("def_rotsec").toInt();
      if (rot >= 5)
        d.rotateIntervalSec = (uint32_t)rot;
      store_.saveDefaults(d);
    }
    server_.sendHeader("Location", "/defaults");
    server_.send(303);
    return;
  }
  // GET — render form
  const AppDefaults d = store_.loadDefaults();
  String page;
  page.reserve(5120);
  page += R"rawliteral(<!doctype html><html lang="ru"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>Умолчания — VFD</title><style>:root{color-scheme:dark}*{box-sizing:border-box}body{margin:0;font-family:Inter,Arial,sans-serif;background:#020617;color:#e2e8f0;padding:16px}.card{max-width:720px;margin:0 auto;background:#0f172a;border-radius:20px;padding:20px;border:1px solid #334155}h1{margin:0 0 8px}p.muted{color:#94a3b8;margin:0 0 16px;font-size:14px}form{display:grid;gap:14px}label{display:grid;gap:6px;font-size:14px;color:#cbd5e1}input,textarea{width:100%;padding:12px 14px;border-radius:12px;border:1px solid #334155;background:#0b1220;color:#fff;outline:none;font-size:15px}textarea{min-height:100px;resize:vertical}.actions{display:grid;gap:10px;margin-top:4px}button{width:100%;padding:13px;border:none;border-radius:12px;font-weight:700;cursor:pointer;font-size:15px}.primary{background:linear-gradient(135deg,#22c55e,#16a34a);color:#04130a}.warn{background:#7f1d1d;color:#fecaca}a{color:#93c5fd;font-size:14px}small{color:#94a3b8;font-size:12px}</style></head><body><div class="card"><h1>Настройки по умолчанию</h1><p class="muted">Значения, которые используются при первом запуске или если поля не заполнены. Хранятся отдельно и не перезаписываются при обычном сохранении.</p><form method="POST" action="/defaults"><label>Часовой пояс<input name="def_tz" value=")rawliteral";
  page += esc(d.timezone);
  page += R"rawliteral("><small>Например: +7, +3, -5:30</small></label><label>Город<input name="def_loc" value=")rawliteral";
  page += esc(d.location);
  page += R"rawliteral("><small>Например: Tomsk, Moscow, Berlin</small></label><label>Текст по умолчанию<input name="def_text" maxlength="160" value=")rawliteral";
  page += esc(d.mainText);
  page += R"rawliteral("><small>Что показывать на дисплее если ничего не задано</small></label><label>Интервал ротации, сек<input type="number" min="5" max="86400" name="def_rotsec" value=")rawliteral";
  page += String(d.rotateIntervalSec);
  page += R"rawliteral("></label><label>Модель LLM<input name="def_ormodel" value=")rawliteral";
  page += esc(d.openRouterModel);
  page += R"rawliteral("><small>Например: meta-llama/llama-3.2-3b-instruct:free</small></label><label>Промпт LLM<textarea name="def_orprompt">)rawliteral";
  page += esc(d.openRouterPrompt);
  page += R"rawliteral(</textarea><small>Инструкция для языковой модели по умолчанию</small></label><label>Словарь фраз<textarea name="def_phrases">)rawliteral";
  page += esc(d.phrases);
  page += R"rawliteral(</textarea><small>Одна фраза на строку. Используется если LLM недоступна</small></label><div class="actions"><button type="submit" class="primary">Сохранить умолчания</button><button type="submit" name="reset_factory" value="1" class="warn">&#x21BA; Сбросить к заводским</button></div></form><p style="margin-top:16px"><a href="/">&#8592; Назад к настройкам</a></p></div></body></html>)rawliteral";
  server_.send(200, "text/html; charset=utf-8", page);
}

void WebUi::handleOtaPage()
{
  String page = R"rawliteral(
<!doctype html><html lang="ru"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>OTA</title>
<style>
body{font-family:Arial,sans-serif;background:#0f172a;color:#e2e8f0;margin:0;padding:16px}
.card{max-width:720px;margin:0 auto;background:#111827;border-radius:18px;padding:18px;border:1px solid #334155}
input,button{width:100%;padding:14px;border-radius:12px;border:1px solid #334155;box-sizing:border-box}
button{margin-top:12px;background:#22c55e;border:none;font-weight:700}
a{color:#93c5fd}
</style></head>
<body><div class="card"><h1>OTA обновление</h1><p>Как обновлять: 1) В Arduino IDE выбери <b>Sketch → Export Compiled Binary</b>. 2) Открой эту страницу устройства. 3) Выбери файл <b>.bin</b>. 4) Нажми загрузку и дождись перезапуска.</p><form method="POST" action="/ota" enctype="multipart/form-data"><input type="file" name="update"><button type="submit">Загрузить .bin</button></form><p><a href="/">Назад</a></p></div></body></html>)rawliteral";
  server_.send(200, "text/html; charset=utf-8", page);
}

void WebUi::handleOtaUpload()
{
  HTTPUpload &upload = server_.upload();
  if (upload.status == UPLOAD_FILE_START)
  {
    statusMessage_ = "OTA upload...";
    display_.setStatusMessage(statusMessage_);
    if (!Update.begin(UPDATE_SIZE_UNKNOWN))
    {
      Update.printError(Serial);
    }
  }
  else if (upload.status == UPLOAD_FILE_WRITE)
  {
    if (Update.write(upload.buf, upload.currentSize) != upload.currentSize)
    {
      Update.printError(Serial);
    }
  }
  else if (upload.status == UPLOAD_FILE_END)
  {
    if (Update.end(true))
    {
      statusMessage_ = "OTA готово";
      display_.setStatusMessage(statusMessage_);
    }
    else
    {
      Update.printError(Serial);
      statusMessage_ = "OTA error";
      display_.setStatusMessage(statusMessage_);
    }
  }
}

String WebUi::htmlPage() const
{
  const String checkedAuto = settings_.autoMode ? "checked" : "";
  const String checkedOr = settings_.openRouterEnabled ? "checked" : "";
  const String checkedNight = settings_.nightModeEnabled ? "checked" : "";
  const String checkedDoff = settings_.displayOffEnabled ? "checked" : "";
  const String checkedLlmLoc = settings_.llmCtxLocation ? "checked" : "";
  const String checkedLlmTm = settings_.llmCtxTime ? "checked" : "";
  const String checkedLlmWth = settings_.llmCtxWeather ? "checked" : "";
  const String checkedLlmWdsc = settings_.llmCtxWeatherDesc ? "checked" : "";
  const String checkedLlmDow = settings_.llmCtxDayOfWeek ? "checked" : "";
  const String checkedLlmSsn = settings_.llmCtxSeason ? "checked" : "";
  const String checkedLlmHmd = settings_.llmCtxHumidity ? "checked" : "";
  const String checkedLlmWnd = settings_.llmCtxWind ? "checked" : "";
  const String checkedLlmFlt = settings_.llmCtxFeelsLike ? "checked" : "";
  const String checkedFlt = settings_.showFeelsLike ? "checked" : "";
  const String savedPasswordInfo = settings_.wifiPassword.isEmpty() ? "не сохранён" : ("сохранён, длина " + String(settings_.wifiPassword.length()));
  const String modeBanner = wifi_.isApMode()
                                ? String("<div class='banner warn'>Режим настройки: подключитесь к Wi‑Fi <b>") +
                                      esc(AppConfig::AP_SSID) + "</b>. После сохранения Wi‑Fi нажмите кнопку <b>Перезагрузить</b>.</div>"
                                : String("<div class='banner ok'>Устройство подключено к домашнему Wi‑Fi. Если измените SSID или пароль, нажмите <b>Перезагрузить</b>.</div>");

  String html = R"rawliteral(
<!doctype html>
<html lang="ru">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1, viewport-fit=cover">
<title>VFD Control</title>
<style>
:root{color-scheme:dark}*{box-sizing:border-box}body{margin:0;font-family:Inter,Arial,sans-serif;background:#020617;color:#e2e8f0}
.wrap{max-width:980px;margin:0 auto;padding:12px}.hero,.grid{display:grid;gap:12px}.hero{grid-template-columns:1fr}
.card{background:#0f172a;border:1px solid #334155;border-radius:20px;box-shadow:0 12px 36px rgba(0,0,0,.28)}.panel{padding:16px}
h1,h2{margin:0 0 10px}h1{font-size:28px}p.muted{color:#94a3b8;margin:0 0 8px}
.banner{margin-bottom:12px;padding:12px 14px;border-radius:14px;font-size:14px;line-height:1.45}.banner.warn{background:#3f2d12;color:#fde68a;border:1px solid #92400e}.banner.ok{background:#10261b;color:#bbf7d0;border:1px solid #166534}
.vfd{background:#06110c;border:1px solid #14532d;border-radius:18px;padding:14px;font-family:Consolas,monospace;color:#86efac;box-shadow:inset 0 0 18px rgba(34,197,94,.18)}.vfd .line{height:1.4em;white-space:pre;overflow:hidden}
form{display:grid;gap:14px}.grid{grid-template-columns:1fr}label{display:grid;gap:6px;font-size:14px;color:#cbd5e1}input,textarea,select{width:100%;padding:14px;border-radius:14px;border:1px solid #334155;background:#0b1220;color:#fff;outline:none;font-size:16px}textarea{min-height:120px;resize:vertical}
input:focus,textarea:focus,select:focus{border-color:#38bdf8;box-shadow:0 0 0 3px rgba(56,189,248,.18)}
.actions{display:grid;gap:10px}.row{display:flex;gap:10px;align-items:center;flex-wrap:wrap}.checkrow{display:flex;gap:10px;align-items:center;min-height:24px}.checkrow input{width:18px;height:18px;margin:0;flex:0 0 auto}.checkrow span{display:block}
button,a.btn{display:inline-flex;justify-content:center;align-items:center;width:100%;padding:14px 16px;border:none;border-radius:14px;text-decoration:none;font-weight:700;cursor:pointer;font-size:16px}
button{background:linear-gradient(135deg,#22c55e,#16a34a);color:#04130a}button.secondary,a.btn{background:#1d4ed8;color:#fff}.btn.warn{background:#dc2626;color:#fff}
.pills{display:flex;gap:8px;flex-wrap:wrap}.pill{display:inline-flex;align-items:center;gap:8px;border-radius:999px;padding:8px 12px;background:#0b1220;border:1px solid #334155;font-size:13px;color:#cbd5e1}.mono{font-family:Consolas,monospace}.list{display:grid;gap:8px;margin-top:8px}.net{padding:12px;border-radius:12px;background:#0b1220;border:1px solid #334155;cursor:pointer}
small{color:#94a3b8;line-height:1.4}.stack{display:grid;gap:8px}
@media(min-width:900px){.wrap{padding:20px}.hero{grid-template-columns:1.1fr .9fr}.grid{grid-template-columns:repeat(2,minmax(0,1fr))}.full{grid-column:1/-1}.actions{grid-template-columns:repeat(3,minmax(0,1fr))}}
</style>
</head><body><div class="wrap">)rawliteral";

  html += modeBanner;
  html += R"rawliteral(
<div class="hero">
<div class="card panel"><h1>ESP32 VFD</h1><p class="muted">Верхняя строка — текст, нижняя — температура и время. Погода определяется по городу, время — по выбранному смещению UTC.</p>
<div class="pills"><span class="pill">Сеть: <span id="wifiState">...</span></span><span class="pill">Время: <span id="timeState">--:--</span></span><span class="pill">Город: <span id="cityState">...</span></span><span class="pill">TZ: <span id="tzState">...</span></span></div>
<div class="vfd" style="margin-top:14px"><div class="line" id="previewTop"></div><div class="line" id="previewBottom">t:--.-C          --:--</div></div>
<p class="muted" style="margin-top:12px">Текущая фраза: <span class="mono" id="currentText"></span></p>
<p class="muted" id="statusText"></p></div>
<div class="card panel"><h2>Действия</h2><div class="actions"><button type="button" class="secondary" onclick="location.href='/ota'">OTA</button><button type="button" class="secondary" onclick="location.href='/defaults'">Умолчания</button><button type="button" onclick="scanWifi()">Сканировать Wi‑Fi</button><button type="button" class="warn" onclick="doReboot()">Перезагрузить</button></div><p class="muted" style="margin-top:12px">SSID и пароль требуют перезагрузку. Остальные настройки применяются сразу.</p></div>
</div>
<div class="card panel" style="margin-top:12px"><h2>Статистика <button type="button" class="secondary" style="width:auto;padding:6px 14px;font-size:13px;margin-left:8px" onclick="refreshStats()">&#x21BB;</button></h2><div id="statsBody"><small>Загрузка...</small></div></div>
<div class="card panel" style="margin-top:12px"><h2>Настройки</h2>
<form action="/save" method="POST">
<div class="grid">
<label>SSID<div class="row"><input id="ssid" name="ssid" placeholder="MyHomeWiFi" value=")rawliteral";
  html += esc(settings_.wifiSsid) + "\"";
  html += R"rawliteral(></div><small>Формат: имя Wi‑Fi сети, например MyHomeWiFi.</small><small>Текущее значение: )rawliteral";
  html += esc(settings_.wifiSsid.isEmpty() ? String("не задано") : settings_.wifiSsid);
  html += R"rawliteral(</small><div id="wifiList" class="list"></div></label>
<label>Пароль Wi‑Fi<input name="password" type="password" value=")rawliteral";
  html += esc(settings_.wifiPassword) + "\"";
  html += R"rawliteral(><small>Формат: пароль от Wi‑Fi. Если поле оставить пустым, сохранится старый пароль.</small><small>Сейчас: )rawliteral";
  html += esc(savedPasswordInfo);
  html += R"rawliteral(</small></label>
<label>Часовой пояс<select name="timezone">)rawliteral";
  const char *tzOptions[] = {"-12", "-11", "-10", "-9", "-8", "-7", "-6", "-5", "-4", "-3", "-2", "-1", "+0", "+1", "+2", "+3", "+4", "+5", "+6", "+7", "+8", "+9", "+10", "+11", "+12", "+13", "+14"};
  bool tzMatched = false;
  for (const char *tz : tzOptions)
  {
    html += "<option value=\"" + esc(String(tz)) + "\"";
    if (settings_.timezone == String(tz))
    {
      html += " selected";
      tzMatched = true;
    }
    String label = String("UTC") + (tz[0] == '+' || tz[0] == '-' ? String(tz) : (String("+") + String(tz)));
    html += ">" + esc(label) + "</option>";
  }
  if (!tzMatched && !settings_.timezone.isEmpty())
  {
    String label = String("UTC") + (settings_.timezone[0] == '+' || settings_.timezone[0] == '-' ? settings_.timezone : (String("+") + settings_.timezone));
    html += "<option value=\"" + esc(settings_.timezone) + "\" selected>" + esc(label) + "</option>";
  }
  html += R"rawliteral(</select><small>Формат: смещение от UTC, например +7 для Томска или +2 для Вильнюса.</small><small>Текущее значение: )rawliteral";
  html += esc(settings_.timezone);
  html += R"rawliteral(</small></label>
<label>Город<input name="location" placeholder="Tomsk" value=")rawliteral";
  html += esc(settings_.location) + "\"";
  html += R"rawliteral(><small>Формат: только один город. Например: Vilnius, Tomsk, Berlin.</small><small>Текущее значение: )rawliteral";
  html += esc(settings_.location);
  html += R"rawliteral(</small></label>
<label>Weather API key (необязательно)<input name="weather_api_key" type="password" value=")rawliteral";
  html += esc(settings_.weatherApiKey) + "\"";
  html += R"rawliteral(><small>Формат: строка API ключа. Сейчас можно оставить пустым.</small></label>
<label class="full stack"><span class="checkrow"><input type="checkbox" name="show_feels_like" )rawliteral";
  html += checkedFlt;
  html += R"rawliteral(><span>Показывать ощущаемую температуру на нижней строке дисплея</span></span><small>Если включено — вместо реальной температуры отображается «ощущается как» (feels like).</small></label>
<label>Основной текст (ручной режим)<input name="main_text" maxlength="160" placeholder="Добро пожаловать" value=")rawliteral";
  html += esc(settings_.mainText) + "\"";
  html += R"rawliteral(><small>Формат: любая фраза до 160 символов. Длинный текст будет прокручиваться.</small><small>Текущее значение: )rawliteral";
  html += esc(settings_.mainText);
  html += R"rawliteral(</small></label>
<label>Интервал смены фразы, сек<input type="number" min="5" max="86400" name="rotate_interval_sec" value=")rawliteral";
  html += String(settings_.rotateIntervalSec) + "\"";
  html += R"rawliteral(><small>Формат: число от 5 до 86400 секунд.</small></label>
<label class="full stack"><span class="checkrow"><input type="checkbox" name="auto_mode" )rawliteral";
  html += checkedAuto;
  html += R"rawliteral(><span>Автоматический режим: раз в заданный интервал меняется фраза</span></span><small>Формат: флажок. Вкл — показывать фразы циклически.</small></label>
<label class="full">Локальный словарь фраз<textarea name="phrases" placeholder="Одна фраза на строку">)rawliteral";
  html += esc(settings_.phrases);
  html += R"rawliteral(</textarea><small>Формат: одна фраза на строку. Если LLM недоступна, устройство берёт фразы отсюда.</small></label>
<label class="full stack"><span class="checkrow"><input type="checkbox" name="night_mode" )rawliteral";
  html += checkedNight;
  html += R"rawliteral(><span>Ночной режим: яркость снижается до минимума, смена фраз останавливается</span></span><small>Формат: флажок. Укажите начало и конец ночи ниже.</small></label>
<label>Начало ночи (час, 0–23)<input type="number" min="0" max="23" name="night_start" value=")rawliteral";
  html += String(settings_.nightStartHour);
  html += R"rawliteral("><small>Например: 23 — ночь начинается в 23:00.</small></label>
<label>Конец ночи (час, 0–23)<input type="number" min="0" max="23" name="night_end" value=")rawliteral";
  html += String(settings_.nightEndHour);
  html += R"rawliteral("><small>Например: 7 — день начинается в 7:00 (работает даже если ночь переходит через полуночь).</small></label>
<label class="full stack"><span class="checkrow"><input type="checkbox" name="display_off" )rawliteral";
  html += checkedDoff;
  html += R"rawliteral(><span>Выключать дисплей по расписанию: экран чистится, смена фраз останавливается</span></span><small>Укажите время ниже. Отличается от ночного режима: дисплей полностью чистый, не только притушен.</small></label>
<label>Выключить дисплей (час, 0–23)<input type="number" min="0" max="23" name="display_off_start" value=")rawliteral";
  html += String(settings_.displayOffStartHour);
  html += R"rawliteral("><small>Например: 1 — экран гаснет в 1:00.</small></label>
<label>Включить дисплей (час, 0–23)<input type="number" min="0" max="23" name="display_off_end" value=")rawliteral";
  html += String(settings_.displayOffEndHour);
  html += R"rawliteral("><small>Например: 6 — дисплей включается в 6:00.</small></label>
<label class="full stack"><span class="checkrow"><input type="checkbox" name="openrouter_enabled" )rawliteral";
  html += checkedOr;
  html += R"rawliteral(><span>Получать фразы через LLM (AI API)</span></span><small>Формат: флажок. Нужны URL, API key, модель и промпт. Одна пачка фраз запрашивается раз в очередь — экономит запросы.</small></label>
<label>URL LLM API<input name="llm_url" placeholder="https://ai.sverk.tech/v1" value=")rawliteral";
  html += esc(settings_.llmUrl) + "\"";
  html += R"rawliteral(><small>Формат: базовый URL OpenAI-совместимого API. Если пусто — используется )rawliteral";
  html += esc(String(AppConfig::DEFAULT_LLM_URL));
  html += R"rawliteral(</small><small>Текущее значение: )rawliteral";
  html += esc(settings_.llmUrl.isEmpty() ? String("по умолчанию") : settings_.llmUrl);
  html += R"rawliteral(</small></label>
<label>API-ключ LLM<input name="openrouter_api_key" type="password" value=")rawliteral";
  html += esc(settings_.openRouterApiKey) + "\"";
  html += R"rawliteral(><small>Формат: строка API ключа (Bearer-токен).</small></label>
<label>Модель LLM<input name="openrouter_model" placeholder="glm-5.3-flash-local-abl" value=")rawliteral";
  html += esc(settings_.openRouterModel) + "\"";
  html += R"rawliteral(><small>Формат: provider/model, например openrouter/free.</small></label>
<label class="full"><span>Данные для контекста LLM</span><div class="row" style="margin-top:6px;gap:16px;flex-wrap:wrap">
<label class="checkrow"><input type="checkbox" name="llm_ctx_loc" )rawliteral";
  html += checkedLlmLoc;
  html += R"rawliteral(><span>Город</span></label>
<label class="checkrow"><input type="checkbox" name="llm_ctx_time" )rawliteral";
  html += checkedLlmTm;
  html += R"rawliteral(><span>Время</span></label>
<label class="checkrow"><input type="checkbox" name="llm_ctx_weather" )rawliteral";
  html += checkedLlmWth;
  html += R"rawliteral(><span>Погода</span></label>
<label class="checkrow"><input type="checkbox" name="llm_ctx_dow" )rawliteral";
  html += checkedLlmDow;
  html += R"rawliteral(><span>День недели</span></label>
<label class="checkrow"><input type="checkbox" name="llm_ctx_ssn" )rawliteral";
  html += checkedLlmSsn;
  html += R"rawliteral(><span>Сезон</span></label>
<label class="checkrow"><input type="checkbox" name="llm_ctx_wdsc" )rawliteral";
  html += checkedLlmWdsc;
  html += R"rawliteral(><span>Описание погоды</span></label>
<label class="checkrow"><input type="checkbox" name="llm_ctx_hmd" )rawliteral";
  html += checkedLlmHmd;
  html += R"rawliteral(><span>Влажность</span></label>
<label class="checkrow"><input type="checkbox" name="llm_ctx_wnd" )rawliteral";
  html += checkedLlmWnd;
  html += R"rawliteral(><span>Ветер</span></label>
<label class="checkrow"><input type="checkbox" name="llm_ctx_flt" )rawliteral";
  html += checkedLlmFlt;
  html += R"rawliteral(><span>Ощущаемая t°</span></label></div>
<small>Отмеченные данные добавляются в контекст промпта (напр.: «место=Tomsk, время=14:35, погода=облачно, день=Понедельник, сезон=осень»).</small></label>
<label class="full">Промпт для LLM<textarea name="openrouter_prompt">)rawliteral";
  html += esc(settings_.openRouterPrompt);
  html += R"rawliteral(</textarea><small>Формат: обычный текст инструкции для модели.</small></label>
<div class="full" style="margin-top:8px"><button type="button" class="secondary" onclick="testOpenRouter()" id="btnTestOr">Проверить LLM</button><button type="button" style="margin-top:8px" onclick="genPhrase()" id="btnGenPhrase">Сгенерировать фразу на экран</button><p class="muted" id="orTestResult" style="margin-top:8px; white-space:pre-wrap; font-size:14px;"></p></div>
</div>
<div class="actions" style="margin-top:14px"><button type="submit">Сохранить</button><button type="button" class="warn" onclick="doReboot()">Перезагрузить</button><button type="button" class="secondary" onclick="location.href='/ota'">OTA</button></div>
</form></div></div>
<script>
async function refreshStatus(){try{const r=await fetch('/status');const s=await r.json();document.getElementById('wifiState').textContent=s.wifi||'';document.getElementById('timeState').textContent=s.time||'--:--';document.getElementById('cityState').textContent=s.city||'';document.getElementById('tzState').textContent=s.timezone||'';document.getElementById('currentText').textContent=s.current_text||'';document.getElementById('statusText').textContent=s.status||'';const dTop=s.display_top!==undefined?s.display_top:(s.current_text||'');document.getElementById('previewTop').textContent=dTop.padEnd(20,' ').slice(0,20);const bl=s.display_bottom_left||'--.-C';const br=s.display_bottom_right||(s.time||'--:--');const pad=Math.max(0,20-br.length);document.getElementById('previewBottom').textContent=(bl.padEnd(pad,' ').slice(0,pad)+br).slice(0,20)}catch(e){}}
async function scanWifi(){const box=document.getElementById('wifiList');box.innerHTML='<small>Сканирование...</small>';try{const r=await fetch('/scan_wifi');const data=await r.json();if(!data.networks||!data.networks.length){box.innerHTML='<small>Сети не найдены</small>';return;}box.innerHTML='';data.networks.sort((a,b)=>b.rssi-a.rssi);for(const n of data.networks){const el=document.createElement('div');el.className='net';el.textContent=`${n.ssid} (${n.rssi} dBm${n.open?', open':''})`;el.onclick=()=>{document.getElementById('ssid').value=n.ssid;window.scrollTo({top:0,behavior:'smooth'});};box.appendChild(el)}}catch(e){box.innerHTML='<small>Не удалось выполнить сканирование</small>'}}
async function doReboot(){if(!confirm('Перезагрузить устройство сейчас?')) return; try{await fetch('/reboot',{method:'POST'});}catch(e){} setTimeout(()=>location.reload(),4000)}
async function testOpenRouter(){const btn=document.getElementById('btnTestOr');const res=document.getElementById('orTestResult');btn.disabled=true;btn.textContent='Запрос...';res.textContent='';try{const r=await fetch('/test_or');const text=await r.text();res.textContent=text;res.style.color=r.ok?'#4ade80':'#f87171';}catch(e){res.textContent='Ошибка сети';res.style.color='#f87171';}btn.disabled=false;btn.textContent='Проверить LLM';}
async function genPhrase(){const btn=document.getElementById('btnGenPhrase');const res=document.getElementById('orTestResult');btn.disabled=true;btn.textContent='Генерирую...';res.textContent='';try{const r=await fetch('/gen_phrase',{method:'POST'});const text=await r.text();res.textContent=text;res.style.color=r.ok?'#4ade80':'#f87171';}catch(e){res.textContent='Ошибка сети';res.style.color='#f87171';}btn.disabled=false;btn.textContent='Сгенерировать фразу на экран';}
refreshStatus();setInterval(refreshStatus,3000);
async function refreshStats(){try{const r=await fetch('/stats');const s=await r.json();const rows=[['Uptime',s.uptime],['\u0421\u0432\u043e\u0431\u043e\u0434\u043d\u0430\u044f \u043f\u0430\u043c\u044f\u0442\u044c',s.free_heap+' \u0431 (min: '+s.min_free_heap+')'],['Wi\u2011Fi RSSI',s.rssi],['NTP',s.ntp_synced?'\u0434\u0430':'\u043d\u0435\u0442'],['LLM \u0443\u0441\u043f\u0435\u0448\u043d\u043e',s.llm_ok],['LLM \u043e\u0448\u0438\u0431\u043e\u043a',s.llm_err],['\u041f\u043e\u0433\u043e\u0434\u0430 \u041e\u041a',s.weather_ok],['\u041f\u043e\u0433\u043e\u0434\u0430 \u043e\u0448\u0438\u0431\u043e\u043a',s.weather_err],['\u0414\u0438\u0441\u043f\u043b\u0435\u0439',s.display_state]];document.getElementById('statsBody').innerHTML='<table style="width:100%;border-collapse:collapse">'+rows.map(r=>'<tr><td style="color:#94a3b8;padding:3px 10px 3px 0;font-size:13px">'+r[0]+'</td><td style="font-size:13px">'+r[1]+'</td></tr>').join('')+'</table>';}catch(e){document.getElementById('statsBody').innerHTML='<small>\u041e\u0448\u0438\u0431\u043a\u0430</small>';}}
refreshStats();setInterval(refreshStats,5000);
</script></body></html>)rawliteral";
  return html;
}
