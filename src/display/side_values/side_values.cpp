#include "./side_values.h"

#include "config.h"

#include "display/rus_chars/rus_chars.h"
#include "display/text_utils/text_utils.h"
#include "display/value_screens/value_screens.h"
#include "drivers/bme280/bme280.h"
#include "drivers/lcd/lcd.h"
#include "drivers/rtc/rtc.h"

namespace SideValues {
namespace {
struct DisplayState {
  int16_t temperature = -9999;
  uint8_t humidity = 255;
  int16_t pressure = -1;
  int16_t co2 = -1;
  uint8_t rain = 255;
  uint8_t warmupPosition = 255;
  bool isReady = false;
  RTC::CalendarDate date = {};
};

DisplayState s_previousState;

void printTwoDigits(uint8_t value) {
  if (value < 10) {
    LCD::printF("0");
  }
  LCD::printInt(value);
}

void drawDate(const RTC::CalendarDate& date) {
  LCD::setCursor(0, 2);
  if (date.year == 0) {
    LCD::printF("--.--.----");
    return;
  }
  printTwoDigits(date.day);
  LCD::printF(".");
  printTwoDigits(date.month);
  LCD::printF(".");
  LCD::printInt(date.year);
}

int roundToWholeDegrees(int16_t temperature) {
  return temperature >= 0 ? (temperature + 5) / 10 : (temperature - 5) / 10;
}

// Правый столбец на экране времени и область графика используют одинаковое поле.
void printPlotNumber(int value, uint8_t row, bool isReady) {
  LCD::setCursor(LCD_PLOT_COLUMN, row);
  if (isReady) {
    DisplayTextUtils::printPaddedNumber(value, LCD_PLOT_FIELD_WIDTH);
  } else {
    DisplayTextUtils::clearRowRange(LCD_PLOT_COLUMN, LCD_PLOT_COLUMN + LCD_PLOT_FIELD_WIDTH - 3, row);
    LCD::setCursor(LCD_PLOT_COLUMN + LCD_PLOT_FIELD_WIDTH - 2, row);
    LCD::printF("--");
  }
}

void printPlotTemperature(int temperature, uint8_t row, bool isReady) {
  printPlotNumber(temperature, row, isReady);
  LCD::write(LCD_DEGREE_CHAR);
}

void printPlotHumidity(uint8_t humidity, bool isReady) {
  printPlotNumber(humidity, 1, isReady);
  LCD::printF("%");
}

#if (CO2_SENSOR == 1)
void printCo2(int co2, uint8_t warmupPosition) {
  if (co2 < 0) {
    static const uint8_t columns[CO2_WARMUP_DIGITS] = {0, 1, 2, 3};
    ValueScreens::printDashes(columns, CO2_WARMUP_DIGITS, true, warmupPosition);
  } else {
    LCD::printInt(co2);
    LCD::printF("ppm");
  }
}

// Компактное поле CO2 одинаково для больших и малых часов.
void printPlotCo2(int co2, uint8_t warmupPosition) {
  LCD::setCursor(LCD_PLOT_COLUMN, 2);
  if (co2 < 0) {
    LCD::printF(" ");
    printCo2(co2, warmupPosition);
  } else {
    DisplayTextUtils::printPaddedNumber(co2, LCD_PLOT_FIELD_WIDTH);
    LCD::printF("p");
  }
}
#endif

void printPlotPressure(int pressure, uint8_t row, bool isReady) {
  printPlotNumber(pressure, row, isReady);
  LCD::printF("m");
}

void printRain(uint8_t rain, bool isReady) {
  LCD::printF("OCA");
  LCD::write(RUS::D);
  LCD::printF("K");
  LCD::write(RUS::I);
  LCD::printF(": ");
  if (isReady) {
    LCD::printInt(rain);
  } else {
    LCD::printF("--");
  }
  LCD::printF("%");
}

void drawSmallTime(int temperature, uint8_t humidity, int pressure, int co2, uint8_t rain, uint8_t warmupPosition,
                   bool isReady, bool isForceRedraw, const RTC::CalendarDate& date, bool isDateChanged) {
  const bool isReadyChanged = isReady != s_previousState.isReady;
  if (isForceRedraw || isReadyChanged || temperature != roundToWholeDegrees(s_previousState.temperature)) {
    printPlotTemperature(temperature, 0, isReady);
  }
  if (isForceRedraw || isReadyChanged || humidity != s_previousState.humidity) {
    printPlotHumidity(humidity, isReady);
  }
  // CO2 использует то же правое поле, что и при крупных часах.
#if (CO2_SENSOR == 1)
  const bool isWarmupFrameChanged = co2 < 0 && warmupPosition != s_previousState.warmupPosition;
  if (isForceRedraw || co2 != s_previousState.co2 || isWarmupFrameChanged) {
    printPlotCo2(co2, warmupPosition);
  }
#else
  (void)co2;
  (void)warmupPosition;
#endif

  if (isForceRedraw || isDateChanged) {
    drawDate(date);
  }

  if (isForceRedraw || isReadyChanged || pressure != s_previousState.pressure || rain != s_previousState.rain) {
    DisplayTextUtils::clearRowRange(0, LCD_PLOT_COLUMN - 1, 3);
    LCD::setCursor(0, 3);
    printRain(rain, isReady);
    printPlotPressure(pressure, 3, isReady);
  }
}

// На остальных экранах малые часы и точки секунд занимают правую часть строки 4.
void drawSmallSensor(int16_t deciTemperature, uint8_t humidity, int pressure, int co2, uint8_t rain,
                     uint8_t warmupPosition, UI::MainDisplayMode mode, bool isReady) {
  const int temperature = roundToWholeDegrees(deciTemperature);
  DisplayTextUtils::clearRowRange(0, LCD_COLS - 1, 0);
  DisplayTextUtils::clearRowRange(0, LCD_COLS - 1, 1);
  DisplayTextUtils::clearRowRange(0, LCD_PLOT_COLUMN - 1, 2);
  DisplayTextUtils::clearRowRange(0, LCD_PLOT_COLUMN - 1, 3);
  uint8_t column = 0;
  if (mode == UI::MainDisplayMode::Temperature) {
    ValueScreens::drawTemperature(deciTemperature, false);
  } else {
    LCD::setCursor(column, 2);
    if (isReady) {
      LCD::printInt(temperature);
    } else {
      LCD::printF("--");
    }
    LCD::write(LCD_DEGREE_CHAR);
  }
  column = static_cast<uint8_t>(DisplayTextUtils::getNumberWidth(temperature) + 1 + LCD_VALUE_GAP_COLUMNS);
  if (mode == UI::MainDisplayMode::Humidity) {
    ValueScreens::drawHumidity(humidity, false);
  } else {
    LCD::setCursor(column, 2);
    if (isReady) {
      LCD::printInt(humidity);
    } else {
      LCD::printF("--");
    }
    LCD::printF("%");
  }
  column = static_cast<uint8_t>(column + DisplayTextUtils::getNumberWidth(humidity) + 1 + LCD_VALUE_GAP_COLUMNS);
#if (CO2_SENSOR == 1)
  if (mode == UI::MainDisplayMode::CO2) {
    const bool isWarmup = co2 < 0;
    ValueScreens::drawCo2(co2, isWarmup, warmupPosition, false);
  } else {
    LCD::setCursor(column, 2);
    printCo2(co2, warmupPosition);
  }
#else
  (void)co2;
  (void)warmupPosition;
#endif
  if (mode == UI::MainDisplayMode::Pressure) {
    ValueScreens::drawPressure(pressure, false);
  } else {
    LCD::setCursor(0, 3);
    if (isReady) {
      LCD::printInt(pressure);
    } else {
      LCD::printF("--");
    }
    LCD::printF("mm");
  }
  const uint8_t rainWidth = static_cast<uint8_t>((isReady ? DisplayTextUtils::getNumberWidth(rain) : 2) + 9);
  LCD::setCursor(static_cast<uint8_t>(LCD_PLOT_COLUMN - rainWidth), 3);
  printRain(rain, isReady);
}

void drawBig(int16_t deciTemperature, uint8_t humidity, int pressure, int co2, uint8_t warmupPosition,
             UI::MainDisplayMode mode, bool isReady) {
  const int temperature = roundToWholeDegrees(deciTemperature);
  if (mode == UI::MainDisplayMode::Temperature) {
    ValueScreens::drawTemperature(deciTemperature, true);
  } else {
    const uint8_t row = mode == UI::MainDisplayMode::CO2 ? 2 : 0;
    printPlotTemperature(temperature, row, isReady);
  }
  if (mode == UI::MainDisplayMode::Humidity) {
    ValueScreens::drawHumidity(humidity, true);
  } else {
    printPlotHumidity(humidity, isReady);
  }
#if (CO2_SENSOR == 1)
  if (mode == UI::MainDisplayMode::CO2) {
    const bool isWarmup = co2 < 0;
    ValueScreens::drawCo2(co2, isWarmup, warmupPosition, true);
  } else {
    printPlotCo2(co2, warmupPosition);
  }
#else
  (void)co2;
  (void)warmupPosition;
#endif
  if (mode == UI::MainDisplayMode::Pressure) {
    ValueScreens::drawPressure(pressure, true);
  } else if (mode != UI::MainDisplayMode::CO2) {
    uint8_t row = 3;
    if (mode == UI::MainDisplayMode::Humidity) {
      row = 1;
    } else if (mode == UI::MainDisplayMode::Temperature) {
      row = 0;
    }
    printPlotPressure(pressure, row, isReady);
  }
}
}  // namespace

void resetState() {
  s_previousState = DisplayState();
}

void draw(int16_t temperature, uint8_t humidity, int pressure, int co2, uint8_t rain, UI::MainDisplayMode mode,
          bool isBigDigits, bool isForceRedraw) {
  const bool isReady = BME280::isReady();
  const bool isCo2Warmup = co2 < 0;
  const uint8_t warmupPosition = ValueScreens::co2WarmupPosition();
  RTC::CalendarDate date = {};
  bool isDateChanged = false;
  if (!isBigDigits && mode == UI::MainDisplayMode::Time) {
    if (RTC::isReady()) {
      date = RTC::getDate();
    }
    isDateChanged = date.day != s_previousState.date.day || date.month != s_previousState.date.month ||
                    date.year != s_previousState.date.year;
  }
#if (CO2_SENSOR == 1)
  // В компактных экранах меняем только четыре символа прогрева, без очистки остальных полей.
  const bool isWarmupOnly = !isForceRedraw && isCo2Warmup && s_previousState.co2 < 0 &&
                            temperature == s_previousState.temperature && humidity == s_previousState.humidity &&
                            pressure == s_previousState.pressure && rain == s_previousState.rain &&
                            isReady == s_previousState.isReady;
  if (!isBigDigits && mode != UI::MainDisplayMode::Time && isWarmupOnly) {
    if (warmupPosition != s_previousState.warmupPosition) {
      if (mode == UI::MainDisplayMode::CO2) {
        LCD::setCursor(LCD_COLS - CO2_WARMUP_DIGITS, 0);
      } else {
        const int roundedTemperature = roundToWholeDegrees(temperature);
        const uint8_t column =
            static_cast<uint8_t>(DisplayTextUtils::getNumberWidth(roundedTemperature) + 1 + LCD_VALUE_GAP_COLUMNS +
                                 DisplayTextUtils::getNumberWidth(humidity) + 1 + LCD_VALUE_GAP_COLUMNS);
        LCD::setCursor(column, 2);
      }
      printCo2(co2, warmupPosition);
      s_previousState.co2 = static_cast<int16_t>(co2);
      s_previousState.warmupPosition = warmupPosition;
    }
    return;
  }
#endif
  const bool isChanged = isForceRedraw || isDateChanged || temperature != s_previousState.temperature ||
                         humidity != s_previousState.humidity || pressure != s_previousState.pressure ||
                         co2 != s_previousState.co2 || (!isBigDigits && rain != s_previousState.rain) ||
                         isReady != s_previousState.isReady ||
                         (isCo2Warmup && warmupPosition != s_previousState.warmupPosition);
  if (!isChanged) {
    return;
  }
  if (isForceRedraw) {
    // При смене разметки освобождаем ячейки предыдущего экрана до вывода часов.
    LCD::clear();
  }
  const int roundedTemperature = roundToWholeDegrees(temperature);
  if (isBigDigits) {
    drawBig(temperature, humidity, pressure, co2, warmupPosition, mode, isReady);
  } else if (mode == UI::MainDisplayMode::Time) {
    drawSmallTime(roundedTemperature, humidity, pressure, co2, rain, warmupPosition, isReady, isForceRedraw, date,
                  isDateChanged);
  } else {
    drawSmallSensor(temperature, humidity, pressure, co2, rain, warmupPosition, mode, isReady);
  }
  s_previousState.temperature = temperature;
  s_previousState.humidity = humidity;
  s_previousState.pressure = static_cast<int16_t>(pressure);
  s_previousState.co2 = static_cast<int16_t>(co2);
  s_previousState.rain = rain;
  s_previousState.warmupPosition = warmupPosition;
  s_previousState.isReady = isReady;
  s_previousState.date = date;
}

}  // namespace SideValues
