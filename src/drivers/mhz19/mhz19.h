#pragma once

#include "config.h"

#if (CO2_SENSOR == 1)
namespace MHZ19 {

void init();
/// Возвращает концентрацию CO2 (ppm) или -1, пока датчик прогревается.
int getCO2();

/// Включает или отключает автоматическую калибровку нулевой точки MH-Z19C.
/// Вызывать после init(). Для домашних условий обычно оставляют включённой.
/// @param isEnabled true для включения автокалибровки.
void setAutoCalibration(bool isEnabled);

}  // namespace MHZ19

#endif  // CO2_SENSOR == 1
