#include "ui/main_display/main_display.h"

#include <Arduino.h>

#include "config.h"
#include "display/display_digits/display_digits.h"
#include "drivers/lcd/lcd.h"
#include "ui/clock_display/clock_display.h"

namespace MainDisplay {

struct DisplayState {
  float temperature = -999.0F;
  int humidity = -1;
  int pressure = -1;
  int co2 = -1;
  int rain = -1;
  uint8_t mode = 255;
  bool isBigDigits = false;
  bool isInitialized = false;
};

static DisplayState s_previousState;

static void printPaddedNumber(int value, uint8_t width) {
  int digits = 1;
  int absoluteValue = value < 0 ? -value : value;
  while (absoluteValue >= 10) {
    absoluteValue /= 10;
    ++digits;
  }
  if (value < 0) {
    ++digits;
  }
  while (digits < width) {
    LCD::print(" ");
    ++digits;
  }
  LCD::printInt(value);
}

static void drawTemperature(float temperature, bool isBigDigits) {
  int tens = static_cast<int>(temperature / 10.0F);
  DisplayDigits::drawDigit(tens == 0 ? 10 : tens, 0, 0, isBigDigits);
  DisplayDigits::drawDigit(static_cast<int>(temperature) % 10, 4, 0, isBigDigits);
  DisplayDigits::drawDigit(static_cast<int>(temperature * 10.0F) % 10, 9, 0, isBigDigits);
  LCD::setCursor(7, static_cast<uint8_t>(isBigDigits ? 3 : 1));
  LCD::write(isBigDigits ? 1 : 46);
  LCD::setCursor(13, 0);
  LCD::write(239);
}

static void drawHumidity(int humidity, bool isBigDigits) {
  DisplayDigits::drawDigit(humidity / 100 == 0 ? 10 : humidity / 100, 0, 0, isBigDigits);
  DisplayDigits::drawDigit((humidity % 100) / 10 == 0 ? 0 : humidity / 10, 4, 0, isBigDigits);
  DisplayDigits::drawDigit(humidity % 10, 8, 0, isBigDigits);
  if (isBigDigits) {
    LCD::setCursor(12, 1);
    LCD::write(239);
    LCD::print("\4");
    LCD::setCursor(12, 2);
    LCD::print("\5");
    LCD::write(239);
  } else {
    LCD::setCursor(12, 1);
    LCD::print("%");
  }
}

static void drawCo2(int co2, bool isBigDigits) {
  DisplayDigits::drawDigit(co2 / 1000 == 0 ? 10 : co2 / 1000, 0, 0, isBigDigits);
  DisplayDigits::drawDigit((co2 % 1000) / 100, 4, 0, isBigDigits);
  DisplayDigits::drawDigit((co2 % 100) / 10, 8, 0, isBigDigits);
  DisplayDigits::drawDigit(co2 % 10, 12, 0, isBigDigits);
  LCD::setCursor(LCD_PLOT_COLUMN, 0);
  LCD::print("ppm");
}

static void drawPressure(int pressure, bool isBigDigits) {
  DisplayDigits::drawDigit((pressure % 1000) / 100, 0, 0, isBigDigits);
  DisplayDigits::drawDigit((pressure % 100) / 10, 4, 0, isBigDigits);
  DisplayDigits::drawDigit(pressure % 10, 8, 0, isBigDigits);
  LCD::setCursor(11, static_cast<uint8_t>(isBigDigits ? 3 : 1));
  LCD::print("mm");
}

void resetState() {
  s_previousState = DisplayState();
  ClockDisplay::resetState();
}

void draw(float temperature, int humidity, int pressure, int co2, int rain, int hours, int minutes,
          UI::MainDisplayMode mode, bool isBigDigits, bool isDotOn) {
  const bool isForceRedraw = !s_previousState.isInitialized ||
                             s_previousState.mode != static_cast<uint8_t>(mode) ||
                             s_previousState.isBigDigits != isBigDigits;
  if (isForceRedraw) {
    DisplayDigits::loadChars(isBigDigits);
    s_previousState = DisplayState();
    ClockDisplay::resetState();
  }

  if (isForceRedraw || temperature != s_previousState.temperature) {
    if (mode == UI::MainDisplayMode::Temperature) {
      drawTemperature(temperature, isBigDigits);
    } else {
      LCD::setCursor(static_cast<uint8_t>(isBigDigits && mode == UI::MainDisplayMode::CO2 ? LCD_PLOT_COLUMN : 0),
                     static_cast<uint8_t>(isBigDigits && mode != UI::MainDisplayMode::CO2 ? 0 : 2));
      const int roundedTemperature = static_cast<int>(temperature >= 0.0F ? temperature + 0.5F : temperature - 0.5F);
      printPaddedNumber(roundedTemperature, 4);
      LCD::print("%");
      LCD::write(239);
    }
    s_previousState.temperature = temperature;
  }

  if (isForceRedraw || humidity != s_previousState.humidity) {
    if (mode == UI::MainDisplayMode::Humidity) {
      drawHumidity(humidity, isBigDigits);
    } else {
      LCD::setCursor(isBigDigits ? LCD_PLOT_COLUMN : 5, isBigDigits ? 1 : 2);
      if (isBigDigits) {
        printPaddedNumber(humidity, 4);
        LCD::print("%");
      } else {
        LCD::print(" ");
        LCD::printInt(humidity);
        LCD::print("% ");
      }
    }
    s_previousState.humidity = humidity;
  }

#if (CO2_SENSOR == 1)
  if (isForceRedraw || co2 != s_previousState.co2) {
    if (mode == UI::MainDisplayMode::CO2) {
      drawCo2(co2, isBigDigits);
    } else if (isBigDigits) {
      LCD::setCursor(LCD_PLOT_COLUMN, 2);
      printPaddedNumber(co2, 4);
      LCD::print("p");
    } else {
      LCD::setCursor(11, 2);
      LCD::printInt(co2);
      LCD::print("ppm ");
    }
    s_previousState.co2 = co2;
  }
#endif

  if (isForceRedraw || pressure != s_previousState.pressure) {
    if (mode == UI::MainDisplayMode::Pressure) {
      drawPressure(pressure, isBigDigits);
    } else if (!isBigDigits || mode != UI::MainDisplayMode::CO2) {
      uint8_t row = 3;
      if (isBigDigits && mode == UI::MainDisplayMode::Humidity) {
        row = 1;
      } else if (isBigDigits && (mode == UI::MainDisplayMode::Temperature || mode == UI::MainDisplayMode::CO2)) {
        row = 0;
      }
      LCD::setCursor(isBigDigits ? LCD_PLOT_COLUMN : 0, row);
      if (isBigDigits) {
        printPaddedNumber(pressure, 4);
        LCD::print("m");
      } else {
        LCD::printInt(pressure);
        LCD::print("mm");
      }
    }
    s_previousState.pressure = pressure;
  }

  if (isForceRedraw || rain != s_previousState.rain) {
    if (!isBigDigits) {
      LCD::setCursor(5, 3);
      LCD::print(" rain     ");
      LCD::setCursor(static_cast<uint8_t>(rain < 0 ? 10 : 11), 3);
      LCD::printInt(rain);
      LCD::print("%");
    }
    s_previousState.rain = rain;
  }

  ClockDisplay::drawClock(hours, minutes, mode, isBigDigits, isDotOn);
  s_previousState.mode = static_cast<uint8_t>(mode);
  s_previousState.isBigDigits = isBigDigits;
  s_previousState.isInitialized = true;
}

}  // namespace MainDisplay