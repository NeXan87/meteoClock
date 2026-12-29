#include "./clock.h"

#include "config.h"
#include "display/digits/digits.h"
#include "drivers/lcd/lcd.h"

namespace ClockDisplay {

static uint8_t s_previousHours = 255;    // 255 — ещё не отрисовывалось
static uint8_t s_previousMinutes = 255;  // 255 — ещё не отрисовывалось
static uint8_t s_previousMode = 255;
static bool s_isPreviousBigDigits = false;
static bool s_isInitialized = false;

void resetState() {
  s_isInitialized = false;
}

void draw(uint8_t hours, uint8_t minutes, UI::MainDisplayMode mode, bool isBigDigits) {
  const bool isMainTimeMode = mode == UI::MainDisplayMode::Time;
  const bool isModeChanged =
      !s_isInitialized || s_previousMode != static_cast<uint8_t>(mode) || s_isPreviousBigDigits != isBigDigits;

  if (isModeChanged || hours != s_previousHours || minutes != s_previousMinutes) {
    if (isMainTimeMode) {
      if (hours <= 23 && minutes <= 59) {
        DisplayDigits::draw(hours / 10, 0, 0, isBigDigits);
        DisplayDigits::draw(hours % 10, 4, 0, isBigDigits);
        DisplayDigits::draw(minutes / 10, 8, 0, isBigDigits);
        DisplayDigits::draw(minutes % 10, 12, 0, isBigDigits);
      }
    } else {
      LCD::setCursor(LCD_PLOT_COLUMN, isBigDigits ? 3 : 0);
      if (hours / 10 == 0) {
        LCD::printF("0");
      }
      LCD::printInt(hours);
      LCD::printF(":");
      if (minutes / 10 == 0) {
        LCD::printF("0");
      }
      LCD::printInt(minutes);
    }
  }

  s_previousHours = hours;
  s_previousMinutes = minutes;
  s_previousMode = static_cast<uint8_t>(mode);
  s_isPreviousBigDigits = isBigDigits;
  s_isInitialized = true;
}

}  // namespace ClockDisplay
