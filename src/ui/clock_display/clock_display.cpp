#include "ui/clock_display/clock_display.h"

#include "config.h"
#include "display/display_digits/display_digits.h"
#include "drivers/lcd/lcd.h"

#ifndef CHAR_DOT_BIG
#define CHAR_DOT_BIG 223
#endif
#ifndef CHAR_SPACE
#define CHAR_SPACE 32
#endif
#ifndef CHAR_COLON_ALT
#define CHAR_COLON_ALT 58
#endif

namespace ClockDisplay {

static int s_previousHours = -1;
static int s_previousMinutes = -1;
static uint8_t s_previousMode = 255;
static bool s_previousDotOn = false;
static bool s_previousBigDigits = false;
static bool s_isInitialized = false;

void resetState() {
  s_isInitialized = false;
}

void drawClock(int hours, int minutes, UI::MainDisplayMode mode, bool isBigDigits, bool isDotOn) {
  const bool isMainTimeMode = mode == UI::MainDisplayMode::Time;
  const bool isModeChanged = !s_isInitialized || s_previousMode != static_cast<uint8_t>(mode) ||
                             s_previousBigDigits != isBigDigits;

  if (isModeChanged || hours != s_previousHours || minutes != s_previousMinutes) {
    if (isMainTimeMode) {
      if (hours <= 23 && minutes <= 59) {
        DisplayDigits::drawDigit(hours / 10, 0, 0, isBigDigits);
        DisplayDigits::drawDigit(hours % 10, 4, 0, isBigDigits);
        DisplayDigits::drawDigit(minutes / 10, 8, 0, isBigDigits);
        DisplayDigits::drawDigit(minutes % 10, 12, 0, isBigDigits);
      }
    } else {
      LCD::setCursor(LCD_PLOT_COLUMN, 3);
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

  const byte dotCode = isDotOn ? CHAR_DOT_BIG : CHAR_SPACE;
  if (isModeChanged || isDotOn != s_previousDotOn) {
    if (isMainTimeMode) {
      LCD::setCursor(7, isBigDigits ? 2 : 0);
      LCD::write(dotCode);
      LCD::setCursor(7, 1);
      LCD::write(dotCode);
    } else {
      const byte compactDotCode = isDotOn ? CHAR_COLON_ALT : CHAR_SPACE;
      LCD::setCursor(LCD_PLOT_COLUMN + 2, 3);
      LCD::write(compactDotCode);
    }
  }

  s_previousHours = hours;
  s_previousMinutes = minutes;
  s_previousMode = static_cast<uint8_t>(mode);
  s_previousDotOn = isDotOn;
  s_previousBigDigits = isBigDigits;
  s_isInitialized = true;
}

}  // namespace ClockDisplay