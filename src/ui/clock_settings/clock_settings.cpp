#include "ui/clock_settings/clock_settings.h"

#include <Arduino.h>

#include "config.h"
#include "display/backlight/backlight.h"
#include "display/clock_settings_menu/clock_settings_menu.h"
#include "drivers/button/button_action.h"
#include "drivers/photo_resist/photo_resist.h"
#include "logic/led_controller/led_controller.h"
#include "logic/rain_forecast/rain_forecast.h"
#include "logic/settings_state/settings_state.h"
#include "ui/co2_calibration/co2_calibration.h"
#include "ui/display_mode/display_mode.h"
#include "ui/time_set/time_set.h"
#include "utils/cycle_value/cycle_value.h"

namespace ClockSettings {

static UI::MenuMode s_menuItem = UI::MenuMode::LedBrightDay;                    // выбранный пункт меню
static LEDController::LEDBindMode s_ledItem = LEDController::LEDBindMode::CO2;  // выбранный режим светодиода
static uint8_t s_graphVisibilityIndex = 0;
static unsigned long s_lastEventMs = 0;

/// Снимок настроек на момент входа в экран редактирования: для проверки «были ли изменения».
static struct {
  uint8_t brightness;
  uint16_t brightThreshold;
  int8_t tempOffset;
  int altitude;
  uint16_t visibleData;
} s_entrySnapshot;

static bool isNightBrightnessItem() {
  return s_menuItem == UI::MenuMode::LedBrightNight || s_menuItem == UI::MenuMode::LcdBrightNight;
}

static bool isLedBrightnessItem() {
  return s_menuItem == UI::MenuMode::LedBrightDay || s_menuItem == UI::MenuMode::LedBrightNight;
}

/// Предпросмотр: на экране яркости LED светодиод принудительно горит с
/// редактируемой яркостью (день/ночь); вне этих экранов — штатное поведение.
static void updateLedPreview(const UI::Mode mode) {
  const bool isPreview = mode == UI::Mode::Brightness && isLedBrightnessItem();
  const bool isNight = isNightBrightnessItem();
  LEDController::setPreview(isPreview, isNight);
}

static bool isSettingsMode(UI::Mode mode) {
  return mode == UI::Mode::Menu || mode == UI::Mode::LED_Mode || mode == UI::Mode::Brightness ||
         mode == UI::Mode::BrightThreshold || mode == UI::Mode::TemperatureOffset || mode == UI::Mode::Altitude ||
         mode == UI::Mode::GraphVisibility || mode == UI::Mode::ResetSettings;
}

static uint8_t getBrightnessValue() {
  const bool isNight = isNightBrightnessItem();
  return isLedBrightnessItem() ? LEDController::getBrightness(isNight) : Backlight::get(isNight);
}

static uint8_t getOppositeBrightnessValue() {
  const bool isNight = isNightBrightnessItem();
  return isLedBrightnessItem() ? LEDController::getBrightness(!isNight) : Backlight::get(!isNight);
}

// === ОТРИСОВКА: делегирование в display/clock_settings_menu ===

/// Собирает снимок состояния настроек для модуля отрисовки.
static ClockSettingsMenu::ClockSettingsView makeView() {
  ClockSettingsMenu::ClockSettingsView view = {};
  view.menuItem = s_menuItem;
  view.ledItem = s_ledItem;
  view.graphVisibilityIndex = s_graphVisibilityIndex;
  view.visibleData = SettingsState::getVisibleData();
  view.brightThresholdDraft = SettingsState::getBrightThresholdDraft();
  view.tempOffsetDraft = SettingsState::getTempOffsetDraft();
  view.altitudeDraft = SettingsState::getAltitudeDraft();
  view.isResetYes = SettingsState::isResetToDefaultsConfirmed();
  return view;
}

void openMenu() {
  s_menuItem = UI::MenuMode::LedBrightDay;
  SettingsState::beginPreview();
  s_lastEventMs = millis();
}

bool updateClockSettings(UI::Mode& mode) {
  const bool isSettings = isSettingsMode(mode);
  if (isSettings && millis() - s_lastEventMs >= MENU_IDLE_TIMEOUT_MS) {
    LEDController::setPreview(false, false);
    SettingsState::restorePreviewSettings();
    mode = UI::Mode::Clock;
    return true;
  }
  return false;
}

/// Обрабатывает FORWARD/BACKWARD: изменяет значение активного экрана настроек.
/// Дневная яркость не может быть ниже ночной, ночная — выше дневной.
static void adjustBrightness(const bool isForward) {
  const uint8_t currentBrightness = getBrightnessValue();
  const uint8_t deviceMinimum = isLedBrightnessItem() ? LED_BRIGHT_PERCENT_MIN : LCD_BRIGHT_PERCENT_MIN;
  const uint8_t oppositeBrightness = getOppositeBrightnessValue();
  const bool isNight = isNightBrightnessItem();
  uint8_t lowerLimit = deviceMinimum;
  if (!isNight && oppositeBrightness > deviceMinimum) {
    lowerLimit = oppositeBrightness;  // дневная не ниже ночной
  }
  const uint8_t upperLimit = isNight ? oppositeBrightness : BRIGHT_PERCENT_MAX;
  const uint8_t nextBrightness =
      static_cast<uint8_t>(cycleValue(currentBrightness, lowerLimit, upperLimit, BRIGHT_PERCENT_STEP, isForward));
  if (isLedBrightnessItem()) {
    LEDController::setBrightness(nextBrightness, isNight);
  } else {
    Backlight::set(nextBrightness, isNight);
  }
}

static void cycleLedMode(const bool isForward) {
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
}

static void adjustBrightThreshold(const bool isForward) {
  const uint16_t currentThreshold = SettingsState::getBrightThresholdDraft();
  const uint16_t nextThreshold =
      static_cast<uint16_t>(steppedClampValue(static_cast<int16_t>(currentThreshold), PHOTO_RESIST_THRESHOLD_MIN,
                                              PHOTO_RESIST_THRESHOLD_MAX, PHOTO_RESIST_THRESHOLD_STEP, isForward));
  SettingsState::setBrightThresholdDraft(nextThreshold);
}

static void adjustTempOffset(const bool isForward) {
  const int8_t currentOffset = SettingsState::getTempOffsetDraft();
  if (isForward) {
    SettingsState::setTempOffsetDraft(
        static_cast<int8_t>(currentOffset >= TEMP_OFFSET_MAX ? TEMP_OFFSET_MIN : currentOffset + TEMP_OFFSET_STEP));
  } else {
    SettingsState::setTempOffsetDraft(
        static_cast<int8_t>(currentOffset <= TEMP_OFFSET_MIN ? TEMP_OFFSET_MAX : currentOffset - TEMP_OFFSET_STEP));
  }
}

static void adjustAltitude(const bool isForward) {
  const int currentAltitude = SettingsState::getAltitudeDraft();
  if (isForward) {
    SettingsState::setAltitudeDraft(currentAltitude >= ALTITUDE_MAX ? ALTITUDE_MIN : currentAltitude + ALTITUDE_STEP);
  } else {
    SettingsState::setAltitudeDraft(currentAltitude <= ALTITUDE_MIN ? ALTITUDE_MAX : currentAltitude - ALTITUDE_STEP);
  }
}

static void cycleMenuItem(const bool isForward) {
  const uint8_t nextMenuItem = static_cast<uint8_t>(
      cycleValue(static_cast<uint8_t>(s_menuItem), static_cast<uint8_t>(UI::MenuMode::LedBrightDay),
                 static_cast<uint8_t>(UI::MenuMode::Exit), 1U, isForward));
  s_menuItem = static_cast<UI::MenuMode>(nextMenuItem);
#if (CO2_SENSOR == 0)
  // Без датчика CO2 пункт калибровки пропускается.
  if (s_menuItem == UI::MenuMode::Co2Calibration) {
    s_menuItem = isForward ? UI::MenuMode::ResetSettings : UI::MenuMode::GraphPressDay;
  }
#endif
}

/// @return true, если состояние настроек изменилось.
static bool handleDirectionEvent(const Button::Event event, const UI::Mode mode) {
  const ButtonAction::Direction direction = ButtonAction::getDirection(event);
  const bool isForward = direction == ButtonAction::Direction::FORWARD;
  const bool isBackward = direction == ButtonAction::Direction::BACKWARD;
  const bool isDirection = isForward || isBackward;
  if (!isDirection) {
    return false;
  }

  switch (mode) {
  case UI::Mode::Brightness:
    adjustBrightness(isForward);
    return true;
  case UI::Mode::LED_Mode:
    cycleLedMode(isForward);
    return true;
  case UI::Mode::BrightThreshold:
    adjustBrightThreshold(isForward);
    return true;
  case UI::Mode::TemperatureOffset:
    adjustTempOffset(isForward);
    return true;
  case UI::Mode::Altitude:
    adjustAltitude(isForward);
    return true;
  case UI::Mode::GraphVisibility:
    SettingsState::toggleGraphVisibility(s_graphVisibilityIndex);
    return true;
  case UI::Mode::ResetSettings:
    // Клики кнопки переключают выбор ДА/НЕТ; подтверждение — только через СОХРАНИТЬ.
    {
      const bool isConfirmed = SettingsState::isResetToDefaultsConfirmed();
      SettingsState::setResetToDefaultsConfirmed(!isConfirmed);
      return true;
    }
  case UI::Mode::Menu:
    cycleMenuItem(isForward);
    return true;
  default:
    return false;
  }
}

/// Обрабатывает двойной клик: масштаб графика или смена основного экрана часов.
/// @return true, если состояние изменилось.
static bool handleDoubleEvent(const UI::Mode mode) {
  const bool isGraphMode = mode > UI::Mode::Clock && mode <= UI::Mode::GraphPressDay;
  if (isGraphMode) {
    SettingsState::toggleGraphScale(static_cast<uint8_t>(mode) - static_cast<uint8_t>(UI::Mode::GraphCO2Hour));
    return true;
  }
  if (mode == UI::Mode::Clock) {
    DisplayMode::cycleMainDisplayMode();
    return true;
  }
  return false;
}

/// Запоминает настройки на момент входа в экран редактирования.
static void captureEntrySnapshot() {
  s_entrySnapshot.brightness = getBrightnessValue();
  s_entrySnapshot.brightThreshold = SettingsState::getBrightThresholdDraft();
  s_entrySnapshot.tempOffset = SettingsState::getTempOffsetDraft();
  s_entrySnapshot.altitude = SettingsState::getAltitudeDraft();
  s_entrySnapshot.visibleData = SettingsState::getVisibleData();
}

/// @return true, если с момента входа в экран редактирования значения не менялись.
static bool isDraftUnchanged() {
  return s_entrySnapshot.brightness == getBrightnessValue() &&
         s_entrySnapshot.brightThreshold == SettingsState::getBrightThresholdDraft() &&
         s_entrySnapshot.tempOffset == SettingsState::getTempOffsetDraft() &&
         s_entrySnapshot.altitude == SettingsState::getAltitudeDraft() &&
         s_entrySnapshot.visibleData == SettingsState::getVisibleData();
}

/// Возвращает из экрана настроек в меню: при изменениях — на пункт СОХРАНИТЬ,
/// без изменений — на текущий пункт меню.
static void leaveToMenu(UI::Mode& mode) {
  mode = UI::Mode::Menu;
  if (!isDraftUnchanged()) {
    s_menuItem = UI::MenuMode::Save;
  }
}

void returnToCurrentMenuItem(UI::Mode& mode) {
  mode = UI::Mode::Menu;
}

/// Обрабатывает выбор пункта меню по удержанию: переход на экран настроек или выход.
static void handleMenuEnter(UI::Mode& mode) {
  const bool isLeaveItem = s_menuItem == UI::MenuMode::Exit || s_menuItem == UI::MenuMode::Save;
  const bool isGraphItem = s_menuItem >= UI::MenuMode::GraphCO2Hour && s_menuItem <= UI::MenuMode::GraphPressDay;
  if (s_menuItem == UI::MenuMode::TimeDate) {
    TimeSet::startTimeSet();
    mode = UI::Mode::TimeSet;
  } else if (isLeaveItem) {
    if (s_menuItem == UI::MenuMode::Exit) {
      SettingsState::restorePreviewSettings();
    }
    SettingsState::setResetToDefaultsConfirmed(false);
    mode = UI::Mode::Clock;
  }
  if (s_menuItem == UI::MenuMode::Save) {
    if (SettingsState::isResetToDefaultsConfirmed()) {
      SettingsState::applyDefaultSettings();
    }
    SettingsState::setResetToDefaultsConfirmed(false);
    SettingsState::saveSettings();
  }
  if (s_menuItem == UI::MenuMode::ResetSettings) {
    SettingsState::setResetToDefaultsConfirmed(false);
    mode = UI::Mode::ResetSettings;
  }
#if (CO2_SENSOR == 1)
  if (s_menuItem == UI::MenuMode::Co2Calibration) {
    Co2Calibration::beginConfirm();
    mode = UI::Mode::Co2Calibration;
  }
#endif  // CO2_SENSOR == 1
  const bool isBrightnessItem = s_menuItem == UI::MenuMode::LedBrightDay ||
                                s_menuItem == UI::MenuMode::LedBrightNight ||
                                s_menuItem == UI::MenuMode::LcdBrightDay || s_menuItem == UI::MenuMode::LcdBrightNight;
  if (isBrightnessItem) {
    mode = UI::Mode::Brightness;
  }
  if (s_menuItem == UI::MenuMode::LedMode) {
    mode = UI::Mode::LED_Mode;
    s_ledItem = LEDController::getMode();
  }
  if (s_menuItem == UI::MenuMode::BrightThreshold) {
    const uint16_t threshold = PhotoResist::getThreshold();
    SettingsState::setBrightThresholdDraft(threshold);
    mode = UI::Mode::BrightThreshold;
  }
  if (s_menuItem == UI::MenuMode::TemperatureOffset) {
    mode = UI::Mode::TemperatureOffset;
  }
  if (s_menuItem == UI::MenuMode::Altitude) {
    const int altitude = RainForecast::getAltitude();
    SettingsState::setAltitudeDraft(altitude);
    mode = UI::Mode::Altitude;
  }
  if (isGraphItem) {
    s_graphVisibilityIndex = static_cast<uint8_t>(s_menuItem) - static_cast<uint8_t>(UI::MenuMode::GraphCO2Hour);
    mode = UI::Mode::GraphVisibility;
  }
  if (s_menuItem == UI::MenuMode::Exit) {
    s_menuItem = UI::MenuMode::LedBrightDay;
  }
  captureEntrySnapshot();
}

/// Обрабатывает удержание: возврат из экрана настроек в меню или выбор пункта меню.
/// @return true, если режим или состояние настроек изменились.
static bool handleHoldEvent(UI::Mode& mode) {
  if (mode == UI::Mode::Clock) {
    SettingsState::toggleBigDigits();
    return true;
  }
  switch (mode) {
  case UI::Mode::LED_Mode:
  case UI::Mode::Brightness:
  case UI::Mode::BrightThreshold:
  case UI::Mode::TemperatureOffset:
  case UI::Mode::Altitude:
    leaveToMenu(mode);
    break;
  case UI::Mode::GraphVisibility:
    mode = UI::Mode::Menu;
    break;
  case UI::Mode::ResetSettings:
    if (SettingsState::isResetToDefaultsConfirmed()) {
      // «ДА» — в меню; сброс произойдёт при сохранении.
      leaveToMenu(mode);
    } else {
      // «НЕТ» — назад в меню на пункт «СБРОС НАСТРОЕК».
      returnToCurrentMenuItem(mode);
    }
    break;
  case UI::Mode::Menu:
    handleMenuEnter(mode);
    break;
  default:
    mode = UI::Mode::Clock;
    break;
  }
  return true;
}

bool handleEvent(Button::Event event, UI::Mode& mode) {
  if (event == Button::Event::NONE) {
    return false;
  }

  const bool isSettings = isSettingsMode(mode);
  if (isSettings) {
    s_lastEventMs = millis();
    if (event == Button::Event::HOLD) {
      handleHoldEvent(mode);
    } else {
      // В настройках SINGLE — вперёд, DOUBLE — назад (ButtonAction::getDirection).
      handleDirectionEvent(event, mode);
    }
    updateLedPreview(mode);
    return true;
  }
  if (event == Button::Event::HOLD) {
    return handleHoldEvent(mode);
  }
  if (event == Button::Event::DOUBLE) {
    return handleDoubleEvent(mode);
  }
  return false;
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
  case UI::Mode::Co2Calibration:
#if (CO2_SENSOR == 1)
    item = static_cast<uint8_t>(Co2Calibration::getState());
#endif  // CO2_SENSOR == 1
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
