#include "./settings_state.h"

#include "config.h"
#include "display/backlight/backlight.h"
#include "drivers/bme280/bme280.h"
#include "drivers/photo_resist/photo_resist.h"
#include "logic/led_controller/led_controller.h"
#include "logic/rain_forecast/rain_forecast.h"
#include "storage/eeprom2/eeprom2.h"

namespace SettingsState {

static uint16_t s_maxOnData = DEFAULT_MAX_ONDATA;
static uint16_t s_visibleData = DEFAULT_VIS_ONDATA;
static uint16_t s_brightThresholdDraft = PHOTO_RESIST_THRESHOLD;
static int8_t s_tempOffsetDraft = TEMP_OFFSET_DEFAULT;
static int s_altitudeDraft = ALTITUDE_DEFAULT;
static UI::MainDisplayMode s_mainDisplayMode = UI::MainDisplayMode::Time;
static bool s_isBigDigitsEnabled = false;
static bool s_isResetToDefaultsConfirmed = false;  // выбор «ДА» на экране подтверждения сброса
static uint8_t s_ledDayBrightnessOriginal = 0;
static uint8_t s_ledNightBrightnessOriginal = 0;
static uint8_t s_lcdDayBrightnessOriginal = 0;
static uint8_t s_lcdNightBrightnessOriginal = 0;
static uint16_t s_brightThresholdOriginal = PHOTO_RESIST_THRESHOLD;

void init() {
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

void beginPreview() {
  s_brightThresholdDraft = PhotoResist::getThreshold();
  s_ledDayBrightnessOriginal = LEDController::getBrightness(false);
  s_ledNightBrightnessOriginal = LEDController::getBrightness(true);
  s_lcdDayBrightnessOriginal = Backlight::get(false);
  s_lcdNightBrightnessOriginal = Backlight::get(true);
  s_brightThresholdOriginal = s_brightThresholdDraft;
  s_tempOffsetDraft = BME280::getTempOffset();
  s_altitudeDraft = RainForecast::getAltitude();
  s_isResetToDefaultsConfirmed = false;
}

void restorePreviewSettings() {
  LEDController::setBrightness(s_ledDayBrightnessOriginal, false);
  LEDController::setBrightness(s_ledNightBrightnessOriginal, true);
  Backlight::set(s_lcdDayBrightnessOriginal, false);
  Backlight::set(s_lcdNightBrightnessOriginal, true);
  PhotoResist::setThreshold(s_brightThresholdOriginal);
  s_brightThresholdDraft = s_brightThresholdOriginal;
}

void applyDefaultSettings() {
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

void saveSettings() {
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

uint16_t getMaxOnData() {
  return s_maxOnData;
}

uint16_t getVisibleData() {
  return s_visibleData;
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

UI::MainDisplayMode getMainDisplayMode() {
  return s_mainDisplayMode;
}

void setMainDisplayMode(UI::MainDisplayMode mode) {
  s_mainDisplayMode = mode;
}

bool isBigDigitsEnabled() {
  return s_isBigDigitsEnabled;
}

int8_t getTempOffsetDraft() {
  return s_tempOffsetDraft;
}

void setTempOffsetDraft(int8_t offset) {
  s_tempOffsetDraft = offset;
}

int getAltitudeDraft() {
  return s_altitudeDraft;
}

void setAltitudeDraft(int altitude) {
  s_altitudeDraft = altitude;
}

uint16_t getBrightThresholdDraft() {
  return s_brightThresholdDraft;
}

void setBrightThresholdDraft(uint16_t threshold) {
  s_brightThresholdDraft = threshold;
  PhotoResist::setThreshold(s_brightThresholdDraft);
}

bool isResetToDefaultsConfirmed() {
  return s_isResetToDefaultsConfirmed;
}

void setResetToDefaultsConfirmed(bool isConfirmed) {
  s_isResetToDefaultsConfirmed = isConfirmed;
}

}  // namespace SettingsState
