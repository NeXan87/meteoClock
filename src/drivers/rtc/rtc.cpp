#include "drivers/rtc/rtc.h"

#include <Arduino.h>
#include <RTClib.h>

#include "config.h"

namespace RTC {

static RTC_DS3231 rtc;
static DateTime now;
static int hrs = 0, mins = 0, secs = 0;
static bool isDotOnFlag = false;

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

void tick() {
  isDotOnFlag = !isDotOnFlag;
  if (isDotOnFlag) {
    secs++;
    if (secs > 59) {
      secs = 0;
      mins++;
    }
    if (mins > 59) {
      now = rtc.now();
      secs = now.second();
      mins = now.minute();
      hrs = now.hour();
      if (hrs > 23) {
        hrs = 0;
      }
    }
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

bool isDotOn() {
  return isDotOnFlag;
}

}  // namespace RTC
