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

/// Рассчитывает и применяет цвет LED; вызывать в основном цикле loop().
void update();

/// Устанавливает режим привязки к датчику.
/// @param mode Режим привязки (CO2, Humidity, Temperature или Rain).
void setMode(LEDBindMode mode);

/// Устанавливает яркость.
/// @param brightness Значение 0–10 для ручного режима или 11 для автоматического.
void setBrightness(uint8_t brightness);

/// Возвращает текущую яркость: 0–10 для ручного режима или 11 для автоматического.
uint8_t getBrightness();

/// Возвращает true, когда по фоторезистору определено состояние темноты.
bool isDark();

/// Возвращает текущий режим привязки к датчику.
LEDBindMode getMode();

/// Возвращает текущий статус тревоги.
AlertStatus getAlertStatus();

/// Принудительно устанавливает цвет в ручном режиме.
/// @param r Красный канал (0–255).
/// @param g Зелёный канал (0–255).
/// @param b Синий канал (0–255).
void setColor(uint8_t r, uint8_t g, uint8_t b);

}  // namespace LEDController