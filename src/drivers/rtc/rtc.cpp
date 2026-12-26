#include "./rtc.h"

#include <Arduino.h>
#include <RTClib.h>

#include "config.h"

namespace RTC {

static RTC_DS3231 rtc;
static DateTime now;
static unsigned long s_lastTickMs = 0;
static bool s_isReady = false;
static uint8_t hrs = 0;
static uint8_t mins = 0;
static uint8_t secs = 0;

/// Читает время из RTC. При невалидных данных (сбой I2C) возвращает false,
/// не трогая последнее корректное состояние времени.
static bool readTime() {
  const DateTime read = rtc.now();
  const uint8_t readHrs = read.hour();
  const uint8_t readMins = read.minute();
  const uint8_t readSecs = read.second();
  const bool isTimeValid = readHrs < RTC_HOURS_PER_DAY && readMins < RTC_MINUTES_PER_HOUR &&
                           readSecs < RTC_SECONDS_PER_MINUTE;
  if (!isTimeValid) {
    return false;
  }
  now = read;
  hrs = readHrs;
  mins = readMins;
  secs = readSecs;
  return true;
}

void init() {
  s_isReady = rtc.begin() && readTime();
}

void update() {
  const unsigned long tickMs = millis();

  if (!s_isReady) {
    // Автовосстановление: повторяем подключение не чаще RTC_RETRY_INTERVAL_MS.
    if (tickMs - s_lastTickMs < RTC_RETRY_INTERVAL_MS) {
      return;
    }
    s_lastTickMs = tickMs;
    s_isReady = rtc.begin() && readTime();
    return;
  }

  if (tickMs - s_lastTickMs < CLOCK_TICK_INTERVAL_MS) {
    return;
  }
  s_lastTickMs = tickMs;

  if (!readTime()) {
    s_isReady = false;
  }
}

bool isReady() {
  return s_isReady;
}

int getHours() {
  return hrs;
}
int getMinutes() {
  return mins;
}
int getSeconds() {
  return secs;
}

CalendarDate getDate() {
  // Дата берётся из кэша, обновляемого в update(): лишняя транзакция I2C не нужна.
  return {now.day(), now.month(), now.year()};
}

void setDateTime(uint8_t hours, uint8_t minutes, uint8_t seconds, const CalendarDate& date) {
  if (!s_isReady) {
    return;
  }
  rtc.adjust(DateTime(date.year, date.month, date.day, hours, minutes, seconds));
  hrs = hours;
  mins = minutes;
  secs = seconds;
  now = DateTime(date.year, date.month, date.day, hours, minutes, seconds);
}

}  // namespace RTC
