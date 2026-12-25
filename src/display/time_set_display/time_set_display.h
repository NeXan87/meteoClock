#pragma once

#include <stdint.h>

#include "drivers/rtc/rtc.h"

namespace TimeSetDisplay {

enum class Field : uint8_t {
  HOURS,
  MINUTES,
  DAY,
  MONTH,
  YEAR
};

/// Отрисовывает редактор времени и даты.
/// @param hours Часы.
/// @param minutes Минуты.
/// @param date Дата.
/// @param field Редактируемое поле.
/// @param isBlinkOn true, если редактируемое поле видно.
void draw(uint8_t hours, uint8_t minutes, const RTC::CalendarDate& date, Field field, bool isBlinkOn);

/// Перерисовывает только текущее редактируемое поле.
/// @param hours Часы.
/// @param minutes Минуты.
/// @param date Дата.
/// @param field Редактируемое поле.
/// @param isBlinkOn true, если редактируемое поле видно.
void drawBlinkField(uint8_t hours, uint8_t minutes, const RTC::CalendarDate& date, Field field, bool isBlinkOn);

}  // namespace TimeSetDisplay