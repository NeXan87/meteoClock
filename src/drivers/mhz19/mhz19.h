#pragma once

#include "config.h"

#if (CO2_SENSOR == 1)
namespace MHZ19 {

void init();
/// Возвращает концентрацию CO2 (ppm) или -1 при прогреве или ошибке чтения.
int getCO2();

/// Возвращает true после завершения прогрева с момента инициализации.
bool isWarmupDone();

/// Включает или отключает автоматическую калибровку нулевой точки MH-Z19C.
/// Вызывать после init(). Для домашних условий обычно оставляют включённой.
/// @param isEnabled true для включения автокалибровки.
void setAutoCalibration(bool isEnabled);

}  // namespace MHZ19

#endif  // CO2_SENSOR == 1
