#include "./co2_calibration.h"

#include <Arduino.h>

#include "config.h"
#include "drivers/mhz19/mhz19.h"
#include "logic/led_controller/led_controller.h"

namespace Co2Calibration {

static State s_state = State::IDLE;
static unsigned long s_startedMs = 0;
static unsigned long s_lastReadMs = 0;
static int s_co2 = -1;
static bool s_isConfirmYes = false;

void beginConfirm() {
  s_isConfirmYes = false;
}

void toggleConfirm() {
  s_isConfirmYes = !s_isConfirmYes;
}

bool isConfirmYes() {
  return s_isConfirmYes;
}

void start() {
  s_state = State::WARMUP;
  s_startedMs = 0;
  s_lastReadMs = 0;
  s_co2 = -1;
  LEDController::setCalibrationBlink(LEDController::CalibrationColor::Blue);
}

void cancel() {
  MHZ19::setAutoCalibration(false);
  LEDController::stopCalibrationBlink();
  s_state = State::IDLE;
}

void update() {
  if (s_state != State::WARMUP && s_state != State::RUNNING) {
    return;
  }

  const unsigned long now = millis();
  const int value = MHZ19::getCO2();
  if (s_state == State::WARMUP && value < 0) {
    if (now < MHZ_WARMUP_TIME_MS) {
      return;
    }
    MHZ19::setAutoCalibration(false);
    LEDController::setCalibrationBlink(LEDController::CalibrationColor::Red);
    s_state = State::ERROR;
    return;
  }

  if (s_state == State::WARMUP || now - s_lastReadMs >= SENS_TIME) {
    if (value < CO2_CALIBRATION_MIN_PPM || value > CO2_CALIBRATION_MAX_PPM) {
      MHZ19::setAutoCalibration(false);
      LEDController::setCalibrationBlink(LEDController::CalibrationColor::Red);
      s_state = State::ERROR;
      return;
    }
    s_co2 = value;
    s_lastReadMs = now;
  }

  if (s_state == State::WARMUP) {
    MHZ19::setAutoCalibration(true);
    LEDController::setCalibrationBlink(LEDController::CalibrationColor::Red);
    s_startedMs = now;
    s_state = State::RUNNING;
    return;
  }

  if (now - s_startedMs >= CO2_CALIBRATION_DURATION_MS) {
    MHZ19::setAutoCalibration(false);
    LEDController::setCalibrationBlink(LEDController::CalibrationColor::Green);
    s_state = State::COMPLETE;
  }
}

State getState() {
  return s_state;
}

uint16_t getRemainingSeconds() {
  if (s_state != State::RUNNING) {
    return static_cast<uint16_t>(CO2_CALIBRATION_DURATION_MS / 1000UL);
  }
  const unsigned long elapsedMs = millis() - s_startedMs;
  if (elapsedMs >= CO2_CALIBRATION_DURATION_MS) {
    return 0;
  }
  return static_cast<uint16_t>((CO2_CALIBRATION_DURATION_MS - elapsedMs + 999UL) / 1000UL);
}

int getCO2() {
  return s_co2;
}

uint8_t getWarmupPosition() {
  const unsigned long phase = (millis() / MHZ_WARMUP_ANIM_STEP_MS) % CO2_WARMUP_PHASES;
  return static_cast<uint8_t>(phase < CO2_WARMUP_DIGITS ? phase : CO2_WARMUP_PHASES - phase);
}

}  // namespace Co2Calibration