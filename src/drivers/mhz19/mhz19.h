#pragma once

#include <stdint.h>

#include "config.h"

#if (CO2_SENSOR == 1)
namespace MHZ19 {

/// Статус датчика CO2.
enum SensorStatus : uint8_t {
  WARMUP,  ///< датчик прогревается, достоверных показаний нет
  OK,      ///< показания достоверны
  ERROR    ///< ошибка чтения датчика
};

void init();
/// Возвращает концентрацию CO2 (ppm) или -1 во время прогрева.
/// При ошибке чтения возвращается последнее корректное показание (см. getStatus()).
int getCO2();

/// Возвращает текущий статус датчика CO2.
SensorStatus getStatus();

/// Включает или отключает автоматическую калибровку нулевой точки MH-Z19C.
/// Вызывать после init(). Для домашних условий обычно оставляют включённой.
/// @param isEnabled true для включения автокалибровки.
void setAutoCalibration(bool isEnabled);

}  // namespace MHZ19

#endif  // CO2_SENSOR == 1
