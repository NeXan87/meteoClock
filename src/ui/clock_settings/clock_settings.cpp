#include "ui/clock_settings/clock_settings.h"

#include <Arduino.h>
#include <EEPROM.h>

#include "config.h"
#include "display/backlight/backlight.h"
#include "display/rus_chars/rus_chars.h"
#include "drivers/bme280/bme280.h"
#include "drivers/button/button_action.h"
#include "drivers/lcd/lcd.h"
#include "drivers/mhz19/mhz19.h"
#include "drivers/photo_resist/photo_resist.h"
#include "logic/led_controller/led_controller.h"
#include "logic/rain_forecast/rain_forecast.h"
#include "ui/time_set/time_set.h"

namespace ClockSettings {

static uint16_t s_maxOnData = DEFAULT_MAX_ONDATA;
static uint16_t s_visibleData = DEFAULT_VIS_ONDATA;
static uint16_t s_brightThresholdDraft = PHOTO_RESIST_THRESHOLD;
static int8_t s_tempOffsetDraft = TEMP_OFFSET_DEFAULT;
static int s_altitudeDraft = ALTITUDE_DEFAULT;
static UI::MainDisplayMode s_mainDisplayMode = UI::MainDisplayMode::Time;
static bool s_isBigDigitsEnabled = false;
static UI::MenuMode s_menuItem = UI::MenuMode::LedBrightDay;                    // выбранный пункт меню
static LEDController::LEDBindMode s_ledItem = LEDController::LEDBindMode::CO2;  // выбранный режим светодиода
static uint8_t s_graphVisibilityIndex = 0;
static UI::Mode s_previousMode = UI::Mode::Menu;
static uint8_t s_previousItem = 0xFF;  // пункт/уровень на экране при последней очистке; 0xFF — заведомо не совпадает
static bool s_isPreviousGraphVisible = false;
static unsigned long s_lastEventMs = 0;
static uint8_t s_ledDayBrightnessOriginal = 0;
static uint8_t s_ledNightBrightnessOriginal = 0;
static uint8_t s_lcdDayBrightnessOriginal = 0;
static uint8_t s_lcdNightBrightnessOriginal = 0;
static uint16_t s_brightThresholdOriginal = PHOTO_RESIST_THRESHOLD;

static bool isNightBrightnessItem() {
  return s_menuItem == UI::MenuMode::LedBrightNight || s_menuItem == UI::MenuMode::LcdBrightNight;
}

static bool isLedBrightnessItem() {
  return s_menuItem == UI::MenuMode::LedBrightDay || s_menuItem == UI::MenuMode::LedBrightNight;
}

static uint8_t getBrightnessValue() {
  const bool isNight = isNightBrightnessItem();
  return isLedBrightnessItem() ? LEDController::getBrightness(isNight) : Backlight::get(isNight);
}

static void restorePreviewSettings() {
  LEDController::setBrightness(s_ledDayBrightnessOriginal, false);
  LEDController::setBrightness(s_ledNightBrightnessOriginal, true);
  Backlight::set(s_lcdDayBrightnessOriginal, false);
  Backlight::set(s_lcdNightBrightnessOriginal, true);
  PhotoResist::setThreshold(s_brightThresholdOriginal);
  s_brightThresholdDraft = s_brightThresholdOriginal;
}

static void drawLedName() {
  LCD::printF("CBETO");
  LCD::write(RUS::D);
  LCD::write(RUS::I);
  LCD::printF("O");
  LCD::write(RUS::D);
}

static void drawLedMode() {
  LCD::printF("PE");
  LCD::write(RUS::ZH);
  LCD::write(RUS::I);
  LCD::printF("M ");
  drawLedName();
  LCD::printF("A");
}

static void drawLcdBrightness() {
  LCD::write(RUS::YA);
  LCD::printF("PK.");
  LCD::write(RUS::E);
  LCD::printF("KPAHA");
}

static void drawAltitudeLabel(bool isWithColon) {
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

static void drawLedBrightness() {
  LCD::write(RUS::YA);
  LCD::printF("PK.");
  drawLedName();
  LCD::printF("A");
}

static void drawNightModeLabel(bool isWithColon) {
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

static void drawDayNightLabel() {
  if (isNightBrightnessItem()) {
    LCD::printF("HO");
    LCD::write(RUS::CH);
    LCD::write(RUS::sft);
  } else {
    LCD::write(RUS::D);
    LCD::printF("EH");
    LCD::write(RUS::sft);
  }
}

/// Возвращает пункт/уровень, отображаемый на текущем сервисном экране, для отслеживания смены содержимого.
static uint8_t currentScreenItem(UI::Mode mode) {
  uint8_t item = 0;
  switch (mode) {
  case UI::Mode::Menu:
    item = static_cast<uint8_t>(s_menuItem);
    if (s_menuItem == UI::MenuMode::BrightThreshold) {
      item = static_cast<uint8_t>(s_brightThresholdDraft);
    } else if (s_menuItem == UI::MenuMode::TemperatureOffset) {
      item = static_cast<uint8_t>(s_tempOffsetDraft);
    } else if (s_menuItem == UI::MenuMode::Altitude) {
      item = static_cast<uint8_t>(s_altitudeDraft / ALTITUDE_STEP);
    }
    break;
  case UI::Mode::LED_Mode:
    item = static_cast<uint8_t>(s_ledItem);
    break;
  case UI::Mode::Brightness:
    item = getBrightnessValue();
    break;
  case UI::Mode::BrightThreshold:
    item = static_cast<uint8_t>(s_brightThresholdDraft);
    break;
  case UI::Mode::TemperatureOffset:
    item = static_cast<uint8_t>(s_tempOffsetDraft);
    break;
  case UI::Mode::Altitude:
    item = static_cast<uint8_t>(s_altitudeDraft / ALTITUDE_STEP);
    break;
  case UI::Mode::GraphVisibility:
    item = s_graphVisibilityIndex;
    break;
  default:
    break;
  }
  return item;
}

static void drawGraphVisibility() {
  const UI::MenuMode graphItem =
      static_cast<UI::MenuMode>(static_cast<uint8_t>(UI::MenuMode::GraphCO2Hour) + s_graphVisibilityIndex);

  LCD::setCursor(0, 0);
  LCD::write(RUS::G);
  LCD::printF("PA");
  LCD::write(RUS::F);
  LCD::write(RUS::I);
  LCD::printF("K: ");
  if (graphItem <= UI::MenuMode::GraphCO2Day) {
    LCD::printF("CO2");
  } else if (graphItem <= UI::MenuMode::GraphHumDay) {
    LCD::printF("B");
    LCD::write(RUS::L);
    LCD::printF("A");
    LCD::write(RUS::ZH);
    LCD::printF("H.");
  } else if (graphItem <= UI::MenuMode::GraphTempDay) {
    LCD::printF("TEM");
    LCD::write(RUS::P);
    LCD::printF(".");
  } else if (graphItem == UI::MenuMode::GraphRainDay) {
    LCD::printF("OCA");
    LCD::write(RUS::D);
    LCD::printF("K");
    LCD::write(RUS::I);
  } else {
    LCD::write(RUS::D);
    LCD::printF("AB");
    LCD::write(RUS::L);
    LCD::printF(".");
  }
  LCD::printF(" ");
  const bool isHourVisibilityItem =
      s_graphVisibilityIndex < static_cast<uint8_t>(UI::MenuMode::GraphRainDay) && (s_graphVisibilityIndex & 1U) == 0U;
  if (isHourVisibilityItem) {
    LCD::write(RUS::CH);
    LCD::printF("AC");
  } else {
    LCD::write(RUS::D);
    LCD::printF("EH");
    LCD::write(RUS::sft);
  }

  LCD::setCursor(0, 1);
  LCD::printF("B");
  LCD::write(RUS::I);
  LCD::write(RUS::D);
  LCD::write(RUS::I);
  LCD::printF("MOCT");
  LCD::write(RUS::sft);
  LCD::printF(": ");
  if ((getVisibleData() & (1U << s_graphVisibilityIndex)) != 0U) {
    LCD::printF("BK");
    LCD::write(RUS::L);
  } else {
    LCD::printF("OTK");
    LCD::write(RUS::L);
  }
}

static void drawMenu(UI::Mode mode) {
  const uint8_t currentItem = currentScreenItem(mode);
  const bool isGraphMenuItem = s_menuItem >= UI::MenuMode::GraphCO2Hour && s_menuItem <= UI::MenuMode::GraphRainDay;
  const bool isGraphEditor = mode == UI::Mode::GraphVisibility;
  uint8_t graphIndex = 0;
  if (isGraphEditor) {
    graphIndex = s_graphVisibilityIndex;
  } else if (isGraphMenuItem) {
    graphIndex = static_cast<uint8_t>(s_menuItem) - static_cast<uint8_t>(UI::MenuMode::GraphCO2Hour);
  }
  const bool isGraphItem = (mode == UI::Mode::Menu && isGraphMenuItem) || isGraphEditor;
  bool isGraphVisible = false;
  if (isGraphItem) {
    isGraphVisible = (getVisibleData() & (1U << graphIndex)) != 0U;
  }
  const bool isScreenChanged = s_previousMode != mode || s_previousItem != currentItem ||
                               (isGraphItem && s_isPreviousGraphVisible != isGraphVisible);
  if (isScreenChanged) {
    LCD::clear();
    s_previousItem = currentItem;
    s_previousMode = mode;
    s_isPreviousGraphVisible = isGraphVisible;
  }

  if (mode == UI::Mode::Menu) {
    LCD::setCursor(0, 0);
    LCD::printF("HACTPO");
    LCD::write(RUS::J);
    LCD::printF("K");
    LCD::write(RUS::I);
    if (isGraphItem) {
      LCD::printF(" ");
    } else {
      LCD::printF(":");
    }

    LCD::setCursor(0, 1);
    switch (s_menuItem) {
    case UI::MenuMode::Save:
      LCD::printF("COXPAH");
      LCD::write(RUS::I);
      LCD::printF("T");
      LCD::write(RUS::sft);
      break;
    case UI::MenuMode::Exit:
      LCD::printF("B");
      LCD::write(RUS::Y);
      LCD::printF("XO");
      LCD::write(RUS::D);
      break;
    case UI::MenuMode::LedBrightDay:
    case UI::MenuMode::LedBrightNight:
      drawLedBrightness();
      LCD::printF(": ");
      drawDayNightLabel();
      break;
    case UI::MenuMode::LcdBrightDay:
    case UI::MenuMode::LcdBrightNight:
      drawLcdBrightness();
      LCD::printF(": ");
      drawDayNightLabel();
      break;
    case UI::MenuMode::LedMode:
      drawLedMode();
      break;
    case UI::MenuMode::BrightThreshold:
      drawNightModeLabel(false);
      break;
    case UI::MenuMode::TimeDate:
      LCD::printF("BPEM");
      LCD::write(RUS::YA);
      LCD::printF(" / ");
      LCD::write(RUS::D);
      LCD::printF("ATA");
      break;
    case UI::MenuMode::Altitude:
      drawAltitudeLabel(false);
      break;
    case UI::MenuMode::TemperatureOffset:
      LCD::printF("KOPPEK");
      LCD::write(RUS::TS);
      LCD::write(RUS::I);
      LCD::write(RUS::YA);
      LCD::printF(" TEM");
      LCD::write(RUS::P);
      LCD::printF("EPAT.");
      break;
    default:
      break;
    }

    if (isGraphItem) {
      const UI::MenuMode graphItem =
          static_cast<UI::MenuMode>(static_cast<uint8_t>(UI::MenuMode::GraphCO2Hour) + graphIndex);
      const bool isCo2Graph = graphItem >= UI::MenuMode::GraphCO2Hour && graphItem <= UI::MenuMode::GraphCO2Day;
      const bool isHumGraph = graphItem >= UI::MenuMode::GraphHumHour && graphItem <= UI::MenuMode::GraphHumDay;
      const bool isTempGraph = graphItem >= UI::MenuMode::GraphTempHour && graphItem <= UI::MenuMode::GraphTempDay;
      const bool isPressGraph = graphItem >= UI::MenuMode::GraphPressHour && graphItem <= UI::MenuMode::GraphPressDay;
      const bool isRainGraph = graphItem == UI::MenuMode::GraphRainDay;
      const bool isHourGraph = !isRainGraph && (graphIndex & 1U) == 0U;

      LCD::setCursor(10, 0);
      LCD::write(RUS::G);
      LCD::printF("PA");
      LCD::write(RUS::F);
      LCD::write(RUS::I);
      LCD::printF("KOB:");

      LCD::setCursor(0, 1);
      if (isCo2Graph) {
        LCD::printF("CO2,ppm");
      }
      if (isHumGraph) {
        LCD::printF("B");
        LCD::write(RUS::L);
        LCD::printF(",% ");
      }
      if (isTempGraph) {
        LCD::printF("t,");
        LCD::write(LCD_DEGREE_CHAR);
        LCD::printF("C");
      }
      if (isPressGraph) {
        LCD::printF("p,mmPT ");
      }
      if (isRainGraph) {
        LCD::printF("OCA");
        LCD::write(RUS::D);
        LCD::printF("K");
        LCD::write(RUS::I);
        LCD::printF(",%");
      }

      if (isHourGraph) {
        LCD::setCursor(9, 1);
        LCD::write(RUS::CH);
        LCD::printF("AC");
      } else {
        LCD::setCursor(9, 1);
        LCD::write(RUS::D);
        LCD::printF("EH");
        LCD::write(RUS::sft);
      }
    }
  }

  if (isGraphEditor) {
    drawGraphVisibility();
  }

  if (mode == UI::Mode::LED_Mode) {
    LCD::setCursor(0, 0);
    drawLedMode();
    LCD::printF(":");
    LCD::setCursor(0, 1);
    switch (s_ledItem) {
    case LEDController::LEDBindMode::CO2:
      LCD::printF("CO2   ");
      break;
    case LEDController::LEDBindMode::Humidity:
      LCD::printF("B");
      LCD::write(RUS::L);
      LCD::printF("A");
      LCD::write(RUS::ZH);
      LCD::printF("HOCT");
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
      LCD::printF("OCA");
      LCD::write(RUS::D);
      LCD::printF("K");
      LCD::write(RUS::I);
      break;
    default:
      break;
    }
  }

  if (mode == UI::Mode::Brightness) {
    LCD::setCursor(0, 0);
    if (isLedBrightnessItem()) {
      drawLedBrightness();
    } else {
      drawLcdBrightness();
    }
    LCD::printF(":");
    drawDayNightLabel();
    LCD::setCursor(0, 1);
    LCD::printInt(static_cast<long>(getBrightnessValue()));
    LCD::printF("%");
  }

  if (mode == UI::Mode::BrightThreshold) {
    LCD::setCursor(0, 0);
    drawNightModeLabel(true);
    LCD::setCursor(0, 1);
    LCD::printInt(s_brightThresholdDraft);
  }

  if (mode == UI::Mode::TemperatureOffset) {
    LCD::setCursor(0, 0);
    LCD::printF("KOPPEK");
    LCD::write(RUS::TS);
    LCD::write(RUS::I);
    LCD::write(RUS::YA);
    LCD::printF(" TEM");
    LCD::write(RUS::P);
    LCD::printF("EPAT.:");
    LCD::setCursor(0, 1);
    const int magnitude = s_tempOffsetDraft < 0 ? -s_tempOffsetDraft : s_tempOffsetDraft;
    if (s_tempOffsetDraft < 0) {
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

  if (mode == UI::Mode::Altitude) {
    LCD::setCursor(0, 0);
    drawAltitudeLabel(true);
    LCD::setCursor(0, 1);
    LCD::printInt(s_altitudeDraft);
    LCD::printF(" M");
  }
}

void initClockSettings() {
  if (EEPROM.read(EEPROM_MAGIC_ADDR) != EEPROM_MAGIC_VALUE) {
    return;
  }

  if (EEPROM.read(EEPROM_TEMP_OFFSET_MAGIC_ADDR) == EEPROM_MAGIC_VALUE) {
    const int offset = static_cast<int>(EEPROM.read(EEPROM_TEMP_OFFSET_ADDR)) + TEMP_OFFSET_MIN;
    if (offset >= TEMP_OFFSET_MIN && offset <= TEMP_OFFSET_MAX && offset % TEMP_OFFSET_STEP == 0) {
      BME280::setTempOffset(static_cast<int8_t>(offset));
    }
  }

  if (EEPROM.read(EEPROM_ALTITUDE_MAGIC_ADDR) == EEPROM_MAGIC_VALUE) {
    const int altitude = static_cast<int>(EEPROM.read(EEPROM_ALTITUDE_ADDR)) * ALTITUDE_STEP;
    if (altitude >= ALTITUDE_MIN && altitude <= ALTITUDE_MAX) {
      RainForecast::setAltitude(altitude);
    }
  }

  s_maxOnData =
      static_cast<uint16_t>(EEPROM.read(EEPROM_MAX_ONDATA_ADDR) | (EEPROM.read(EEPROM_MAX_ONDATA_ADDR + 1) << 8));
  s_visibleData =
      static_cast<uint16_t>(EEPROM.read(EEPROM_VIS_ONDATA_ADDR) | (EEPROM.read(EEPROM_VIS_ONDATA_ADDR + 1) << 8));
  const uint16_t brightThreshold = static_cast<uint16_t>(EEPROM.read(EEPROM_PHOTO_RESIST_THRESHOLD_ADDR) |
                                                         (EEPROM.read(EEPROM_PHOTO_RESIST_THRESHOLD_ADDR + 1) << 8));
  const bool isStoredThresholdValid = EEPROM.read(EEPROM_PHOTO_RESIST_THRESHOLD_MAGIC_ADDR) == EEPROM_MAGIC_VALUE &&
                                      brightThreshold >= PHOTO_RESIST_THRESHOLD_MIN &&
                                      brightThreshold <= PHOTO_RESIST_THRESHOLD_MAX;
  PhotoResist::setThreshold(isStoredThresholdValid ? brightThreshold : PHOTO_RESIST_THRESHOLD);
  s_brightThresholdDraft = PhotoResist::getThreshold();
  s_mainDisplayMode = static_cast<UI::MainDisplayMode>(EEPROM.read(EEPROM_MAIN_DISPLAY_ADDR));
  s_isBigDigitsEnabled = EEPROM.read(EEPROM_BIGDIG_ADDR) != 0U;
  if (EEPROM.read(EEPROM_BRIGHT_MODES_MAGIC_ADDR) == EEPROM_MAGIC_VALUE) {
    LEDController::setBrightness(EEPROM.read(EEPROM_LED_DAY_BRIGHT_ADDR), false);
    LEDController::setBrightness(EEPROM.read(EEPROM_LED_NIGHT_BRIGHT_ADDR), true);
    Backlight::set(EEPROM.read(EEPROM_LCD_DAY_BRIGHT_ADDR), false);
    Backlight::set(EEPROM.read(EEPROM_LCD_NIGHT_BRIGHT_ADDR), true);
  } else {
    const uint8_t led = EEPROM.read(EEPROM_LED_BRIGHT_ADDR);
    const uint8_t lcd = EEPROM.read(EEPROM_LCD_BRIGHT_ADDR);
    const uint8_t ledPercent = static_cast<uint8_t>(led * BRIGHT_PERCENT_STEP * 2);
    const uint8_t lcdPercent = static_cast<uint8_t>(lcd * BRIGHT_PERCENT_STEP * 2);
    LEDController::setBrightness(led <= 10 ? ledPercent : BRIGHT_DAY_DEFAULT, false);
    LEDController::setBrightness(led <= 10 ? ledPercent : LED_BRIGHT_NIGHT_DEFAULT, true);
    Backlight::set(lcd <= 10 ? lcdPercent : BRIGHT_DAY_DEFAULT, false);
    Backlight::set(lcd <= 10 ? lcdPercent : LCD_BRIGHT_NIGHT_DEFAULT, true);
  }
  LEDController::setMode(static_cast<LEDController::LEDBindMode>(EEPROM.read(EEPROM_LED_TYPE_ADDR)));
}

uint16_t getMaxOnData() {
  return s_maxOnData;
}

uint16_t getVisibleData() {
  return s_visibleData;
}

UI::MainDisplayMode getMainDisplayMode() {
  return s_mainDisplayMode;
}

bool isBigDigitsEnabled() {
  return s_isBigDigitsEnabled;
}

void setMainDisplayMode(UI::MainDisplayMode mode) {
  s_mainDisplayMode = mode;
}

void toggleGraphVisibility(uint8_t index) {
  s_visibleData ^= static_cast<uint16_t>(1U << index);
}

void toggleGraphScale(uint8_t index) {
  s_maxOnData ^= static_cast<uint16_t>(1U << index);
}

void toggleBigDigits() {
  s_isBigDigitsEnabled = !s_isBigDigitsEnabled;
  EEPROM.write(EEPROM_BIGDIG_ADDR, static_cast<uint8_t>(s_isBigDigitsEnabled));
  EEPROM.write(EEPROM_MAGIC_ADDR, EEPROM_MAGIC_VALUE);
}

void saveClockSettings() {
  BME280::setTempOffset(s_tempOffsetDraft);
  const int8_t tempOffset = BME280::getTempOffset();
  EEPROM.update(EEPROM_TEMP_OFFSET_ADDR, static_cast<uint8_t>(tempOffset - TEMP_OFFSET_MIN));
  EEPROM.update(EEPROM_TEMP_OFFSET_MAGIC_ADDR, EEPROM_MAGIC_VALUE);
  EEPROM.write(EEPROM_MAX_ONDATA_ADDR, static_cast<uint8_t>(s_maxOnData & 255U));
  EEPROM.write(EEPROM_MAX_ONDATA_ADDR + 1, static_cast<uint8_t>((s_maxOnData >> 8) & 255U));
  EEPROM.write(EEPROM_VIS_ONDATA_ADDR, static_cast<uint8_t>(s_visibleData & 255U));
  EEPROM.write(EEPROM_VIS_ONDATA_ADDR + 1, static_cast<uint8_t>((s_visibleData >> 8) & 255U));
  EEPROM.write(EEPROM_MAIN_DISPLAY_ADDR, static_cast<uint8_t>(s_mainDisplayMode));
  EEPROM.write(EEPROM_BIGDIG_ADDR, static_cast<uint8_t>(s_isBigDigitsEnabled));
  EEPROM.write(EEPROM_LED_DAY_BRIGHT_ADDR, LEDController::getBrightness(false));
  EEPROM.write(EEPROM_LED_NIGHT_BRIGHT_ADDR, LEDController::getBrightness(true));
  EEPROM.write(EEPROM_LCD_DAY_BRIGHT_ADDR, Backlight::get(false));
  EEPROM.write(EEPROM_LCD_NIGHT_BRIGHT_ADDR, Backlight::get(true));
  EEPROM.write(EEPROM_BRIGHT_MODES_MAGIC_ADDR, EEPROM_MAGIC_VALUE);
  EEPROM.write(EEPROM_LED_TYPE_ADDR, static_cast<uint8_t>(LEDController::getMode()));
  PhotoResist::setThreshold(s_brightThresholdDraft);
  RainForecast::setAltitude(s_altitudeDraft);
  const int altitude = RainForecast::getAltitude();
  EEPROM.update(EEPROM_ALTITUDE_ADDR, static_cast<uint8_t>(altitude / ALTITUDE_STEP));
  EEPROM.update(EEPROM_ALTITUDE_MAGIC_ADDR, EEPROM_MAGIC_VALUE);
  const uint16_t brightThreshold = s_brightThresholdDraft;
  EEPROM.write(EEPROM_PHOTO_RESIST_THRESHOLD_ADDR, static_cast<uint8_t>(brightThreshold & 255U));
  EEPROM.write(EEPROM_PHOTO_RESIST_THRESHOLD_ADDR + 1, static_cast<uint8_t>((brightThreshold >> 8) & 255U));
  EEPROM.write(EEPROM_PHOTO_RESIST_THRESHOLD_MAGIC_ADDR, EEPROM_MAGIC_VALUE);
  EEPROM.write(EEPROM_MAGIC_ADDR, EEPROM_MAGIC_VALUE);
}

void openMenu() {
  s_menuItem = UI::MenuMode::LedBrightDay;
  s_previousItem = 0xFF;
  s_brightThresholdDraft = PhotoResist::getThreshold();
  s_ledDayBrightnessOriginal = LEDController::getBrightness(false);
  s_ledNightBrightnessOriginal = LEDController::getBrightness(true);
  s_lcdDayBrightnessOriginal = Backlight::get(false);
  s_lcdNightBrightnessOriginal = Backlight::get(true);
  s_brightThresholdOriginal = s_brightThresholdDraft;
  s_tempOffsetDraft = BME280::getTempOffset();
  s_altitudeDraft = RainForecast::getAltitude();
  s_lastEventMs = millis();
}

bool updateClockSettings(UI::Mode& mode) {
  const bool isSettingsMode = mode == UI::Mode::Menu || mode == UI::Mode::LED_Mode || mode == UI::Mode::Brightness ||
                              mode == UI::Mode::BrightThreshold || mode == UI::Mode::TemperatureOffset ||
                              mode == UI::Mode::Altitude || mode == UI::Mode::GraphVisibility;
  if (isSettingsMode && millis() - s_lastEventMs >= MENU_IDLE_TIMEOUT_MS) {
    restorePreviewSettings();
    mode = UI::Mode::Clock;
    return true;
  }
  return false;
}

bool handleEvent(Button::Event event, UI::Mode& mode) {
  if (event == Button::Event::NONE) {
    return false;
  }

  const bool isSettingsMode = mode == UI::Mode::Menu || mode == UI::Mode::LED_Mode || mode == UI::Mode::Brightness ||
                              mode == UI::Mode::BrightThreshold || mode == UI::Mode::TemperatureOffset ||
                              mode == UI::Mode::Altitude || mode == UI::Mode::GraphVisibility;
  if (isSettingsMode) {
    s_lastEventMs = millis();
  }

  const ButtonAction::Direction direction = ButtonAction::getDirection(event);
  const bool isForward = direction == ButtonAction::Direction::FORWARD;
  const bool isBackward = direction == ButtonAction::Direction::BACKWARD;

  if ((isForward || isBackward) && isSettingsMode) {
    if (mode == UI::Mode::Brightness) {
      const uint8_t currentBrightness = getBrightnessValue();
      const uint8_t minimum = isLedBrightnessItem() ? LED_BRIGHT_PERCENT_MIN : LCD_BRIGHT_PERCENT_MIN;
      uint8_t nextBrightness = currentBrightness;
      if (isForward) {
        nextBrightness = currentBrightness >= BRIGHT_PERCENT_MAX
                             ? minimum
                             : static_cast<uint8_t>(currentBrightness + BRIGHT_PERCENT_STEP);
      } else {
        nextBrightness = currentBrightness <= minimum ? BRIGHT_PERCENT_MAX
                                                      : static_cast<uint8_t>(currentBrightness - BRIGHT_PERCENT_STEP);
      }
      const bool isNight = isNightBrightnessItem();
      if (isLedBrightnessItem()) {
        LEDController::setBrightness(nextBrightness, isNight);
      } else {
        Backlight::set(nextBrightness, isNight);
      }
      return true;
    }

    if (mode == UI::Mode::LED_Mode) {
      if (isForward) {
        s_ledItem = static_cast<LEDController::LEDBindMode>(static_cast<uint8_t>(s_ledItem) + 1U);
        if (s_ledItem > LEDController::LEDBindMode::Rain) {
          s_ledItem = LEDController::LEDBindMode::CO2;
        }
      } else {
        s_ledItem = s_ledItem == LEDController::LEDBindMode::CO2
                        ? LEDController::LEDBindMode::Rain
                        : static_cast<LEDController::LEDBindMode>(static_cast<uint8_t>(s_ledItem) - 1U);
      }
      LEDController::setMode(s_ledItem);
      return true;
    }

    if (mode == UI::Mode::BrightThreshold) {
      const uint16_t currentThreshold = s_brightThresholdDraft;
      uint16_t nextThreshold = currentThreshold;
      if (isForward) {
        if (currentThreshold >= PHOTO_RESIST_THRESHOLD_MAX) {
          nextThreshold = PHOTO_RESIST_THRESHOLD_MIN;
        } else if (currentThreshold + PHOTO_RESIST_THRESHOLD_STEP > PHOTO_RESIST_THRESHOLD_MAX) {
          nextThreshold = PHOTO_RESIST_THRESHOLD_MAX;
        } else {
          nextThreshold = static_cast<uint16_t>(currentThreshold + PHOTO_RESIST_THRESHOLD_STEP);
        }
      } else if (currentThreshold <= PHOTO_RESIST_THRESHOLD_MIN) {
        nextThreshold = PHOTO_RESIST_THRESHOLD_MAX;
      } else if (currentThreshold < PHOTO_RESIST_THRESHOLD_MIN + PHOTO_RESIST_THRESHOLD_STEP) {
        nextThreshold = PHOTO_RESIST_THRESHOLD_MIN;
      } else {
        nextThreshold = static_cast<uint16_t>(currentThreshold - PHOTO_RESIST_THRESHOLD_STEP);
      }
      s_brightThresholdDraft = nextThreshold;
      PhotoResist::setThreshold(s_brightThresholdDraft);
      return true;
    }

    if (mode == UI::Mode::TemperatureOffset) {
      if (isForward) {
        s_tempOffsetDraft = static_cast<int8_t>(
            s_tempOffsetDraft >= TEMP_OFFSET_MAX ? TEMP_OFFSET_MIN : s_tempOffsetDraft + TEMP_OFFSET_STEP);
      } else {
        s_tempOffsetDraft = static_cast<int8_t>(
            s_tempOffsetDraft <= TEMP_OFFSET_MIN ? TEMP_OFFSET_MAX : s_tempOffsetDraft - TEMP_OFFSET_STEP);
      }
      return true;
    }

    if (mode == UI::Mode::Altitude) {
      if (isForward) {
        s_altitudeDraft = s_altitudeDraft >= ALTITUDE_MAX ? ALTITUDE_MIN : s_altitudeDraft + ALTITUDE_STEP;
      } else {
        s_altitudeDraft = s_altitudeDraft <= ALTITUDE_MIN ? ALTITUDE_MAX : s_altitudeDraft - ALTITUDE_STEP;
      }
      return true;
    }

    if (mode == UI::Mode::GraphVisibility) {
      toggleGraphVisibility(s_graphVisibilityIndex);
      return true;
    }

    if (mode != UI::Mode::Menu) {
      return false;
    }

    if (isForward) {
      s_menuItem = static_cast<UI::MenuMode>(static_cast<uint8_t>(s_menuItem) + 1U);
      if (s_menuItem > UI::MenuMode::Exit) {
        s_menuItem = UI::MenuMode::LedBrightDay;
      }
    } else {
      s_menuItem = s_menuItem == UI::MenuMode::LedBrightDay
                       ? UI::MenuMode::Exit
                       : static_cast<UI::MenuMode>(static_cast<uint8_t>(s_menuItem) - 1U);
    }
    return true;
  }

  if (event == Button::Event::DOUBLE) {
    if (mode > UI::Mode::Clock && mode <= UI::Mode::GraphRainDay) {
      toggleGraphScale(static_cast<uint8_t>(mode) - static_cast<uint8_t>(UI::Mode::GraphCO2Hour));
      return true;
    }
    if (mode == UI::Mode::Clock) {
      const UI::MainDisplayMode currentDisplayMode = getMainDisplayMode();
      const bool isLastSensorMode = currentDisplayMode >= UI::MainDisplayMode::Humidity;
      UI::MainDisplayMode nextDisplayMode =
          isLastSensorMode ? UI::MainDisplayMode::Time
                           : static_cast<UI::MainDisplayMode>(static_cast<uint8_t>(currentDisplayMode) + 1U);
#if (CO2_SENSOR == 1)
      const int co2Value = MHZ19::getCO2();
#else
      const int co2Value = -1;
#endif
      const bool isCo2Unavailable = co2Value < 0;
      // Пока CO2 недоступен (прогрев или датчика нет), режим CO2 пропускаем, чтобы клик не «терялся».
      while (isCo2Unavailable && nextDisplayMode == UI::MainDisplayMode::CO2) {
        const bool isNextLastSensorMode = nextDisplayMode >= UI::MainDisplayMode::Humidity;
        nextDisplayMode = isNextLastSensorMode
                              ? UI::MainDisplayMode::Time
                              : static_cast<UI::MainDisplayMode>(static_cast<uint8_t>(nextDisplayMode) + 1U);
      }
      setMainDisplayMode(nextDisplayMode);
      return true;
    }
    return false;
  }

  if (event != Button::Event::HOLD) {
    return false;
  }

  if (mode == UI::Mode::Clock) {
    toggleBigDigits();
    return true;
  }

  switch (mode) {
  case UI::Mode::LED_Mode:
  case UI::Mode::Brightness:
  case UI::Mode::BrightThreshold:
  case UI::Mode::TemperatureOffset:
  case UI::Mode::Altitude:
    mode = UI::Mode::Menu;
    s_menuItem = UI::MenuMode::Save;
    break;
  case UI::Mode::GraphVisibility:
    mode = UI::Mode::Menu;
    break;
  case UI::Mode::Menu: {
    const bool isLeaveItem = s_menuItem == UI::MenuMode::Exit || s_menuItem == UI::MenuMode::Save;
    const bool isGraphItem = s_menuItem >= UI::MenuMode::GraphCO2Hour && s_menuItem <= UI::MenuMode::GraphRainDay;
    if (s_menuItem == UI::MenuMode::TimeDate) {
      TimeSet::startTimeSet();
      mode = UI::Mode::TimeSet;
    } else if (isLeaveItem) {
      if (s_menuItem == UI::MenuMode::Exit) {
        restorePreviewSettings();
      }
      mode = UI::Mode::Clock;
    }
    if (s_menuItem == UI::MenuMode::Save) {
      saveClockSettings();
    }
    if (s_menuItem == UI::MenuMode::LedBrightDay || s_menuItem == UI::MenuMode::LedBrightNight ||
        s_menuItem == UI::MenuMode::LcdBrightDay || s_menuItem == UI::MenuMode::LcdBrightNight) {
      mode = UI::Mode::Brightness;
    }
    if (s_menuItem == UI::MenuMode::LedMode) {
      mode = UI::Mode::LED_Mode;
      s_ledItem = LEDController::getMode();
    }
    if (s_menuItem == UI::MenuMode::BrightThreshold) {
      s_brightThresholdDraft = PhotoResist::getThreshold();
      mode = UI::Mode::BrightThreshold;
    }
    if (s_menuItem == UI::MenuMode::TemperatureOffset) {
      mode = UI::Mode::TemperatureOffset;
    }
    if (s_menuItem == UI::MenuMode::Altitude) {
      s_altitudeDraft = RainForecast::getAltitude();
      mode = UI::Mode::Altitude;
    }
    if (isGraphItem) {
      s_graphVisibilityIndex = static_cast<uint8_t>(s_menuItem) - static_cast<uint8_t>(UI::MenuMode::GraphCO2Hour);
      mode = UI::Mode::GraphVisibility;
    }
    if (s_menuItem == UI::MenuMode::Exit) {
      s_menuItem = UI::MenuMode::LedBrightDay;
    }
    break;
  }
  default:
    mode = UI::Mode::Clock;
    break;
  }
  return true;
}

void draw(UI::Mode mode) {
  drawMenu(mode);
}

}  // namespace ClockSettings
