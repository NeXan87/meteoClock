#include "ui/ui/ui.h"

#include <Arduino.h>

#include "config.h"
#include "display/display/display.h"
#include "display/time_set/time_set.h"
#include "drivers/button/button.h"
#include "drivers/rtc/rtc.h"
#include "ui/clock_settings/clock_settings.h"
#include "ui/enums.h"
#include "display/main/main.h"
#include "display/plot/plot.h"
#include "display/second_dots/second_dots.h"
#include "ui/time_set/time_set.h"

namespace UI {

static Mode mode = Mode::Clock;
static bool timeSetBlinkState = false;

static TimeSetDisplay::Field getTimeSetDisplayField(TimeSet::Field field) {
  switch (field) {
  case TimeSet::Field::HOURS:
    return TimeSetDisplay::Field::HOURS;
  case TimeSet::Field::MINUTES:
    return TimeSetDisplay::Field::MINUTES;
  case TimeSet::Field::DAY:
    return TimeSetDisplay::Field::DAY;
  case TimeSet::Field::MONTH:
    return TimeSetDisplay::Field::MONTH;
  case TimeSet::Field::YEAR:
    return TimeSetDisplay::Field::YEAR;
  }
  return TimeSetDisplay::Field::HOURS;
}

uint8_t currentMode() {
  return static_cast<uint8_t>(mode);
}

void init() {
  ClockSettings::initClockSettings();
}

void tick() {
  const Button::Event event = Button::getEvent();

  if (mode == Mode::TimeSet) {
    if (!TimeSet::isTimeSetActive()) {
      mode = Mode::Clock;
      Display::clear();
      MainDisplay::resetState();
      return;
    }

    TimeSet::handleTimeSetEvent(event);
    if (!TimeSet::isTimeSetActive()) {
      mode = Mode::Clock;
      Display::clear();
      MainDisplay::resetState();
      return;
    }

    const uint8_t seconds = static_cast<uint8_t>(RTC::getSeconds());
    const bool blinkOn = SecondDots::isOn(seconds);
    uint8_t hours = 0;
    uint8_t minutes = 0;
    RTC::CalendarDate date = {};
    TimeSet::Field field = TimeSet::Field::HOURS;
    TimeSet::getValues(hours, minutes, date, field);
    const TimeSetDisplay::Field displayField = getTimeSetDisplayField(field);
    if (event != Button::Event::NONE) {
      TimeSetDisplay::draw(hours, minutes, date, displayField, blinkOn);
      timeSetBlinkState = blinkOn;
    } else if (blinkOn != timeSetBlinkState) {
      TimeSetDisplay::drawBlinkField(hours, minutes, date, displayField, blinkOn);
      timeSetBlinkState = blinkOn;
    }
    return;
  }

  bool isChanged = false;
  if (event == Button::Event::TRIPLE && mode == Mode::Clock) {
    mode = Mode::Menu;
    ClockSettings::openMenu();
    isChanged = true;
  } else if (event == Button::Event::SINGLE || event == Button::Event::DOUBLE || event == Button::Event::HOLD) {
    isChanged = ClockSettings::handleEvent(event, mode);
  }

  if (event == Button::Event::SINGLE && mode < Mode::LED_Mode) {
    while (true) {
      mode = static_cast<Mode>(static_cast<uint8_t>(mode) + 1U);
      if (mode > Mode::GraphPressDay) {
        mode = Mode::Clock;
      }
#if (CO2_SENSOR == 0)
      if (mode == Mode::GraphCO2Hour) {
        mode = Mode::GraphHumHour;
      }
#endif
      if (mode == Mode::Clock ||
          (ClockSettings::getVisibleData() &
           (1U << (static_cast<uint8_t>(mode) - static_cast<uint8_t>(Mode::GraphCO2Hour)))) != 0U) {
        break;
      }
    }
    isChanged = true;
  }

  if (ClockSettings::updateClockSettings(mode)) {
    Display::clear();
    MainDisplay::resetState();
    return;
  }

  if (isChanged) {
    if (mode == Mode::Clock) {
      Display::clear();
      MainDisplay::resetState();
    } else if (mode == Mode::TimeSet) {
      Display::clear();
      const uint8_t seconds = static_cast<uint8_t>(RTC::getSeconds());
      timeSetBlinkState = SecondDots::isOn(seconds);
      uint8_t hours = 0;
      uint8_t minutes = 0;
      RTC::CalendarDate date = {};
      TimeSet::Field field = TimeSet::Field::HOURS;
      TimeSet::getValues(hours, minutes, date, field);
      const TimeSetDisplay::Field displayField = getTimeSetDisplayField(field);
      TimeSetDisplay::draw(hours, minutes, date, displayField, timeSetBlinkState);
    } else if (mode <= Mode::GraphPressDay) {
      PlotDisplay::redrawPlotDisplay(mode, ClockSettings::getMaxOnData());
    } else {
      ClockSettings::draw(mode);
    }
  } else if (mode >= Mode::LED_Mode) {
    ClockSettings::draw(mode);
  }
}

}  // namespace UI