#pragma once

#include <stdint.h>

#include "config.h"
#include "ui/co2_calibration/co2_calibration.h"

#if (CO2_SENSOR == 1)
namespace Co2CalibrationDisplay {

/// Выводит заголовок калибровки CO2.
/// @param isWithColon true, если после названия нужно вывести двоеточие.
void drawCalibrationLabel(bool isWithColon);

/// Отрисовывает экран выбора «ДА/НЕТ».
/// @param isYes true, если выбрано «ДА».
void drawConfirm(bool isYes);

/// Сбрасывает кэшированные состояния отрисовки после очистки LCD.
void resetStatusCache();

/// Отрисовывает текущий статус процесса калибровки.
/// @param state Состояние автомата калибровки.
/// @param co2 Последнее корректное значение ppm или -1.
/// @param remainingSeconds Остаток таймера в секундах.
/// @param warmupPosition Кадр анимации прогрева.
void drawStatus(Co2Calibration::State state, int co2, uint16_t remainingSeconds, uint8_t warmupPosition);

}  // namespace Co2CalibrationDisplay

#endif  // CO2_SENSOR == 1