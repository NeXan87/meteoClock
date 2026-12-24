#pragma once

#include <stdint.h>

#include "drivers/button/button.h"
#include "drivers/rtc/rtc.h"

namespace TimeSet {

enum class TimeSetField : uint8_t {
  HOURS,    ///< Hour field.
  MINUTES,  ///< Minute field.
  DAY,      ///< Day field.
  MONTH,    ///< Month field.
  YEAR      ///< Year field.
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

/// Отрисовывает редактор даты и времени с мигающим выбранным полем.
/// @param isBlinkOn true, когда выбранное поле должно отображаться.
void draw(bool isBlinkOn);

/// Обновляет только выбранное поле для мигания, не перерисовывая заголовки.
/// @param isBlinkOn true, когда выбранное поле должно отображаться.
void drawBlinkField(bool isBlinkOn);

}  // namespace TimeSet
