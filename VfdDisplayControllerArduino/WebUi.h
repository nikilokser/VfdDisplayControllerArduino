#pragma once

#include <WebServer.h>

#include "DisplayManager.h"
#include "PhraseManager.h"
#include "SettingsStore.h"
#include "TimeService.h"
#include "WeatherService.h"
#include "WifiManagerEx.h"

class WebUi
{
public:
      WebUi(WebServer &server,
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
            uint32_t &statWeatherErr);

      void begin();

private:
      void handleRoot();
      void handleSave();
      void handleStatus();
      void handleStats();
      void handleScanWifi();
      void handleOtaPage();
      void handleOtaUpload();
      void handleReboot();
      void handleTestOpenRouter();
      void handleGenPhrase();
      void handleDefaults();
      static String esc(const String &value);
      static String jsonEsc(const String &value);
      String htmlPage() const;

      WebServer &server_;
      SettingsStore &store_;
      AppSettings &settings_;
      DisplayManager &display_;
      WifiManagerEx &wifi_;
      TimeService &timeService_;
      WeatherData &weatherCache_;
      PhraseManager &phrases_;
      String &statusMessage_;
      bool &shouldReconnectWifi_;
      bool &shouldRefreshWeather_;
      bool &shouldReloadPhrases_;
      bool &shouldForcePhrase_;
      uint32_t &statWeatherOk_;
      uint32_t &statWeatherErr_;
};
