#include "ui/ui/ui.h"

#include <Arduino.h>

#include "config.h"
#include "display/co2_calibration/co2_calibration.h"
#include "display/time_set/time_set.h"
#include "drivers/button/button.h"
#include "drivers/lcd/lcd.h"

#include "display/main_display/main_display.h"
#include "display/plot/plot.h"
#include "display/second_dots/second_dots.h"
#include "drivers/rtc/rtc.h"
#include "logic/settings_state/settings_state.h"
#include "ui/clock_settings/clock_settings.h"
#include "ui/co2_calibration/co2_calibration.h"
#include "ui/display_mode/display_mode.h"
#include "ui/time_set/time_set.h"

namespace UI {

static Mode mode = Mode::Clock;
static bool timeSetBlinkState = false;
#if (CO2_SENSOR == 1)
static unsigned long s_lastCalibrationDrawMs = 0;
#endif  // CO2_SENSOR == 1

#if (CO2_SENSOR == 1)
static void drawCo2Calibration() {
  const Co2Calibration::State state = Co2Calibration::getState();
  const int co2 = Co2Calibration::getCO2();
  const uint16_t remainingSeconds = Co2Calibration::getRemainingSeconds();
  const uint8_t warmupPosition = Co2Calibration::getWarmupPosition();
  Co2CalibrationDisplay::drawStatus(state, co2, remainingSeconds, warmupPosition);
}
#endif  // CO2_SENSOR == 1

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

void update() {
  const Button::Event event = Button::getEvent();

  if (mode == Mode::Co2Calibration) {
#if (CO2_SENSOR == 1)
    if (Co2Calibration::getState() == Co2Calibration::State::IDLE) {
      if (event == Button::Event::SINGLE) {
        Co2Calibration::toggleConfirm();
        Co2CalibrationDisplay::drawConfirm(Co2Calibration::isConfirmYes());
      } else if (event == Button::Event::HOLD) {
        if (Co2Calibration::isConfirmYes()) {
          Co2Calibration::start();
          LCD::clear();
          Co2CalibrationDisplay::resetStatusCache();
          drawCo2Calibration();
          s_lastCalibrationDrawMs = 0;
        } else {
          ClockSettings::returnToCurrentMenuItem(mode);
          LCD::clear();
          ClockSettings::draw(mode);
        }
      }
      return;
    }

    if (event == Button::Event::HOLD) {
      Co2Calibration::cancel();
      mode = Mode::Clock;
      LCD::clear();
      MainDisplay::resetState();
      return;
    }

    Co2Calibration::update();
    const unsigned long now = millis();
    if (now - s_lastCalibrationDrawMs >= MHZ_WARMUP_ANIM_STEP_MS || event != Button::Event::NONE) {
      drawCo2Calibration();
      s_lastCalibrationDrawMs = now;
    }
#endif  // CO2_SENSOR == 1
    return;
  }

  if (mode == Mode::TimeSet) {
    if (!TimeSet::isTimeSetActive()) {
      mode = Mode::Clock;
      LCD::clear();
      MainDisplay::resetState();
      return;
    }

    TimeSet::handleTimeSetEvent(event);
    if (!TimeSet::isTimeSetActive()) {
      mode = Mode::Clock;
      LCD::clear();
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
  } else if (event == Button::Event::SINGLE || event == Button::Event::HOLD ||
             (event == Button::Event::DOUBLE && mode != Mode::Clock)) {
    isChanged = ClockSettings::handleEvent(event, mode);
  }

  if (event == Button::Event::SINGLE && mode == Mode::Clock) {
    DisplayMode::cycleMainDisplayMode();
    isChanged = true;
  } else if ((event == Button::Event::SINGLE && mode > Mode::Clock && mode <= Mode::GraphPressDay) ||
             (event == Button::Event::DOUBLE && mode == Mode::Clock)) {
    isChanged = true;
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
          (SettingsState::getVisibleData() &
           (1U << (static_cast<uint8_t>(mode) - static_cast<uint8_t>(Mode::GraphCO2Hour)))) != 0U) {
        break;
      }
    }
    isChanged = true;
  }

  if (ClockSettings::updateClockSettings(mode)) {
    LCD::clear();
    MainDisplay::resetState();
    return;
  }

  if (isChanged) {
    if (mode == Mode::Clock) {
      LCD::clear();
      MainDisplay::resetState();
    } else if (mode == Mode::TimeSet) {
      LCD::clear();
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
      PlotDisplay::redrawPlotDisplay(mode, SettingsState::getMaxOnData());
    } else if (mode == Mode::Co2Calibration) {
#if (CO2_SENSOR == 1)
      if (Co2Calibration::getState() == Co2Calibration::State::IDLE) {
        Co2CalibrationDisplay::drawConfirm(Co2Calibration::isConfirmYes());
      } else {
        LCD::clear();
        Co2CalibrationDisplay::resetStatusCache();
        drawCo2Calibration();
        s_lastCalibrationDrawMs = millis();
      }
#endif  // CO2_SENSOR == 1
    } else {
      ClockSettings::draw(mode);
    }
  } else if (mode >= Mode::LED_Mode) {
    ClockSettings::draw(mode);
  }
}

}  // namespace UI
