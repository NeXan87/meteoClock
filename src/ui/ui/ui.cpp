#include "ui/ui/ui.h"

#include <Arduino.h>

#include "config.h"
#include "display/display/display.h"
#include "drivers/button/button.h"
#include "drivers/rtc/rtc.h"
#include "ui/clock_settings/clock_settings.h"
#include "ui/enums.h"
#include "ui/main_display/main_display.h"
#include "ui/plot_display/plot_display.h"
#include "ui/time_set/time_set.h"

namespace UI {

static Mode mode = Mode::Clock;
static bool timeSetBlinkState = false;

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

    const bool blinkOn = RTC::isDotOn();
    if (event != Button::Event::NONE) {
      TimeSet::draw(blinkOn);
      timeSetBlinkState = blinkOn;
    } else if (blinkOn != timeSetBlinkState) {
      TimeSet::drawBlinkField(blinkOn);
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
      timeSetBlinkState = RTC::isDotOn();
      TimeSet::draw(timeSetBlinkState);
    } else if (mode <= Mode::GraphPressDay) {
      PlotDisplay::redrawPlotDisplay(mode);
    } else {
      ClockSettings::draw(mode);
    }
  } else if (mode >= Mode::LED_Mode) {
    ClockSettings::draw(mode);
  }
}

}  // namespace UI