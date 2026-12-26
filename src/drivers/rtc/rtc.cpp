#include "./rtc.h"

#include <Arduino.h>
#include <RTClib.h>

#include "config.h"

namespace RTC {

static RTC_DS3231 rtc;
static DateTime now;
static unsigned long s_lastTickMs = 0;
static uint8_t hrs = 0;
static uint8_t mins = 0;
static uint8_t secs = 0;

void init() {
  rtc.begin();
  if (RESET_CLOCK) {
    now = rtc.now();
    // настройки по умолчанию
  }
  now = rtc.now();
  hrs = now.hour();
  mins = now.minute();
  secs = now.second();
}

void update() {
  const unsigned long tickMs = millis();
  if (tickMs - s_lastTickMs < CLOCK_TICK_INTERVAL_MS) {
    return;
  }
  s_lastTickMs = tickMs;

  now = rtc.now();
  hrs = now.hour();
  mins = now.minute();
  secs = now.second();
  if (hrs > 23) {
    hrs = 0;
  }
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
  const DateTime current = rtc.now();
  return {current.day(), current.month(), current.year()};
}

void setDateTime(uint8_t hours, uint8_t minutes, uint8_t seconds, const CalendarDate& date) {
  rtc.adjust(DateTime(date.year, date.month, date.day, hours, minutes, seconds));
  now = rtc.now();
  hrs = now.hour();
  mins = now.minute();
  secs = now.second();
}

}  // namespace RTC
