#include "./eeprom2.h"

#include <EEPROM.h>

#include "config.h"

namespace Eeprom2 {

// Снимок последнего прочитанного или сохранённого состояния — чтобы в EEPROM
// записывались только реально изменившиеся поля (ресурс ячеек ограничен).
static Settings s_savedSnapshot = {};

// === ЗНАЧЕНИЯ ПО УМОЛЧАНИЮ ===

static Settings makeDefaults() {
  Settings out = {};
  out.maxOnData = DEFAULT_MAX_ONDATA;
  out.visibleData = DEFAULT_VIS_ONDATA;
  out.brightThreshold = PHOTO_RESIST_THRESHOLD;
  out.tempOffset = TEMP_OFFSET_DEFAULT;
  out.altitude = ALTITUDE_DEFAULT;
  out.ledBrightDay = BRIGHT_DAY_DEFAULT;
  out.ledBrightNight = LED_BRIGHT_NIGHT_DEFAULT;
  out.lcdBrightDay = BRIGHT_DAY_DEFAULT;
  out.lcdBrightNight = LCD_BRIGHT_NIGHT_DEFAULT;
  return out;
}

// === ЧТЕНИЕ/ЗАПИСЬ СЛОВ ===

static uint16_t readWord(int addr) {
  const int low = EEPROM.read(addr);
  const int high = EEPROM.read(addr + 1);
  return static_cast<uint16_t>(low | (high << 8));
}

static void writeWord(int addr, uint16_t value) {
  EEPROM.update(addr, static_cast<uint8_t>(value & 255U));
  EEPROM.update(addr + 1, static_cast<uint8_t>((value >> 8) & 255U));
}

// === ПРОВЕРКА ИЗМЕНЕНИЯ ПОЛЕЙ ===

static bool isTempOffsetChanged(const Settings& settings) {
  return !s_savedSnapshot.isTempOffsetStored || s_savedSnapshot.tempOffset != settings.tempOffset;
}

static bool isAltitudeChanged(const Settings& settings) {
  return !s_savedSnapshot.isAltitudeStored || s_savedSnapshot.altitude != settings.altitude;
}

static bool isMaxOnDataChanged(const Settings& settings) {
  return !s_savedSnapshot.isValid || s_savedSnapshot.maxOnData != settings.maxOnData;
}

static bool isVisibleDataChanged(const Settings& settings) {
  return !s_savedSnapshot.isValid || s_savedSnapshot.visibleData != settings.visibleData;
}

static bool isMainDisplayModeChanged(const Settings& settings) {
  return !s_savedSnapshot.isValid || s_savedSnapshot.mainDisplayMode != settings.mainDisplayMode;
}

static bool isBigDigitsChanged(const Settings& settings) {
  return !s_savedSnapshot.isValid || s_savedSnapshot.isBigDigits != settings.isBigDigits;
}

static bool isLedTypeChanged(const Settings& settings) {
  return !s_savedSnapshot.isValid || s_savedSnapshot.ledType != settings.ledType;
}

static bool isBrightThresholdChanged(const Settings& settings) {
  return !s_savedSnapshot.isBrightThresholdStored || s_savedSnapshot.brightThreshold != settings.brightThreshold;
}

static bool isBrightModesChanged(const Settings& settings) {
  const bool isDayChanged =
      s_savedSnapshot.ledBrightDay != settings.ledBrightDay || s_savedSnapshot.lcdBrightDay != settings.lcdBrightDay;
  const bool isNightChanged = s_savedSnapshot.ledBrightNight != settings.ledBrightNight ||
                              s_savedSnapshot.lcdBrightNight != settings.lcdBrightNight;
  return !s_savedSnapshot.isBrightModesStored || isDayChanged || isNightChanged;
}

// === ПУБЛИЧНЫЙ ИНТЕРФЕЙС ===

Settings loadEeprom() {
  Settings out = makeDefaults();
  if (EEPROM.read(EEPROM_MAGIC_ADDR) != EEPROM_MAGIC_VALUE) {
    return out;
  }
  out.isValid = true;

  if (EEPROM.read(EEPROM_TEMP_OFFSET_MAGIC_ADDR) == EEPROM_MAGIC_VALUE) {
    const int offset = static_cast<int>(EEPROM.read(EEPROM_TEMP_OFFSET_ADDR)) + TEMP_OFFSET_MIN;
    const bool isOffsetValid = offset >= TEMP_OFFSET_MIN && offset <= TEMP_OFFSET_MAX && offset % TEMP_OFFSET_STEP == 0;
    if (isOffsetValid) {
      out.isTempOffsetStored = true;
      out.tempOffset = static_cast<int8_t>(offset);
    }
  }

  if (EEPROM.read(EEPROM_ALTITUDE_MAGIC_ADDR) == EEPROM_MAGIC_VALUE) {
    const int altitude = static_cast<int>(EEPROM.read(EEPROM_ALTITUDE_ADDR)) * ALTITUDE_STEP;
    const bool isAltitudeValid = altitude >= ALTITUDE_MIN && altitude <= ALTITUDE_MAX;
    if (isAltitudeValid) {
      out.isAltitudeStored = true;
      out.altitude = static_cast<int16_t>(altitude);
    }
  }

  out.maxOnData = readWord(EEPROM_MAX_ONDATA_ADDR);
  out.visibleData = readWord(EEPROM_VIS_ONDATA_ADDR);
  out.mainDisplayMode = EEPROM.read(EEPROM_MAIN_DISPLAY_ADDR);
  out.isBigDigits = EEPROM.read(EEPROM_BIGDIG_ADDR) != 0U;
  out.ledType = EEPROM.read(EEPROM_LED_TYPE_ADDR);

  const uint16_t brightThreshold = readWord(EEPROM_PHOTO_RESIST_THRESHOLD_ADDR);
  const bool isThresholdStored = EEPROM.read(EEPROM_PHOTO_RESIST_THRESHOLD_MAGIC_ADDR) == EEPROM_MAGIC_VALUE;
  const bool isThresholdValid =
      brightThreshold >= PHOTO_RESIST_THRESHOLD_MIN && brightThreshold <= PHOTO_RESIST_THRESHOLD_MAX;
  if (isThresholdStored && isThresholdValid) {
    out.isBrightThresholdStored = true;
    out.brightThreshold = brightThreshold;
  }

  if (EEPROM.read(EEPROM_BRIGHT_MODES_MAGIC_ADDR) == EEPROM_MAGIC_VALUE) {
    out.isBrightModesStored = true;
    out.ledBrightDay = EEPROM.read(EEPROM_LED_DAY_BRIGHT_ADDR);
    out.ledBrightNight = EEPROM.read(EEPROM_LED_NIGHT_BRIGHT_ADDR);
    out.lcdBrightDay = EEPROM.read(EEPROM_LCD_DAY_BRIGHT_ADDR);
    out.lcdBrightNight = EEPROM.read(EEPROM_LCD_NIGHT_BRIGHT_ADDR);
  } else {
    // Миграция со старого формата: одна яркость на день и ночь, шаг удвоенный.
    const uint8_t led = EEPROM.read(EEPROM_LED_BRIGHT_ADDR);
    const uint8_t lcd = EEPROM.read(EEPROM_LCD_BRIGHT_ADDR);
    const uint8_t ledPercent = static_cast<uint8_t>(led * BRIGHT_PERCENT_STEP * 2);
    const uint8_t lcdPercent = static_cast<uint8_t>(lcd * BRIGHT_PERCENT_STEP * 2);
    const bool isLedLegacyValid = led <= 10;
    const bool isLcdLegacyValid = lcd <= 10;
    out.ledBrightDay = isLedLegacyValid ? ledPercent : BRIGHT_DAY_DEFAULT;
    out.ledBrightNight = isLedLegacyValid ? ledPercent : LED_BRIGHT_NIGHT_DEFAULT;
    out.lcdBrightDay = isLcdLegacyValid ? lcdPercent : BRIGHT_DAY_DEFAULT;
    out.lcdBrightNight = isLcdLegacyValid ? lcdPercent : LCD_BRIGHT_NIGHT_DEFAULT;
  }

  s_savedSnapshot = out;
  return out;
}

void saveEeprom(const Settings& settings) {
  bool isAnythingChanged = false;

  if (isTempOffsetChanged(settings)) {
    EEPROM.update(EEPROM_TEMP_OFFSET_ADDR, static_cast<uint8_t>(settings.tempOffset - TEMP_OFFSET_MIN));
    EEPROM.update(EEPROM_TEMP_OFFSET_MAGIC_ADDR, EEPROM_MAGIC_VALUE);
    isAnythingChanged = true;
  }
  if (isMaxOnDataChanged(settings)) {
    writeWord(EEPROM_MAX_ONDATA_ADDR, settings.maxOnData);
    isAnythingChanged = true;
  }
  if (isVisibleDataChanged(settings)) {
    writeWord(EEPROM_VIS_ONDATA_ADDR, settings.visibleData);
    isAnythingChanged = true;
  }
  if (isMainDisplayModeChanged(settings)) {
    EEPROM.update(EEPROM_MAIN_DISPLAY_ADDR, settings.mainDisplayMode);
    isAnythingChanged = true;
  }
  if (isBigDigitsChanged(settings)) {
    EEPROM.update(EEPROM_BIGDIG_ADDR, static_cast<uint8_t>(settings.isBigDigits));
    isAnythingChanged = true;
  }
  if (isBrightModesChanged(settings)) {
    EEPROM.update(EEPROM_LED_DAY_BRIGHT_ADDR, settings.ledBrightDay);
    EEPROM.update(EEPROM_LED_NIGHT_BRIGHT_ADDR, settings.ledBrightNight);
    EEPROM.update(EEPROM_LCD_DAY_BRIGHT_ADDR, settings.lcdBrightDay);
    EEPROM.update(EEPROM_LCD_NIGHT_BRIGHT_ADDR, settings.lcdBrightNight);
    EEPROM.update(EEPROM_BRIGHT_MODES_MAGIC_ADDR, EEPROM_MAGIC_VALUE);
    isAnythingChanged = true;
  }
  if (isLedTypeChanged(settings)) {
    EEPROM.update(EEPROM_LED_TYPE_ADDR, settings.ledType);
    isAnythingChanged = true;
  }
  if (isAltitudeChanged(settings)) {
    EEPROM.update(EEPROM_ALTITUDE_ADDR, static_cast<uint8_t>(settings.altitude / ALTITUDE_STEP));
    EEPROM.update(EEPROM_ALTITUDE_MAGIC_ADDR, EEPROM_MAGIC_VALUE);
    isAnythingChanged = true;
  }
  if (isBrightThresholdChanged(settings)) {
    writeWord(EEPROM_PHOTO_RESIST_THRESHOLD_ADDR, settings.brightThreshold);
    EEPROM.update(EEPROM_PHOTO_RESIST_THRESHOLD_MAGIC_ADDR, EEPROM_MAGIC_VALUE);
    isAnythingChanged = true;
  }

  if (isAnythingChanged) {
    // Общий маркер ставится только при реальной записи — пустая EEPROM без изменений не «валидируется».
    EEPROM.update(EEPROM_MAGIC_ADDR, EEPROM_MAGIC_VALUE);
    s_savedSnapshot = settings;
    s_savedSnapshot.isValid = true;
    s_savedSnapshot.isTempOffsetStored = true;
    s_savedSnapshot.isAltitudeStored = true;
    s_savedSnapshot.isBrightModesStored = true;
    s_savedSnapshot.isBrightThresholdStored = true;
  }
}

void saveBigDigits(bool isEnabled) {
  const bool isBigDigitsChanged = s_savedSnapshot.isValid && s_savedSnapshot.isBigDigits == isEnabled;
  if (isBigDigitsChanged) {
    return;
  }
  EEPROM.update(EEPROM_BIGDIG_ADDR, static_cast<uint8_t>(isEnabled));
  EEPROM.update(EEPROM_MAGIC_ADDR, EEPROM_MAGIC_VALUE);
  s_savedSnapshot.isBigDigits = isEnabled;
  s_savedSnapshot.isValid = true;
}

}  // namespace Eeprom2