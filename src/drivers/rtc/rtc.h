#pragma once

#include <stdint.h>

namespace RTC {

struct CalendarDate {
  uint8_t day;
  uint8_t month;
  uint16_t year;
};

void init();

/// Возвращает true, если связь с RTC установлена и время читается корректно.
bool isReady();

/// Синхронизирует время с RTC, но не чаще CLOCK_TICK_INTERVAL_MS.
/// Вызывать из loop() каждый цикл.
void update();

int getHours();
int getMinutes();
int getSeconds();

/// Возвращает календарную дату, прочитанную из RTC.
CalendarDate getDate();

/// Устанавливает дату и время RTC.
/// @param hours Новое значение часов.
/// @param minutes Новое значение минут.
/// @param seconds Новое значение секунд.
/// @param date Новая календарная дата.
void setDateTime(uint8_t hours, uint8_t minutes, uint8_t seconds, const CalendarDate& date);

}  // namespace RTC
