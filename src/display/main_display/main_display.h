#pragma once

#include "ui/enums.h"

namespace MainDisplay {

/// Обновляет главный экран переданными показаниями датчиков и часов.
/// @param temperature Температура.
/// @param humidity Влажность.
/// @param pressure Давление.
/// @param co2 Концентрация CO2, -1 пока датчик CO2 прогревается.
/// @param rain Прогноз осадков.
/// @param hours Часы.
/// @param minutes Минуты.
/// @param mode Режим главного экрана.
/// @param isBigDigits true, если включены крупные цифры.
/// @param isDotOn true, если разделитель времени включён.
void draw(float temperature, int humidity, int pressure, int co2, int rain, int hours, int minutes,
          UI::MainDisplayMode mode, bool isBigDigits, bool isDotOn);

/// Сбрасывает кэш главного экрана для полной перерисовки.
void resetState();

}  // namespace MainDisplay