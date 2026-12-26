#include "ui/clock_settings/clock_settings.h"

#include <Arduino.h>

#include "config.h"
#include "display/backlight/backlight.h"
#include "display/clock_settings_menu/clock_settings_menu.h"
#include "drivers/bme280/bme280.h"
#include "drivers/button/button_action.h"
#include "drivers/mhz19/mhz19.h"
#include "drivers/photo_resist/photo_resist.h"
#include "logic/led_controller/led_controller.h"
#include "logic/rain_forecast/rain_forecast.h"
#include "storage/eeprom2/eeprom2.h"
#include "ui/time_set/time_set.h"

namespace ClockSettings {

static uint16_t s_maxOnData = DEFAULT_MAX_ONDATA;
static uint16_t s_visibleData = DEFAULT_VIS_ONDATA;
static uint16_t s_brightThresholdDraft = PHOTO_RESIST_THRESHOLD;
static int8_t s_tempOffsetDraft = TEMP_OFFSET_DEFAULT;
static int s_altitudeDraft = ALTITUDE_DEFAULT;
static UI::MainDisplayMode s_mainDisplayMode = UI::MainDisplayMode::Time;
static bool s_isBigDigitsEnabled = false;
static UI::MenuMode s_menuItem = UI::MenuMode::LedBrightDay;  // выбранный пункт меню
static LEDController::LEDBindMode s_ledItem = LEDController::LEDBindMode::CO2;  // выбранный режим светодиода
static uint8_t s_graphVisibilityIndex = 0;
static unsigned long s_lastEventMs = 0;
static uint8_t s_ledDayBrightnessOriginal = 0;
static uint8_t s_ledNightBrightnessOriginal = 0;
static uint8_t s_lcdDayBrightnessOriginal = 0;
static uint8_t s_lcdNightBrightnessOriginal = 0;
static uint16_t s_brightThresholdOriginal = PHOTO_RESIST_THRESHOLD;
static bool s_isResetToDefaultsConfirmed = false;  // выбор «ДА» на экране подтверждения сброса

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

// === ОТРИСОВКА: делегирование в display/clock_settings_menu ===

/// Собирает снимок состояния настроек для модуля отрисовки.
static ClockSettingsMenu::ClockSettingsView makeView() {
  ClockSettingsMenu::ClockSettingsView view = {};
  view.menuItem = s_menuItem;
  view.ledItem = s_ledItem;
  view.graphVisibilityIndex = s_graphVisibilityIndex;
  view.visibleData = s_visibleData;
  view.brightThresholdDraft = s_brightThresholdDraft;
  view.tempOffsetDraft = s_tempOffsetDraft;
  view.altitudeDraft = s_altitudeDraft;
  view.isResetYes = s_isResetToDefaultsConfirmed;
  return view;
}

void initClockSettings() {
  const Eeprom2::Settings saved = Eeprom2::loadEeprom();
  if (!saved.isValid) {
    return;
  }

  if (saved.isTempOffsetStored) {
    BME280::setTempOffset(saved.tempOffset);
  }

  if (saved.isAltitudeStored) {
    RainForecast::setAltitude(saved.altitude);
  }

  s_maxOnData = saved.maxOnData;
  s_visibleData = saved.visibleData;
  PhotoResist::setThreshold(saved.brightThreshold);
  s_brightThresholdDraft = PhotoResist::getThreshold();
  s_mainDisplayMode = static_cast<UI::MainDisplayMode>(saved.mainDisplayMode);
  s_isBigDigitsEnabled = saved.isBigDigits;
  LEDController::setBrightness(saved.ledBrightDay, false);
  LEDController::setBrightness(saved.ledBrightNight, true);
  Backlight::set(saved.lcdBrightDay, false);
  Backlight::set(saved.lcdBrightNight, true);
  LEDController::setMode(static_cast<LEDController::LEDBindMode>(saved.ledType));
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
  Eeprom2::saveBigDigits(s_isBigDigitsEnabled);
}

void saveClockSettings() {
  BME280::setTempOffset(s_tempOffsetDraft);
  Eeprom2::Settings out = {};
  out.isValid = true;
  out.isTempOffsetStored = true;
  out.isAltitudeStored = true;
  out.isBrightModesStored = true;
  out.isBrightThresholdStored = true;
  out.tempOffset = BME280::getTempOffset();
  out.maxOnData = s_maxOnData;
  out.visibleData = s_visibleData;
  out.mainDisplayMode = static_cast<uint8_t>(s_mainDisplayMode);
  out.isBigDigits = s_isBigDigitsEnabled;
  out.ledBrightDay = LEDController::getBrightness(false);
  out.ledBrightNight = LEDController::getBrightness(true);
  out.lcdBrightDay = Backlight::get(false);
  out.lcdBrightNight = Backlight::get(true);
  out.ledType = static_cast<uint8_t>(LEDController::getMode());
  PhotoResist::setThreshold(s_brightThresholdDraft);
  RainForecast::setAltitude(s_altitudeDraft);
  out.altitude = RainForecast::getAltitude();
  out.brightThreshold = s_brightThresholdDraft;
  Eeprom2::saveEeprom(out);
}

/// Возвращает все настройки к значениям по умолчанию (черновики, драйверы, режимы).
static void applyDefaultSettings() {
  s_maxOnData = DEFAULT_MAX_ONDATA;
  s_visibleData = DEFAULT_VIS_ONDATA;
  s_mainDisplayMode = UI::MainDisplayMode::Time;
  s_isBigDigitsEnabled = false;
  s_tempOffsetDraft = TEMP_OFFSET_DEFAULT;
  s_altitudeDraft = ALTITUDE_DEFAULT;
  s_brightThresholdDraft = PHOTO_RESIST_THRESHOLD;
  PhotoResist::setThreshold(s_brightThresholdDraft);
  LEDController::setBrightness(BRIGHT_DAY_DEFAULT, false);
  LEDController::setBrightness(LED_BRIGHT_NIGHT_DEFAULT, true);
  LEDController::setMode(LEDController::LEDBindMode::CO2);
  Backlight::set(BRIGHT_DAY_DEFAULT, false);
  Backlight::set(LCD_BRIGHT_NIGHT_DEFAULT, true);
}

void openMenu() {
  s_menuItem = UI::MenuMode::LedBrightDay;
  s_brightThresholdDraft = PhotoResist::getThreshold();
  s_ledDayBrightnessOriginal = LEDController::getBrightness(false);
  s_ledNightBrightnessOriginal = LEDController::getBrightness(true);
  s_lcdDayBrightnessOriginal = Backlight::get(false);
  s_lcdNightBrightnessOriginal = Backlight::get(true);
  s_brightThresholdOriginal = s_brightThresholdDraft;
  s_tempOffsetDraft = BME280::getTempOffset();
  s_altitudeDraft = RainForecast::getAltitude();
  s_isResetToDefaultsConfirmed = false;
  s_lastEventMs = millis();
}

bool updateClockSettings(UI::Mode& mode) {
  const bool isSettingsMode = mode == UI::Mode::Menu || mode == UI::Mode::LED_Mode || mode == UI::Mode::Brightness ||
                              mode == UI::Mode::BrightThreshold || mode == UI::Mode::TemperatureOffset ||
                              mode == UI::Mode::Altitude || mode == UI::Mode::GraphVisibility ||
                              mode == UI::Mode::ResetSettings;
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
                              mode == UI::Mode::Altitude || mode == UI::Mode::GraphVisibility ||
                              mode == UI::Mode::ResetSettings;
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

    if (mode == UI::Mode::ResetSettings) {
      // Клики кнопки переключают выбор ДА/НЕТ; подтверждение — только через СОХРАНИТЬ.
      s_isResetToDefaultsConfirmed = !s_isResetToDefaultsConfirmed;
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
  case UI::Mode::ResetSettings:
    // Из экрана подтверждения — в меню на пункт СОХРАНИТЬ; сброс произойдёт при сохранении.
    mode = UI::Mode::Menu;
    s_menuItem = UI::MenuMode::Save;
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
      s_isResetToDefaultsConfirmed = false;
      mode = UI::Mode::Clock;
    }
    if (s_menuItem == UI::MenuMode::Save) {
      if (s_isResetToDefaultsConfirmed) {
        applyDefaultSettings();
      }
      s_isResetToDefaultsConfirmed = false;
      saveClockSettings();
    }
    if (s_menuItem == UI::MenuMode::ResetSettings) {
      s_isResetToDefaultsConfirmed = false;
      mode = UI::Mode::ResetSettings;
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

/// Возвращает идентификатор содержимого экрана (пункт меню/значение) для отслеживания смены экрана.
static uint8_t getScreenItem(UI::Mode mode, const ClockSettingsMenu::ClockSettingsView& view) {
  uint8_t item = static_cast<uint8_t>(view.menuItem);
  switch (mode) {
  case UI::Mode::Menu:
    if (view.menuItem == UI::MenuMode::BrightThreshold) {
      item = static_cast<uint8_t>(view.brightThresholdDraft);
    } else if (view.menuItem == UI::MenuMode::TemperatureOffset) {
      item = static_cast<uint8_t>(view.tempOffsetDraft);
    } else if (view.menuItem == UI::MenuMode::Altitude) {
      item = static_cast<uint8_t>(view.altitudeDraft / ALTITUDE_STEP);
    }
    break;
  case UI::Mode::LED_Mode:
    item = static_cast<uint8_t>(view.ledItem);
    break;
  case UI::Mode::Brightness:
    item = getBrightnessValue();
    break;
  case UI::Mode::BrightThreshold:
    item = static_cast<uint8_t>(view.brightThresholdDraft);
    break;
  case UI::Mode::TemperatureOffset:
    item = static_cast<uint8_t>(view.tempOffsetDraft);
    break;
  case UI::Mode::Altitude:
    item = static_cast<uint8_t>(view.altitudeDraft / ALTITUDE_STEP);
    break;
  case UI::Mode::GraphVisibility:
    item = view.graphVisibilityIndex;
    break;
  case UI::Mode::ResetSettings:
    item = view.isResetYes ? 1U : 0U;
    break;
  default:
    break;
  }
  return item;
}

void draw(UI::Mode mode) {
  const ClockSettingsMenu::ClockSettingsView view = makeView();
  const uint8_t screenItem = getScreenItem(mode, view);
  ClockSettingsMenu::beginFrame(mode, screenItem, view);
  switch (mode) {
  case UI::Mode::Menu:
    ClockSettingsMenu::drawMenuScreen(view);
    break;
  case UI::Mode::GraphVisibility:
    ClockSettingsMenu::drawGraphVisibility(view);
    break;
  case UI::Mode::ResetSettings:
    ClockSettingsMenu::drawResetConfirm(view);
    break;
  case UI::Mode::LED_Mode:
    ClockSettingsMenu::drawLedModeScreen(view);
    break;
  case UI::Mode::Brightness:
    ClockSettingsMenu::drawBrightnessScreen(view);
    break;
  case UI::Mode::BrightThreshold:
    ClockSettingsMenu::drawBrightThresholdScreen(view);
    break;
  case UI::Mode::TemperatureOffset:
    ClockSettingsMenu::drawTemperatureOffsetScreen(view);
    break;
  case UI::Mode::Altitude:
    ClockSettingsMenu::drawAltitudeScreen(view);
    break;
  default:
    break;
  }
}

}  // namespace ClockSettings
