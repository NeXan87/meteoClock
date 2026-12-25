#include "./main_display.h"

#include "display/clock/clock.h"
#include "display/custom_chars/custom_chars.h"
#include "display/second_dots/second_dots.h"
#include "display/side_values/side_values.h"


namespace MainDisplay {

namespace {
// Кэш разметки главного экрана: определяет необходимость полной перерисовки.
struct DisplayState {
  uint8_t mode = 255;
  bool isBigDigits = false;
  bool isInitialized = false;
};

DisplayState s_previousState;
}  // namespace

void resetState() {
  s_previousState = DisplayState();
  SideValues::resetState();
  ClockDisplay::resetState();
  SecondDots::resetState();
}

void draw(float temperature, int humidity, int pressure, int co2, int rain, int hours, int minutes,
          UI::MainDisplayMode mode, bool isBigDigits, uint8_t seconds) {
  const bool isForceRedraw = !s_previousState.isInitialized || s_previousState.mode != static_cast<uint8_t>(mode) ||
                             s_previousState.isBigDigits != isBigDigits;

  if (isForceRedraw) {
    CustomChars::loadDigitChars(isBigDigits);
    s_previousState = DisplayState();
    SideValues::resetState();
    ClockDisplay::resetState();
    SecondDots::resetState();
  }

  SideValues::draw(temperature, humidity, pressure, co2, rain, mode, isBigDigits, isForceRedraw);
  ClockDisplay::draw(hours, minutes, mode, isBigDigits);
  SecondDots::draw(mode, isBigDigits, seconds);
  s_previousState.mode = static_cast<uint8_t>(mode);
  s_previousState.isBigDigits = isBigDigits;
  s_previousState.isInitialized = true;
}

}  // namespace MainDisplay
