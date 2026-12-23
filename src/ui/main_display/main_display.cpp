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
  // Ширины полей показателей на малых часах: задают автоматические позиции соседей и стирание следов.
  uint8_t temperatureFieldWidth = 0;
  uint8_t humidityFieldWidth = 0;
  uint8_t co2FieldWidth = 0;
  uint8_t pressureFieldWidth = 0;
  uint8_t rainFieldWidth = 0;
};

static DisplayState s_previousState;

// Зазор между показателями на малых часах в столбцах.
static constexpr uint8_t VALUE_GAP_COLUMNS = 2;

static uint8_t getNumberWidth(int value) {
  uint8_t width = 1;
  int absoluteValue = value < 0 ? -value : value;
  while (absoluteValue >= 10) {
    absoluteValue /= 10;
    ++width;
  }
  if (value < 0) {
    ++width;
  }
  return width;
}

static void printPaddedNumber(int value, uint8_t width) {
  uint8_t numberWidth = getNumberWidth(value);
  while (numberWidth < width) {
    LCD::print(" ");
    ++numberWidth;
  }
  LCD::printInt(value);
}

// Заполняет диапазон столбцов одной строки пробелами (границы включительно); пустой диапазон пропускается.
static void clearRowRange(int startColumn, int endColumn, int row) {
  if (startColumn > endColumn) {
    return;
  }
  LCD::setCursor(static_cast<uint8_t>(startColumn), static_cast<uint8_t>(row));
  for (int column = startColumn; column <= endColumn; ++column) {
    LCD::print(" ");
  }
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
  const bool isForceRedraw = !s_previousState.isInitialized || s_previousState.mode != static_cast<uint8_t>(mode) ||
                             s_previousState.isBigDigits != isBigDigits;
  if (isForceRedraw) {
    DisplayDigits::loadChars(isBigDigits);
    s_previousState = DisplayState();
    ClockDisplay::resetState();
  }

  const int roundedTemperature = static_cast<int>(temperature >= 0.0F ? temperature + 0.5F : temperature - 0.5F);
  // Ширины полей значений вместе с единицами («°», «%», «ppm», «mm»): от них зависят позиции соседей.
  const int temperatureFieldWidth = getNumberWidth(roundedTemperature) + 1;
  const int humidityFieldWidth = getNumberWidth(humidity) + 1;
  const int co2FieldWidth = getNumberWidth(co2) + 3;
  const int pressureFieldWidth = getNumberWidth(pressure) + 2;
  const int rainFieldWidth = getNumberWidth(rain) + 6;
  const int humidityColumn = temperatureFieldWidth + VALUE_GAP_COLUMNS;
  const int co2Column = humidityColumn + humidityFieldWidth + VALUE_GAP_COLUMNS;
  int rainColumn = pressureFieldWidth + VALUE_GAP_COLUMNS;
  if (rainColumn + rainFieldWidth > LCD_PLOT_COLUMN) {
    rainColumn = LCD_PLOT_COLUMN - rainFieldWidth;
  }
  // Геометрия прошлой отрисовки — снимается до обновления состояния в текущем цикле.
  const int previousTemperatureWidth = s_previousState.temperatureFieldWidth;
  const int previousHumidityWidth = s_previousState.humidityFieldWidth;
  const int previousCo2Width = s_previousState.co2FieldWidth;
  const int previousPressureWidth = s_previousState.pressureFieldWidth;
  const int previousRainWidth = s_previousState.rainFieldWidth;
  const bool isTemperatureWidthChanged = temperatureFieldWidth != previousTemperatureWidth;
  const bool isHumidityWidthChanged = humidityFieldWidth != previousHumidityWidth;
  const bool isPressureWidthChanged = pressureFieldWidth != previousPressureWidth;
  const bool isHumidityPositionShifted = !isBigDigits && isTemperatureWidthChanged;
  const bool isCo2PositionShifted = !isBigDigits && (isTemperatureWidthChanged || isHumidityWidthChanged);
  const bool isRainPositionShifted = !isBigDigits && isPressureWidthChanged;
  const bool isHumidityRedrawRequired =
      isForceRedraw || humidity != s_previousState.humidity || isHumidityPositionShifted;
  const bool isCo2RedrawRequired = isForceRedraw || co2 != s_previousState.co2 || isCo2PositionShifted;
  const bool isRainRedrawRequired = isForceRedraw || rain != s_previousState.rain || isRainPositionShifted;

  if (isForceRedraw || temperature != s_previousState.temperature) {
    if (mode == UI::MainDisplayMode::Temperature) {
      drawTemperature(temperature, isBigDigits);
    } else {
      const bool isTemperatureTopRow = isBigDigits && mode != UI::MainDisplayMode::CO2;
      LCD::setCursor(static_cast<uint8_t>(isBigDigits ? LCD_PLOT_COLUMN : 0),
                     static_cast<uint8_t>(isTemperatureTopRow ? 0 : 2));
      if (isBigDigits) {
        printPaddedNumber(roundedTemperature, 4);
        LCD::write(239);
      } else {
        LCD::printInt(roundedTemperature);
        LCD::write(239);
        clearRowRange(temperatureFieldWidth, previousTemperatureWidth - 1, 2);
      }
    }
    s_previousState.temperature = temperature;
    if (!isBigDigits) {
      s_previousState.temperatureFieldWidth = static_cast<uint8_t>(temperatureFieldWidth);
    }
  }

  if (isHumidityRedrawRequired) {
    if (mode == UI::MainDisplayMode::Humidity) {
      drawHumidity(humidity, isBigDigits);
    } else {
      if (isBigDigits) {
        LCD::setCursor(LCD_PLOT_COLUMN, 1);
        printPaddedNumber(humidity, 4);
        LCD::print("%");
      } else {
        const int previousHumidityColumn = previousTemperatureWidth + VALUE_GAP_COLUMNS;
        if (!isForceRedraw && humidityColumn > previousHumidityColumn) {
          clearRowRange(previousHumidityColumn, humidityColumn - 1, 2);
        }
        LCD::setCursor(humidityColumn, 2);
        LCD::printInt(humidity);
        LCD::print("%");
        clearRowRange(humidityColumn + humidityFieldWidth, previousHumidityColumn + previousHumidityWidth - 1, 2);
      }
    }
    s_previousState.humidity = humidity;
    if (!isBigDigits) {
      s_previousState.humidityFieldWidth = static_cast<uint8_t>(humidityFieldWidth);
    }
  }

#if (CO2_SENSOR == 1)
  if (isCo2RedrawRequired) {
    if (mode == UI::MainDisplayMode::CO2) {
      drawCo2(co2, isBigDigits);
    } else if (isBigDigits) {
      LCD::setCursor(LCD_PLOT_COLUMN, 2);
      printPaddedNumber(co2, 4);
      LCD::print("p");
    } else {
      const int previousCo2Column =
          previousTemperatureWidth + VALUE_GAP_COLUMNS + previousHumidityWidth + VALUE_GAP_COLUMNS;
      if (!isForceRedraw && co2Column > previousCo2Column) {
        clearRowRange(previousCo2Column, co2Column - 1, 2);
      }
      LCD::setCursor(co2Column, 2);
      LCD::printInt(co2);
      LCD::print("ppm");
      clearRowRange(co2Column + co2FieldWidth, previousCo2Column + previousCo2Width - 1, 2);
    }
    s_previousState.co2 = co2;
    if (!isBigDigits) {
      s_previousState.co2FieldWidth = static_cast<uint8_t>(co2FieldWidth);
    }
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
        clearRowRange(pressureFieldWidth, previousPressureWidth - 1, 3);
      }
    }
    s_previousState.pressure = pressure;
    if (!isBigDigits) {
      s_previousState.pressureFieldWidth = static_cast<uint8_t>(pressureFieldWidth);
    }
  }

  if (isRainRedrawRequired) {
    if (!isBigDigits) {
      const int previousRainColumn = previousPressureWidth + VALUE_GAP_COLUMNS;
      if (!isForceRedraw && rainColumn > previousRainColumn) {
        clearRowRange(previousRainColumn, rainColumn - 1, 3);
      }
      LCD::setCursor(rainColumn, 3);
      LCD::print("rain ");
      LCD::printInt(rain);
      LCD::print("%");
      clearRowRange(rainColumn + rainFieldWidth, previousRainColumn + previousRainWidth - 1, 3);
      s_previousState.rainFieldWidth = static_cast<uint8_t>(rainFieldWidth);
    }
    s_previousState.rain = rain;
  }

  ClockDisplay::drawClock(hours, minutes, mode, isBigDigits, isDotOn);
  s_previousState.mode = static_cast<uint8_t>(mode);
  s_previousState.isBigDigits = isBigDigits;
  s_previousState.isInitialized = true;
}

}  // namespace MainDisplay