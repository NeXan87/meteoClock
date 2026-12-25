#include "ui/time_set/time_set.h"

#include <Arduino.h>

#include "config.h"
#include "display/custom_chars/custom_chars.h"
#include "drivers/lcd/lcd.h"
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
static TimeSetField s_field = TimeSetField::HOURS;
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
  case TimeSetField::HOURS:
    if (increase) {
      s_values.hours = static_cast<uint8_t>((s_values.hours + 1U) % 24U);
    } else {
      s_values.hours = s_values.hours == 0U ? 23U : static_cast<uint8_t>(s_values.hours - 1U);
    }
    break;
  case TimeSetField::MINUTES:
    if (increase) {
      s_values.minutes = static_cast<uint8_t>((s_values.minutes + 1U) % 60U);
    } else {
      s_values.minutes = s_values.minutes == 0U ? 59U : static_cast<uint8_t>(s_values.minutes - 1U);
    }
    break;
  case TimeSetField::DAY: {
    const uint8_t lastDay = getDaysInMonth(s_values.date.month, s_values.date.year);
    if (increase) {
      s_values.date.day = s_values.date.day == lastDay ? 1U : static_cast<uint8_t>(s_values.date.day + 1U);
    } else {
      s_values.date.day = s_values.date.day == 1U ? lastDay : static_cast<uint8_t>(s_values.date.day - 1U);
    }
    break;
  }
  case TimeSetField::MONTH:
    if (increase) {
      s_values.date.month = s_values.date.month == 12U ? 1U : static_cast<uint8_t>(s_values.date.month + 1U);
    } else {
      s_values.date.month = s_values.date.month == 1U ? 12U : static_cast<uint8_t>(s_values.date.month - 1U);
    }
    correctDayForMonth();
    break;
  case TimeSetField::YEAR:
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
  case TimeSetField::HOURS:
    s_field = TimeSetField::MINUTES;
    break;
  case TimeSetField::MINUTES:
    s_field = TimeSetField::DAY;
    break;
  case TimeSetField::DAY:
    s_field = TimeSetField::MONTH;
    break;
  case TimeSetField::MONTH:
    s_field = TimeSetField::YEAR;
    break;
  case TimeSetField::YEAR:
    s_field = TimeSetField::HOURS;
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
  s_field = TimeSetField::HOURS;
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

static void printTwoDigits(uint8_t value) {
  if (value < 10U) {
    LCD::printF("0");
  }
  LCD::printInt(value);
}

static void drawSelectedField(bool isBlinkOn) {
  switch (s_field) {
  case TimeSetField::HOURS:
    LCD::setCursor(TIME_SET_HOURS_COLUMN, 1);
    if (isBlinkOn) {
      printTwoDigits(s_values.hours);
    } else {
      LCD::printF("  ");
    }
    break;
  case TimeSetField::MINUTES:
    LCD::setCursor(TIME_SET_MINUTES_COLUMN, 1);
    if (isBlinkOn) {
      printTwoDigits(s_values.minutes);
    } else {
      LCD::printF("  ");
    }
    break;
  case TimeSetField::DAY:
    LCD::setCursor(TIME_SET_DAY_COLUMN, 2);
    if (isBlinkOn) {
      printTwoDigits(s_values.date.day);
    } else {
      LCD::printF("  ");
    }
    break;
  case TimeSetField::MONTH:
    LCD::setCursor(TIME_SET_MONTH_COLUMN, 2);
    if (isBlinkOn) {
      printTwoDigits(s_values.date.month);
    } else {
      LCD::printF("  ");
    }
    break;
  case TimeSetField::YEAR:
    LCD::setCursor(TIME_SET_YEAR_COLUMN, 2);
    if (isBlinkOn) {
      LCD::printInt(s_values.date.year / 100U);
      printTwoDigits(static_cast<uint8_t>(s_values.date.year % 100U));
    } else {
      LCD::printF("    ");
    }
    break;
  }
}

void drawBlinkField(bool isBlinkOn) {
  drawSelectedField(isBlinkOn);
}

void draw(bool isBlinkOn) {
  LCD::setCursor(0, 0);
  LCD::printF("HACTPO");
  LCD::write(RUS::J);
  LCD::printF("KA BPEMEH");
  LCD::write(RUS::I);
  LCD::printF("   ");

  LCD::setCursor(0, 1);
  LCD::printF("BPEM");
  LCD::write(RUS::YA);
  LCD::printF(": ");
  printTwoDigits(s_values.hours);
  LCD::printF(":");
  printTwoDigits(s_values.minutes);
  LCD::printF("        ");

  LCD::setCursor(0, 2);
  LCD::write(RUS::D);
  LCD::printF("ATA: ");
  printTwoDigits(s_values.date.day);
  LCD::printF(".");
  printTwoDigits(s_values.date.month);
  LCD::printF(".");
  LCD::printInt(s_values.date.year / 100U);
  printTwoDigits(static_cast<uint8_t>(s_values.date.year % 100U));
  LCD::printF("    ");

  drawSelectedField(isBlinkOn);

  LCD::setCursor(0, 3);
  LCD::printF("1:+ 2:- ");
  LCD::write(RUS::U);
  LCD::write(RUS::D);
  LCD::printF("EP");
  LCD::write(RUS::ZH);
  LCD::printF(":");
  LCD::write(RUS::D);
  LCD::printF("A");
  LCD::write(RUS::L);
  LCD::printF("EE");
}

}  // namespace TimeSet
