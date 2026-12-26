#include "./second_dots.h"

#include "config.h"
#include "drivers/lcd/lcd.h"
#include "drivers/rtc/rtc.h"

namespace SecondDots {

static uint8_t s_previousSeconds = 0;
static uint8_t s_previousMode = 0;
static bool s_isPreviousBigDigits = false;
static bool s_isPreviousRtcError = false;
static bool s_isInitialized = false;

bool isOn(uint8_t seconds) {
  // При сбое RTC разделитель светится постоянно, не мигая.
  const bool isRtcError = !RTC::isReady();
  return isRtcError || seconds % SECOND_DOTS_PHASE_COUNT == 0;
}

void resetState() {
  s_isInitialized = false;
}

void draw(UI::MainDisplayMode mode, bool isBigDigits, uint8_t seconds) {
  const bool isModeChanged =
      !s_isInitialized || s_previousMode != static_cast<uint8_t>(mode) || s_isPreviousBigDigits != isBigDigits;
  const bool isSecondChanged = !s_isInitialized || s_previousSeconds != seconds;
  const bool isRtcError = !RTC::isReady();
  const bool isRtcErrorChanged = !s_isInitialized || s_isPreviousRtcError != isRtcError;

  if (isModeChanged || isSecondChanged || isRtcErrorChanged) {
    const byte dotCode = isOn(seconds) ? LCD_CHAR_DOT_BIG : LCD_CHAR_SPACE;

    if (mode == UI::MainDisplayMode::Time) {
      LCD::setCursor(7, isBigDigits ? 2 : 0);
      LCD::write(dotCode);
      LCD::setCursor(7, 1);
      LCD::write(dotCode);
    } else {
      const byte compactDotCode = isOn(seconds) ? LCD_CHAR_COLON : LCD_CHAR_SPACE;
      LCD::setCursor(LCD_PLOT_COLUMN + 2, 3);
      LCD::write(compactDotCode);
    }
  }

  s_previousSeconds = seconds;
  s_previousMode = static_cast<uint8_t>(mode);
  s_isPreviousBigDigits = isBigDigits;
  s_isPreviousRtcError = isRtcError;
  s_isInitialized = true;
}

}  // namespace SecondDots
