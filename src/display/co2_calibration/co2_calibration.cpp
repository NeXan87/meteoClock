#include "./co2_calibration.h"

#include "display/rus_chars/rus_chars.h"
#include "display/value_screens/value_screens.h"
#include "drivers/lcd/lcd.h"
#include "utils/helpers.h"

namespace Co2CalibrationDisplay {

namespace {

constexpr uint8_t CO2_DASH_COLUMNS[CO2_WARMUP_DIGITS] = {5, 6, 7, 8};
Co2Calibration::State s_previousCountdownState = Co2Calibration::State::IDLE;
Co2Calibration::State s_previousStatusState = Co2Calibration::State::IDLE;
uint16_t s_previousRemainingSeconds = UINT16_MAX;

void drawWarmupStatus() {
  LCD::write(RUS::P);
  LCD::printF("PO");
  LCD::write(RUS::G);
  LCD::printF("PEB");
}

void drawRunningStatus() {
  LCD::printF("B ");
  LCD::write(RUS::P);
  LCD::printF("PO");
  LCD::write(RUS::TS);
  LCD::printF("ECCE");
}

void drawCompleteStatus() {
  LCD::write(RUS::G);
  LCD::printF("OTOBO");
}

void drawErrorStatus() {
  LCD::printF("O");
  LCD::write(RUS::SH);
  LCD::write(RUS::I);
  LCD::write(RUS::B);
  LCD::printF("KA");
}

void drawCountdown(uint16_t remainingSeconds) {
  const bool isTimerStateChanged = s_previousCountdownState != Co2Calibration::State::WARMUP &&
                                   s_previousCountdownState != Co2Calibration::State::RUNNING;
  if (isTimerStateChanged) {
    LCD::setCursor(0, 3);
    LCD::printF("OCTA");
    LCD::write(RUS::L);
    LCD::printF("OC");
    LCD::write(RUS::sft);
    LCD::printF(": ");
    s_previousRemainingSeconds = UINT16_MAX;
  }
  if (remainingSeconds == s_previousRemainingSeconds) {
    return;
  }
  const uint8_t minutes = static_cast<uint8_t>(remainingSeconds / 60U);
  const uint8_t seconds = static_cast<uint8_t>(remainingSeconds % 60U);
  LCD::setCursor(10, 3);
  if (minutes < 10) {
    LCD::printF("0");
  }
  LCD::printInt(minutes);
  LCD::printF(":");
  if (seconds < 10) {
    LCD::printF("0");
  }
  LCD::printInt(seconds);
  s_previousRemainingSeconds = remainingSeconds;
}

}  // namespace

void drawCalibrationLabel(bool isWithColon) {
  LCD::printF("KA");
  LCD::write(RUS::L);
  LCD::write(RUS::I);
  LCD::write(RUS::B);
  LCD::printF("POBKA CO2");
  if (isWithColon) {
    LCD::printF(":");
  }
}

void drawConfirm(bool isYes) {
  LCD::clear();
  LCD::setCursor(0, 0);
  LCD::printF("KA");
  LCD::write(RUS::L);
  LCD::write(RUS::I);
  LCD::write(RUS::B);
  LCD::printF("POBAT");
  LCD::write(RUS::sft);
  LCD::printF("?");
  LCD::setCursor(0, 1);
  Utils::drawYesNo(isYes);
}

void drawStatus(Co2Calibration::State state, int co2, uint16_t remainingSeconds, uint8_t warmupPosition) {
  LCD::setCursor(0, 0);
  drawCalibrationLabel(true);
  LCD::printF("     ");

  if (state != s_previousStatusState) {
    LCD::setCursor(0, 1);
    LCD::printF("CTAT");
    LCD::write(RUS::U);
    LCD::printF("C: ");
    switch (state) {
    case Co2Calibration::State::WARMUP:
      drawWarmupStatus();
      break;
    case Co2Calibration::State::RUNNING:
      drawRunningStatus();
      break;
    case Co2Calibration::State::COMPLETE:
      drawCompleteStatus();
      break;
    case Co2Calibration::State::ERROR:
      drawErrorStatus();
      break;
    case Co2Calibration::State::IDLE:
      break;
    }
    LCD::printF("          ");
    s_previousStatusState = state;
  }

  LCD::setCursor(0, 2);
  LCD::printF("CO2: ");
  if (state == Co2Calibration::State::WARMUP) {
    LCD::setCursor(5, 2);
    ValueScreens::printDashes(nullptr, CO2_WARMUP_DIGITS, true, warmupPosition);
  } else if (co2 >= 0) {
    LCD::printInt(co2);
    LCD::printF(" ppm");
  } else {
    LCD::setCursor(5, 2);
    ValueScreens::printDashes(CO2_DASH_COLUMNS, CO2_WARMUP_DIGITS, false, 0);
  }
  LCD::printF("          ");

  if (state == Co2Calibration::State::WARMUP || state == Co2Calibration::State::RUNNING) {
    drawCountdown(remainingSeconds);
    s_previousCountdownState = state;
  } else {
    LCD::setCursor(0, 3);
    LCD::printF("                    ");
    s_previousCountdownState = state;
    s_previousRemainingSeconds = UINT16_MAX;
  }
}

}  // namespace Co2CalibrationDisplay
