#pragma once

#include "ui/enums.h"

namespace ClockDisplay {

/// Отрисовывает основное время и мигающий разделитель при изменении отображаемых данных.
/// @param hours Часы.
/// @param minutes Минуты.
/// @param mode Режим крупного отображения главного экрана.
/// @param isBigDigits true, если на дисплее включены крупные цифры.
/// @param isDotOn true, если разделитель времени должен отображаться.
void drawClock(int hours, int minutes, UI::MainDisplayMode mode, bool isBigDigits, bool isDotOn);

/// Сбрасывает кэш отображения для полной перерисовки после очистки дисплея.
void resetState();

}  // namespace ClockDisplay