#pragma once

#include <stdint.h>

// Тип живёт в namespace UI: так его используют все потребители (UI::MainDisplayMode).
namespace UI {

/**
 * Режимы отображения на главном экране (mode0scr).
 * Значение сохраняется в EEPROM (EEPROM_MAIN_DISPLAY_ADDR) — порядок значений не менять.
 */
enum class MainDisplayMode : uint8_t {
  Time,         // часы крупно
  CO2,          // CO2 крупно
  Temperature,  // температура крупно
  Pressure,     // давление крупно
  Humidity,     // влажность крупно
  Reset,        // сброс в Time
};

}  // namespace UI

namespace MainDisplay {

/// Обновляет главный экран переданными показаниями датчиков и часов.
/// @param temperature Температура, в десятых долях °C.
/// @param humidity Влажность, %.
/// @param pressure Давление.
/// @param co2 Концентрация CO2, -1 пока датчик CO2 прогревается.
/// @param rain Прогноз осадков, %.
/// @param hours Часы.
/// @param minutes Минуты.
/// @param mode Режим главного экрана.
/// @param isBigDigits true, если включены крупные цифры.
/// @param seconds Секунда текущего времени RTC.
void draw(int16_t temperature, uint8_t humidity, int pressure, int co2, uint8_t rain, uint8_t hours, uint8_t minutes,
          UI::MainDisplayMode mode, bool isBigDigits, uint8_t seconds);

/// Обновляет главный экран: собирает показания датчиков и часов и перерисовывает его.
/// Вызывать из loop() каждый цикл ПОСЛЕ update-ов модулей-источников данных.
void update();

/// Сбрасывает кэш главного экрана для полной перерисовки.
void resetState();

}  // namespace MainDisplay