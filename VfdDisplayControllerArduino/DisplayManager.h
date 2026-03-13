#pragma once

#include <Arduino.h>
#include <FutabaVfdM202MD10C.h>
#include <HardwareSerial.h>

class DisplayManager
{
public:
  void begin(HardwareSerial &serial);
  void setMainText(const String &text);
  void setStatusMessage(const String &status);
  void clearStatusMessage();
  void setBottomInfo(const String &left, const String &right);
  void setNightMode(bool isNight); // Minimum яркость ночью, Maximum днём
  void setBlank(bool blank);       // true = пустой экран, false = восстановить
  String getTopText() const;       // исходный текст верхней строки (UTF-8)
  const String &getBottomLeft() const { return bottomLeft_; }
  const String &getBottomRight() const { return bottomRight_; }
  void loop();

private:
  String fitCp866(const String &textCp866, size_t width, bool padRight = true) const;
  void render();
  void logRenderPreview(const String &topLine, const String &bottomLine);

  String lastPreviewTop_;
  String lastPreviewBottom_;

  FutabaVfdM202MD10C display_;
  String mainText_;
  String statusMessage_;
  String bottomLeft_;
  String bottomRight_;
  unsigned long lastScrollMs_ = 0;
  unsigned long statusUntilMs_ = 0;
  size_t scrollOffset_ = 0;
  bool started_ = false;
  bool blanked_ = false; // экран полностью пустой
  FutabaVfdM202MD10C::Dimming dimming_ = FutabaVfdM202MD10C::Dimming::Maximum;
};
