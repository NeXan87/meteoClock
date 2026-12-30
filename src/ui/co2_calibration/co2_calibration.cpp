#include "./co2_calibration.h"

#include <Arduino.h>

#include "config.h"
#include "drivers/mhz19/mhz19.h"
#include "logic/led_controller/led_controller.h"

#if (CO2_SENSOR == 1)

namespace Co2Calibration {

static State s_state = State::IDLE;
static unsigned long s_startedMs = 0;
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

static void beginRunning(unsigned long now) {
  s_startedMs = now;
  s_state = State::RUNNING;
  MHZ19::setAutoCalibration(false);
  LEDController::setCalibrationBlink(LEDController::CalibrationColor::Red);
}

static void acceptReading(int value, unsigned long now) {
  if (value < CO2_CALIBRATION_MIN_PPM || value > CO2_CALIBRATION_MAX_PPM) {
    MHZ19::setAutoCalibration(false);
    LEDController::setCalibrationBlink(LEDController::CalibrationColor::Red);
    s_state = State::ERROR;
    return;
  }
  s_co2 = value;
  if (s_state != State::RUNNING) {
    beginRunning(now);
  }
}

void start() {
  const MHZ19::SensorStatus status = MHZ19::getStatus();
  s_co2 = MHZ19::getCO2();
  if (status == MHZ19::SensorStatus::WARMUP) {
    s_state = State::WARMUP;
    LEDController::setCalibrationBlink(LEDController::CalibrationColor::Blue);
    return;
  }
  s_state = State::IDLE;
  if (status != MHZ19::SensorStatus::OK) {
    beginRunning(millis());
    return;
  }
  acceptReading(s_co2, millis());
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
  if (s_state == State::RUNNING && now - s_startedMs >= CO2_CALIBRATION_DURATION_MS) {
    MHZ19::setAutoCalibration(false);
    LEDController::setCalibrationBlink(LEDController::CalibrationColor::Green);
    s_state = State::COMPLETE;
    return;
  }

  const int value = MHZ19::getCO2();
  const MHZ19::SensorStatus status = MHZ19::getStatus();
  if (status != MHZ19::SensorStatus::OK) {
    // После завершения прогрева ошибка чтения трактуется как «свежий воздух».
    const bool isWarmupJustFinished = status == MHZ19::SensorStatus::ERROR && s_state == State::WARMUP;
    if (isWarmupJustFinished) {
      beginRunning(now);
    }
    return;
  }
  acceptReading(value, now);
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

#endif  // CO2_SENSOR == 1
