#pragma once

#include "display/main_display/main_display.h"

namespace ClockDisplay {

/// Отрисовывает основное время при изменении отображаемых данных.
/// @param hours Часы.
/// @param minutes Минуты.
/// @param mode Режим крупного отображения главного экрана.
/// @param isBigDigits true, если на дисплее включены крупные цифры.
void draw(uint8_t hours, uint8_t minutes, UI::MainDisplayMode mode, bool isBigDigits);

/// Сбрасывает кэш отображения для полной перерисовки после очистки дисплея.
void resetState();

}  // namespace ClockDisplay
