#include "ui/time_set/time_set.h"

#include <Arduino.h>

#include "config.h"
#include "drivers/rtc/rtc.h"
#include "utils/button_action/button_action.h"

namespace TimeSet {

struct TimeSetValues {
  uint8_t hours;
  uint8_t minutes;
  RTC::CalendarDate date;
};

static bool s_isActive = false;
static TimeSetValues s_values = {};
static Field s_field = Field::HOURS;
static unsigned long s_lastEventMs = 0;

static bool isLeapYear(uint16_t year) {
  return (year % 4U == 0U) && ((year % 100U != 0U) || (year % 400U == 0U));
}

static uint8_t getDaysInMonth(uint8_t month, uint16_t year) {
  switch (month) {
  case 2:
    return isLeapYear(year) ? 29U : 28U;
  case 4:
  case 6:
  case 9:
  case 11:
    return 30U;
  default:
    return 31U;
  }
}

static void correctDayForMonth() {
  const uint8_t lastDay = getDaysInMonth(s_values.date.month, s_values.date.year);
  if (s_values.date.day > lastDay) {
    s_values.date.day = lastDay;
  }
}

static void changeSelectedValue(bool increase) {
  switch (s_field) {
  case Field::HOURS:
    if (increase) {
      s_values.hours = static_cast<uint8_t>((s_values.hours + 1U) % 24U);
    } else {
      s_values.hours = s_values.hours == 0U ? 23U : static_cast<uint8_t>(s_values.hours - 1U);
    }
    break;
  case Field::MINUTES:
    if (increase) {
      s_values.minutes = static_cast<uint8_t>((s_values.minutes + 1U) % 60U);
    } else {
      s_values.minutes = s_values.minutes == 0U ? 59U : static_cast<uint8_t>(s_values.minutes - 1U);
    }
    break;
  case Field::DAY: {
    const uint8_t lastDay = getDaysInMonth(s_values.date.month, s_values.date.year);
    if (increase) {
      s_values.date.day = s_values.date.day == lastDay ? 1U : static_cast<uint8_t>(s_values.date.day + 1U);
    } else {
      s_values.date.day = s_values.date.day == 1U ? lastDay : static_cast<uint8_t>(s_values.date.day - 1U);
    }
    break;
  }
  case Field::MONTH:
    if (increase) {
      s_values.date.month = s_values.date.month == 12U ? 1U : static_cast<uint8_t>(s_values.date.month + 1U);
    } else {
      s_values.date.month = s_values.date.month == 1U ? 12U : static_cast<uint8_t>(s_values.date.month - 1U);
    }
    correctDayForMonth();
    break;
  case Field::YEAR:
    if (increase) {
      s_values.date.year =
          s_values.date.year == TIME_SET_YEAR_MAX ? TIME_SET_YEAR_MIN : static_cast<uint16_t>(s_values.date.year + 1U);
    } else {
      s_values.date.year =
          s_values.date.year == TIME_SET_YEAR_MIN ? TIME_SET_YEAR_MAX : static_cast<uint16_t>(s_values.date.year - 1U);
    }
    correctDayForMonth();
    break;
  }
}

static void advanceField() {
  switch (s_field) {
  case Field::HOURS:
    s_field = Field::MINUTES;
    break;
  case Field::MINUTES:
    s_field = Field::DAY;
    break;
  case Field::DAY:
    s_field = Field::MONTH;
    break;
  case Field::MONTH:
    s_field = Field::YEAR;
    break;
  case Field::YEAR:
    s_field = Field::HOURS;
    break;
  }
}

void startTimeSet() {
  const RTC::CalendarDate currentDate = RTC::getDate();
  s_values.hours = static_cast<uint8_t>(RTC::getHours());
  s_values.minutes = static_cast<uint8_t>(RTC::getMinutes());
  s_values.date = currentDate;
  if (s_values.date.year < TIME_SET_YEAR_MIN || s_values.date.year > TIME_SET_YEAR_MAX) {
    s_values.date.year = TIME_SET_YEAR_MIN;
  }
  s_field = Field::HOURS;
  s_lastEventMs = millis();
  s_isActive = true;
}

void handleTimeSetEvent(Button::Event event) {
  if (!s_isActive || event == Button::Event::NONE) {
    return;
  }

  s_lastEventMs = millis();
  const ButtonAction::Direction direction = ButtonAction::getDirection(event);
  switch (event) {
  case Button::Event::SINGLE:
  case Button::Event::DOUBLE:
    changeSelectedValue(direction == ButtonAction::Direction::FORWARD);
    break;
  case Button::Event::HOLD:
    advanceField();
    break;
  case Button::Event::TRIPLE:
    RTC::setDateTime(s_values.hours, s_values.minutes, 0U, s_values.date);
    s_isActive = false;
    break;
  case Button::Event::NONE:
    break;
  }
}

void updateTimeSet() {
  if (s_isActive && millis() - s_lastEventMs >= TIME_SET_TIMEOUT_MS) {
    s_isActive = false;
  }
}

bool isTimeSetActive() {
  return s_isActive;
}

void getValues(uint8_t& hours, uint8_t& minutes, RTC::CalendarDate& date, Field& field) {
  hours = s_values.hours;
  minutes = s_values.minutes;
  date = s_values.date;
  field = s_field;
}

}  // namespace TimeSet
