#pragma once

#include <stdint.h>

namespace Eeprom2 {

/// Снимок настроек, хранящихся в EEPROM (разметка адресов и маркеров — config.h, секция EEPROM).
struct Settings {
  bool isValid;             ///< общий маркер валидности настроек
  bool isTempOffsetStored;  ///< сохранённая поправка температуры прошла проверку
  bool isAltitudeStored;  ///< сохранённая высота прошла проверку
  bool isBrightModesStored;  ///< сохранены раздельные яркости (иначе — прежний формат)
  bool isBrightThresholdStored;  ///< сохранённый порог фоторезистора прошёл проверку
  bool isBigDigits;              ///< режим крупных цифр
  uint16_t maxOnData;            ///< маска графиков с авто-масштабом
  uint16_t visibleData;          ///< маска видимости графиков
  uint8_t mainDisplayMode;   ///< режим главного экрана (UI::MainDisplayMode)
  uint8_t ledType;           ///< режим привязки светодиода (LEDBindMode)
  uint16_t brightThreshold;  ///< порог ночного режима (проверен или дефолт)
  int8_t tempOffset;  ///< поправка температуры, десятые °C (проверена или дефолт)
  int16_t altitude;        ///< высота над уровнем моря, м (проверена или дефолт)
  uint8_t ledBrightDay;    ///< дневная яркость светодиода, %
  uint8_t ledBrightNight;  ///< ночная яркость светодиода, %
  uint8_t lcdBrightDay;    ///< дневная яркость экрана, %
  uint8_t lcdBrightNight;  ///< ночная яркость экрана, %
};

/// Читает настройки из EEPROM с проверкой маркеров и диапазонов;
/// при невалидных данных возвращает значения по умолчанию из config.h.
Settings loadEeprom();

/// Сохраняет настройки в EEPROM; записываются только поля, изменившиеся
/// с момента последнего чтения или сохранения (ресурс ячеек EEPROM ограничен).
void saveEeprom(const Settings& settings);

/// Немедленно сохраняет флаг крупных цифр без полного сохранения настроек.
void saveBigDigits(bool isEnabled);

}  // namespace Eeprom2