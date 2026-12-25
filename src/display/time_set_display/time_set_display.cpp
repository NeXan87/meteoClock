#include "./time_set_display.h"

#include "display/custom_chars/custom_chars.h"
#include "drivers/lcd/lcd.h"

namespace TimeSetDisplay {

static void printTwoDigits(uint8_t value) {
  if (value < 10U) {
    LCD::printF("0");
  }
  LCD::printInt(value);
}

static void drawSelectedField(uint8_t hours, uint8_t minutes, const RTC::CalendarDate& date, Field field,
                              bool isBlinkOn) {
  switch (field) {
  case Field::HOURS:
    LCD::setCursor(TIME_SET_HOURS_COLUMN, 1);
    if (isBlinkOn) {
      printTwoDigits(hours);
    } else {
      LCD::printF("  ");
    }
    break;
  case Field::MINUTES:
    LCD::setCursor(TIME_SET_MINUTES_COLUMN, 1);
    if (isBlinkOn) {
      printTwoDigits(minutes);
    } else {
      LCD::printF("  ");
    }
    break;
  case Field::DAY:
    LCD::setCursor(TIME_SET_DAY_COLUMN, 2);
    if (isBlinkOn) {
      printTwoDigits(date.day);
    } else {
      LCD::printF("  ");
    }
    break;
  case Field::MONTH:
    LCD::setCursor(TIME_SET_MONTH_COLUMN, 2);
    if (isBlinkOn) {
      printTwoDigits(date.month);
    } else {
      LCD::printF("  ");
    }
    break;
  case Field::YEAR:
    LCD::setCursor(TIME_SET_YEAR_COLUMN, 2);
    if (isBlinkOn) {
      LCD::printInt(date.year / 100U);
      printTwoDigits(static_cast<uint8_t>(date.year % 100U));
    } else {
      LCD::printF("    ");
    }
    break;
  }
}

void drawBlinkField(uint8_t hours, uint8_t minutes, const RTC::CalendarDate& date, Field field, bool isBlinkOn) {
  drawSelectedField(hours, minutes, date, field, isBlinkOn);
}

void draw(uint8_t hours, uint8_t minutes, const RTC::CalendarDate& date, Field field, bool isBlinkOn) {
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
  printTwoDigits(hours);
  LCD::printF(":");
  printTwoDigits(minutes);
  LCD::printF("        ");

  LCD::setCursor(0, 2);
  LCD::write(RUS::D);
  LCD::printF("ATA: ");
  printTwoDigits(date.day);
  LCD::printF(".");
  printTwoDigits(date.month);
  LCD::printF(".");
  LCD::printInt(date.year / 100U);
  printTwoDigits(static_cast<uint8_t>(date.year % 100U));
  LCD::printF("    ");

  drawSelectedField(hours, minutes, date, field, isBlinkOn);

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

}  // namespace TimeSetDisplay
