#pragma once

#include <stdint.h>

#include "drivers/button.h"
#include "drivers/rtc.h"

namespace TimeSet {

enum class TimeSetField : uint8_t {
  HOURS,    ///< Hour field.
  MINUTES,  ///< Minute field.
  DAY,      ///< Day field.
  MONTH,    ///< Month field.
  YEAR      ///< Year field.
};

struct TimeSetValues {
  uint8_t hours;
  uint8_t minutes;
  RTC::CalendarDate date;
};

/// Начинает редактирование времени и даты с текущих значений RTC.
void startTimeSet();

/// Обрабатывает одно событие, полученное маршрутизатором UI.
/// @param event Распознанное событие кнопки.
void handleTimeSetEvent(Button::Event event);

/// Проверяет бездействие и завершает редактор без сохранения по таймауту.
void updateTimeSet();

/// Возвращает true, пока редактор времени и даты активен.
bool isTimeSetActive();

/// Возвращает редактируемую копию времени и даты.
TimeSetValues getTimeSetValues();

/// Возвращает выбранное поле редактора.
TimeSetField getTimeSetField();

}  // namespace TimeSet
