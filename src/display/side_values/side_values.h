#pragma once

#include "display/main_display/main_display.h"

namespace SideValues {

/// Отрисовывает показания на главном экране: полноэкранное представление активного
/// показателя или малые значения в строках 2–3. Кэширует значения и геометрию полей
/// для инкрементальной перерисовки только изменившихся участков.
/// @param temperature Температура, в десятых долях °C.
/// @param humidity Влажность, %.
/// @param pressure Давление.
/// @param co2 Концентрация CO2, -1 пока датчик CO2 прогревается.
/// @param rain Прогноз осадков, %.
/// @param mode Режим главного экрана.
/// @param isBigDigits true, если включены крупные цифры.
/// @param isForceRedraw true для полной перерисовки после очистки дисплея или смены режима.
void draw(int16_t temperature, uint8_t humidity, int pressure, int co2, uint8_t rain, UI::MainDisplayMode mode,
          bool isBigDigits, bool isForceRedraw);

/// Сбрасывает кэш значений и геометрии для полной перерисовки.
void resetState();

}  // namespace SideValues