#include "./second_dots.h"

#include <Arduino.h>

#include "config.h"
#include "drivers/lcd/lcd.h"
#include "drivers/rtc/rtc.h"

namespace SecondDots {

static uint8_t s_phaseSeconds = 0;
static unsigned long s_phaseStartMs = 0;
static bool s_isPhaseTracked = false;
static bool s_isPreviousOn = false;
static uint8_t s_previousMode = 0;
static bool s_isPreviousBigDigits = false;
static bool s_isPreviousRtcError = false;
static bool s_isInitialized = false;

bool isOn(uint8_t seconds) {
  // При сбое RTC разделитель светится постоянно, не мигая.
  const bool isRtcError = !RTC::isReady();
  if (isRtcError) {
    return true;
  }

  // Фаза привязана к моменту смены секунды RTC: пока с момента смены
  // не прошло SECOND_DOTS_PHASE_MS — горит, остальную секунду — гаснет.
  const unsigned long tickMs = millis();
  if (!s_isPhaseTracked || s_phaseSeconds != seconds) {
    s_phaseSeconds = seconds;
    s_phaseStartMs = tickMs;
    s_isPhaseTracked = true;
  }
  return tickMs - s_phaseStartMs < SECOND_DOTS_PHASE_MS;
}

void resetState() {
  s_isInitialized = false;
}

void draw(UI::MainDisplayMode mode, bool isBigDigits, uint8_t seconds) {
  const bool isOnState = isOn(seconds);
  const bool isModeChanged =
      !s_isInitialized || s_previousMode != static_cast<uint8_t>(mode) || s_isPreviousBigDigits != isBigDigits;
  const bool isOnChanged = !s_isInitialized || s_isPreviousOn != isOnState;
  const bool isRtcError = !RTC::isReady();
  const bool isRtcErrorChanged = !s_isInitialized || s_isPreviousRtcError != isRtcError;

  if (isModeChanged || isOnChanged || isRtcErrorChanged) {
    const byte dotCode = isOnState ? LCD_CHAR_DOT_BIG : LCD_CHAR_SPACE;

    if (mode == UI::MainDisplayMode::Time) {
      LCD::setCursor(7, isBigDigits ? 2 : 0);
      LCD::write(dotCode);
      LCD::setCursor(7, 1);
      LCD::write(dotCode);
    } else {
      const byte compactDotCode = isOnState ? LCD_CHAR_COLON : LCD_CHAR_SPACE;
      LCD::setCursor(LCD_PLOT_COLUMN + 2, isBigDigits ? 3 : 0);
      LCD::write(compactDotCode);
    }
  }

  s_isPreviousOn = isOnState;
  s_previousMode = static_cast<uint8_t>(mode);
  s_isPreviousBigDigits = isBigDigits;
  s_isPreviousRtcError = isRtcError;
  s_isInitialized = true;
}

}  // namespace SecondDots
