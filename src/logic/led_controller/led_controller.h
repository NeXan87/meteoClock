#pragma once

#include <stdint.h>

namespace LEDController {

/// Режимы привязки LED к датчикам.
enum class LEDBindMode : uint8_t {
  CO2 = 0,          ///< Привязка к уровню CO₂.
  Humidity = 1,     ///< Привязка к влажности.
  Temperature = 2,  ///< Привязка к температуре.
  Rain = 3          ///< Привязка к прогнозу осадков.
};

/// Статусы тревог для LED-индикации.
enum class AlertStatus : uint8_t {
  Normal = 0,    ///< Нормальное состояние.
  Warning = 1,   ///< Предупреждение.
  Critical = 2,  ///< Критическое состояние.
  Blinking = 3   ///< Состояние мигания.
};

/// Цвет принудительного мигания во время калибровки CO2.
enum class CalibrationColor : uint8_t {
  Red,    ///< Идёт автокалибровка.
  Green,  ///< Калибровка завершена.
  Blue    ///< Датчик прогревается.
};

/// Рассчитывает и применяет цвет LED; вызывать в основном цикле loop().
void update();

/// Устанавливает режим привязки к датчику.
/// @param mode Режим привязки (CO2, Humidity, Temperature или Rain).
void setMode(LEDBindMode mode);

/// Устанавливает яркость.
/// @param brightness Яркость в процентах (0–100).
/// @param isNight true для ночного режима.
void setBrightness(uint8_t brightness, bool isNight);

/// Возвращает яркость LED в процентах.
/// @param isNight true для ночного режима.
uint8_t getBrightness(bool isNight);

/// Включает/выключает предпросмотр из меню: LED принудительно горит с яркостью
/// выбранного режима (день/ночь) независимо от фоторезистора.
/// @param isActive true — включить предпросмотр.
/// @param isNight true — показывать ночную яркость, false — дневную.
void setPreview(bool isActive, bool isNight);

/// Возвращает текущий режим привязки к датчику.
LEDBindMode getMode();

/// Возвращает текущий статус тревоги.
AlertStatus getAlertStatus();

/// Принудительно устанавливает цвет в ручном режиме.
/// @param r Красный канал (0–255).
/// @param g Зелёный канал (0–255).
/// @param b Синий канал (0–255).
void setColor(uint8_t r, uint8_t g, uint8_t b);

/// Включает принудительное плавное мигание выбранным цветом.
/// @param color Цвет индикации.
void setCalibrationBlink(CalibrationColor color);

/// Выключает режим калибровки и возвращает штатную индикацию.
void stopCalibrationBlink();

}  // namespace LEDController