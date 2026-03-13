#include "DisplayManager.h"

#include "Config.h"
#include "Utf8Cp866.h"

void DisplayManager::begin(HardwareSerial &serial)
{
  display_.initialize(serial);
  display_.reset();
  display_.toggleVerticalScroll(false);
  display_.toggleCursor(false);
  display_.setCodePage(FutabaVfdM202MD10C::CodePage::CP866);
  started_ = true;
  if (AppConfig::SERIAL_LOG_ENABLED)
  {
    Serial.println("[VFD] initialized, cursor=off, codepage=CP866");
  }
  render();
}

void DisplayManager::setMainText(const String &text)
{
  if (mainText_ == text)
    return;
  mainText_ = text;
  scrollOffset_ = 0;
  if (AppConfig::SERIAL_LOG_ENABLED)
  {
    Serial.println("[VFD] main text -> " + mainText_);
  }
  render();
}

void DisplayManager::setStatusMessage(const String &status)
{
  if (statusMessage_ == status)
  {
    if (!status.isEmpty())
      statusUntilMs_ = millis() + AppConfig::STATUS_MESSAGE_TTL_MS;
    return;
  }
  statusMessage_ = status;
  statusUntilMs_ = status.isEmpty() ? 0 : millis() + AppConfig::STATUS_MESSAGE_TTL_MS;
  scrollOffset_ = 0;
  if (AppConfig::SERIAL_LOG_ENABLED)
  {
    Serial.println("[VFD] status -> " + (statusMessage_.isEmpty() ? String("<clear>") : statusMessage_));
  }
  render();
}

void DisplayManager::clearStatusMessage()
{
  if (statusMessage_.isEmpty())
    return;
  statusMessage_ = "";
  statusUntilMs_ = 0;
  scrollOffset_ = 0;
  if (AppConfig::SERIAL_LOG_ENABLED)
  {
    Serial.println("[VFD] status cleared");
  }
  render();
}

void DisplayManager::setBottomInfo(const String &left, const String &right)
{
  if (bottomLeft_ == left && bottomRight_ == right)
    return;
  bottomLeft_ = left;
  bottomRight_ = right;
  render();
}

void DisplayManager::setNightMode(bool isNight)
{
  if (!started_)
    return;
  dimming_ = isNight ? FutabaVfdM202MD10C::Dimming::Minimum : FutabaVfdM202MD10C::Dimming::Maximum;
  if (!blanked_)
    display_.setDimming(dimming_);
  if (AppConfig::SERIAL_LOG_ENABLED)
    Serial.println(String("[VFD] dimming=") + (isNight ? "Minimum (night)" : "Maximum (day)"));
}

void DisplayManager::setBlank(bool blank)
{
  if (!started_ || blanked_ == blank)
    return;
  blanked_ = blank;
  if (AppConfig::SERIAL_LOG_ENABLED)
    Serial.println(String("[VFD] blank=") + (blank ? "ON" : "OFF"));
  if (blank)
  {
    // Гасим экран: сначала заполняем обе строки пробелами, затем снижаем яркость
    String empty;
    empty.reserve(AppConfig::DISPLAY_COLS);
    for (size_t i = 0; i < AppConfig::DISPLAY_COLS; ++i) empty += ' ';
    display_.cursorSetPos(0, 0);
    display_.print(empty.c_str());
    display_.cursorSetPos(0, 1);
    display_.print(empty.c_str());
    display_.setDimming(FutabaVfdM202MD10C::Dimming::Minimum);
  }
  else
  {
    // Восстанавливаем яркость (учитываем ночной режим) и перерисовываем контент
    display_.setDimming(dimming_);
    render();
  }
}

String DisplayManager::getTopText() const
{
  return statusMessage_.length() ? statusMessage_ : mainText_;
}

String DisplayManager::fitCp866(const String &textCp866, size_t width, bool padRight) const
{
  String value = textCp866;
  if (value.length() > static_cast<int>(width))
  {
    value = value.substring(0, width);
  }
  if (padRight)
  {
    while (value.length() < static_cast<int>(width))
      value += ' ';
  }
  return value;
}

void DisplayManager::loop()
{
  if (!started_ || blanked_)
    return;

  if (!statusMessage_.isEmpty() && statusUntilMs_ != 0 && static_cast<long>(millis() - statusUntilMs_) >= 0)
  {
    clearStatusMessage();
  }

  const String topSourceCp866 = utf8ToCp866(statusMessage_.length() ? statusMessage_ : mainText_);
  if (topSourceCp866.length() <= static_cast<int>(AppConfig::DISPLAY_COLS))
    return;

  const unsigned long now = millis();
  if (now - lastScrollMs_ < AppConfig::DISPLAY_SCROLL_INTERVAL_MS)
    return;
  lastScrollMs_ = now;

  const String scroller = String("   ") + topSourceCp866 + "   ";
  scrollOffset_ = (scrollOffset_ + 1) % scroller.length();
  render();
}

void DisplayManager::logRenderPreview(const String &topLine, const String &bottomLine)
{
  if (!AppConfig::SERIAL_RENDER_PREVIEW)
    return;
  if (lastPreviewTop_ == topLine && lastPreviewBottom_ == bottomLine)
    return;
  lastPreviewTop_ = topLine;
  lastPreviewBottom_ = bottomLine;
  Serial.println("[VFD PREVIEW]");
  Serial.println("|" + topLine + "|");
  Serial.println("|" + bottomLine + "|");
}

void DisplayManager::render()
{
  if (!started_ || blanked_)
    return;

  const String topSourceUtf8 = statusMessage_.length() ? statusMessage_ : mainText_;
  const String topSourceCp866 = utf8ToCp866(topSourceUtf8);
  String topLineCp866;
  if (topSourceCp866.length() <= static_cast<int>(AppConfig::DISPLAY_COLS))
  {
    topLineCp866 = fitCp866(topSourceCp866, AppConfig::DISPLAY_COLS);
  }
  else
  {
    const String scroller = String("   ") + topSourceCp866 + "   ";
    const size_t len = scroller.length();
    topLineCp866.reserve(AppConfig::DISPLAY_COLS);
    for (size_t i = 0; i < AppConfig::DISPLAY_COLS; ++i)
    {
      topLineCp866 += scroller[(scrollOffset_ + i) % len];
    }
  }

  String bottomCp866 = fitCp866(utf8ToCp866(bottomLeft_), AppConfig::DISPLAY_COLS, true);
  String rightCp866 = utf8ToCp866(bottomRight_);
  if (rightCp866.length() > static_cast<int>(AppConfig::DISPLAY_COLS))
  {
    rightCp866 = rightCp866.substring(rightCp866.length() - AppConfig::DISPLAY_COLS);
  }
  const int start = AppConfig::DISPLAY_COLS - rightCp866.length();
  for (int i = 0; i < rightCp866.length() && start + i < bottomCp866.length(); ++i)
  {
    if (start + i >= 0)
      bottomCp866.setCharAt(start + i, rightCp866[i]);
  }

  logRenderPreview(topLineCp866, bottomCp866);

  // FutabaVfdM202MD10C 2.2.2 uses cursorSetPos(x, y), where absolute position is
  // x + y * 20. So (0, 1) is the first column of the second row.

  display_.cursorSetPos(0, 0);
  display_.print(topLineCp866.c_str());
  display_.cursorSetPos(0, 1);
  display_.print(bottomCp866.c_str());
}
