#include "./clock_settings_screens.h"

#include <Arduino.h>

#include "config.h"
#include "display/backlight/backlight.h"
#include "display/clock_settings_menu/clock_settings_graphs.h"
#include "display/co2_calibration/co2_calibration.h"
#include "display/rus_chars/rus_chars.h"
#include "display/text_utils/text_utils.h"
#include "drivers/lcd/lcd.h"
#include "logic/led_controller/led_controller.h"

namespace ClockSettingsScreens {

namespace Graphs = ClockSettingsGraphs;
namespace {

// === ПРОВЕРКИ ПУНКТОВ ===

bool isNightItem(UI::MenuMode menuItem) {
  return menuItem == UI::MenuMode::LedBrightNight || menuItem == UI::MenuMode::LcdBrightNight;
}

bool isLedItem(UI::MenuMode menuItem) {
  return menuItem == UI::MenuMode::LedBrightDay || menuItem == UI::MenuMode::LedBrightNight;
}

uint8_t getBrightnessValue(UI::MenuMode menuItem) {
  const bool isNight = isNightItem(menuItem);
  return isLedItem(menuItem) ? LEDController::getBrightness(isNight) : Backlight::get(isNight);
}

// === ФРАГМЕНТЫ ПОДПИСЕЙ ===

void drawLedName() {
  LCD::printF("CBETO");
  LCD::write(RUS::D);
  LCD::write(RUS::I);
  LCD::printF("O");
  LCD::write(RUS::D);
}

void drawLedMode() {
  LCD::printF("PE");
  LCD::write(RUS::ZH);
  LCD::write(RUS::I);
  LCD::printF("M ");
  drawLedName();
  LCD::printF("A");
}

void drawLcdBrightness() {
  LCD::write(RUS::YA);
  LCD::printF("PK.");
  LCD::write(RUS::E);
  LCD::printF("KPAHA");
}

void drawAltitudeLabel(bool isWithColon) {
  LCD::printF("B");
  LCD::write(RUS::Y);
  LCD::printF("COTA HA");
  LCD::write(RUS::D);
  LCD::printF(" ");
  LCD::write(RUS::U);
  LCD::printF("P. MOP");
  LCD::write(RUS::YA);
  if (isWithColon) {
    LCD::printF(":");
  }
}

void drawLedBrightness() {
  LCD::write(RUS::YA);
  LCD::printF("PK.");
  drawLedName();
  LCD::printF("A");
}

void drawNightModeLabel(bool isWithColon) {
  LCD::printF("HO");
  LCD::write(RUS::CH);
  LCD::printF("HO");
  LCD::write(RUS::J);
  LCD::printF(" PE");
  LCD::write(RUS::ZH);
  LCD::write(RUS::I);
  LCD::printF("M");
  if (isWithColon) {
    LCD::printF(":");
  }
}

void drawDayNightLabel(UI::MenuMode menuItem) {
  if (isNightItem(menuItem)) {
    LCD::printF("HO");
    LCD::write(RUS::CH);
    LCD::write(RUS::sft);
  } else {
    LCD::write(RUS::D);
    LCD::printF("EH");
    LCD::write(RUS::sft);
  }
}

// «СБРОС»
void drawResetWord(bool isFirst) {
  if (isFirst) {
    LCD::printF("C");
    LCD::write(RUS::B);
    LCD::printF("POC");
  } else {
    LCD::printF("HACTPO");
    LCD::write(RUS::J);
    LCD::printF("K");
    LCD::write(RUS::I);
  }
}

// «СБРОС НАСТРОЕК»
void drawResetSettingsLabel() {
  drawResetWord(true);
  LCD::printF(" HACTPOEK");
}

// Пункты меню: «СОХРАНИТЬ»
void drawSaveItemLabel() {
  LCD::printF("COXPAH");
  LCD::write(RUS::I);
  LCD::printF("T");
  LCD::write(RUS::sft);
}

// Пункты меню: «ВЫХОД»
void drawExitItemLabel() {
  LCD::printF("B");
  LCD::write(RUS::Y);
  LCD::printF("XO");
  LCD::write(RUS::D);
}

// Пункты меню: «ВРЕМЯ / ДАТА»
void drawTimeDateItemLabel() {
  LCD::printF("BPEM");
  LCD::write(RUS::YA);
  LCD::printF(" / ");
  LCD::write(RUS::D);
  LCD::printF("ATA");
}

// Пункты меню: «КОРРЕКЦИЯ ТЕМПЕРАТ.»
void drawTempOffsetItemLabel() {
  LCD::printF("KOPPEK");
  LCD::write(RUS::TS);
  LCD::write(RUS::I);
  LCD::write(RUS::YA);
  LCD::printF(" TEM");
  LCD::write(RUS::P);
  LCD::printF("EPAT.");
}

// Подпись выбранного пункта меню (вторая строка экрана меню).
void drawMenuItemLabel(const ClockSettingsView& view) {
  switch (view.menuItem) {
  case UI::MenuMode::Save:
    drawSaveItemLabel();
    break;
  case UI::MenuMode::ResetSettings:
    drawResetSettingsLabel();
    break;
  case UI::MenuMode::Co2Calibration:
#if (CO2_SENSOR == 1)
    Co2CalibrationDisplay::drawCalibrationLabel(false);
#endif  // CO2_SENSOR == 1
    break;
  case UI::MenuMode::Exit:
    drawExitItemLabel();
    break;
  case UI::MenuMode::LedBrightDay:
  case UI::MenuMode::LedBrightNight:
    drawLedBrightness();
    LCD::printF(": ");
    drawDayNightLabel(view.menuItem);
    break;
  case UI::MenuMode::LcdBrightDay:
  case UI::MenuMode::LcdBrightNight:
    drawLcdBrightness();
    LCD::printF(": ");
    drawDayNightLabel(view.menuItem);
    break;
  case UI::MenuMode::LedMode:
    drawLedMode();
    break;
  case UI::MenuMode::BrightThreshold:
    drawNightModeLabel(false);
    break;
  case UI::MenuMode::TimeDate:
    drawTimeDateItemLabel();
    break;
  case UI::MenuMode::Altitude:
    drawAltitudeLabel(false);
    break;
  case UI::MenuMode::TemperatureOffset:
    drawTempOffsetItemLabel();
    break;
  default:
    break;
  }
}

}  // namespace

// === ЭКРАНЫ ===

// Экран главного меню: заголовок «НАСТРОЙКИ…» и подпись выбранного пункта.
void drawMenuScreen(const ClockSettingsView& view) {
  const bool isGraphItem = Graphs::isGraphMenuItem(view.menuItem);

  LCD::setCursor(0, 0);
  drawResetWord(false);

  if (isGraphItem) {
    LCD::printF(" ");
  } else {
    LCD::printF(":");
  }

  LCD::setCursor(0, 1);
  drawMenuItemLabel(view);

  if (isGraphItem) {
    Graphs::drawGraphMenuItemExtras(view);
  }
}

// Экран подтверждения сброса «СБРОС НАСТРОЕК? / СБРОСИТЬ? ДА|НЕТ».
void drawResetConfirm(const ClockSettingsView& view) {
  LCD::setCursor(0, 0);
  drawResetWord(true);
  LCD::write(RUS::I);
  LCD::printF("T");
  LCD::write(RUS::sft);
  LCD::printF(" ");
  drawResetWord(false);
  LCD::printF("?");

  LCD::setCursor(0, 1);
  DisplayTextUtils::drawYesNo(view.isResetYes);
}

// Экран выбора привязки светодиода.
void drawLedModeScreen(const ClockSettingsView& view) {
  LCD::setCursor(0, 0);
  drawLedMode();
  LCD::printF(":");
  LCD::setCursor(0, 1);
  switch (view.ledItem) {
  case LEDController::LEDBindMode::CO2:
    LCD::printF("CO2   ");
    break;
  case LEDController::LEDBindMode::Humidity:
    Graphs::drawHumidityName();
    LCD::write(RUS::sft);
    break;
  case LEDController::LEDBindMode::Temperature:
    LCD::printF("TEM");
    LCD::write(RUS::P);
    LCD::printF("EPAT");
    LCD::write(RUS::U);
    LCD::printF("PA");
    break;
  case LEDController::LEDBindMode::Rain:
    Graphs::drawRainName();
    break;
  default:
    break;
  }
}

// Экран настройки яркости LED/экрана.
void drawBrightnessScreen(const ClockSettingsView& view) {
  LCD::setCursor(0, 0);
  if (isLedItem(view.menuItem)) {
    drawLedBrightness();
  } else {
    drawLcdBrightness();
  }
  LCD::printF(":");
  drawDayNightLabel(view.menuItem);
  LCD::setCursor(0, 1);
  const uint8_t brightnessValue = getBrightnessValue(view.menuItem);
  LCD::printInt(static_cast<long>(brightnessValue));
  LCD::printF("%");
}

// Экран настройки порога ночного режима.
void drawBrightThresholdScreen(const ClockSettingsView& view) {
  LCD::setCursor(0, 0);
  drawNightModeLabel(true);
  LCD::setCursor(0, 1);
  LCD::printInt(view.brightThresholdDraft);
}

// Экран коррекции температуры: «+0.9 °C».
void drawTemperatureOffsetScreen(const ClockSettingsView& view) {
  LCD::setCursor(0, 0);
  LCD::printF("KOPPEK");
  LCD::write(RUS::TS);
  LCD::write(RUS::I);
  LCD::write(RUS::YA);
  LCD::printF(" TEM");
  LCD::write(RUS::P);
  LCD::printF("EPAT.:");
  LCD::setCursor(0, 1);
  const bool isNegative = view.tempOffsetDraft < 0;
  const int magnitude = isNegative ? -view.tempOffsetDraft : view.tempOffsetDraft;
  if (isNegative) {
    LCD::printF("-");
  } else {
    LCD::printF("+");
  }
  LCD::printInt(magnitude / 10);
  LCD::printF(".");
  LCD::printInt(magnitude % 10);
  LCD::printF(" ");
  LCD::write(LCD_DEGREE_CHAR);
  LCD::printF("C");
}

// Экран настройки высоты над уровнем моря.
void drawAltitudeScreen(const ClockSettingsView& view) {
  LCD::setCursor(0, 0);
  drawAltitudeLabel(true);
  LCD::setCursor(0, 1);
  LCD::printInt(view.altitudeDraft);
  LCD::printF(" M");
}

}  // namespace ClockSettingsScreens
