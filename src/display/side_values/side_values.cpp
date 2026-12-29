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
void printPlotCo2(int co2, uint8_t warmupPosition, uint8_t row = 2) {
  LCD::setCursor(LCD_PLOT_COLUMN, row);
  if (co2 < 0) {
    LCD::printF(" ");
    printCo2(co2, warmupPosition);
  } else {
    DisplayTextUtils::printPaddedNumber(co2, LCD_PLOT_FIELD_WIDTH);
    LCD::printF("p");
  }
}
#endif

void printBigPlotCo2(int co2, uint8_t warmupPosition) {
  printPlotCo2(co2, warmupPosition);
  if (co2 >= 0) {
    LCD::setCursor(LCD_PLOT_COLUMN + LCD_PLOT_FIELD_WIDTH, 3);
    LCD::printF("p");
  }
}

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

// Убираем хвост старого процента, не затрагивая правое поле давления/CO2.
void clearRainTail(uint8_t rain, bool isReady) {
  const uint8_t valueWidth = isReady ? DisplayTextUtils::getNumberWidth(rain) : 2;
  DisplayTextUtils::clearRowRange(9 + valueWidth, 11, 3);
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

// Две верхние строки: выбранный показатель слева, часы справа в строке 0.
void drawSmallSensor(int16_t deciTemperature, uint8_t humidity, int pressure, int co2, uint8_t rain,
                     uint8_t warmupPosition, UI::MainDisplayMode mode, bool isReady, const RTC::CalendarDate& date) {
  const int temperature = roundToWholeDegrees(deciTemperature);
  // Выбранный показатель занимает верхние две строки слева; остальные — правую колонку.
  if (mode == UI::MainDisplayMode::Temperature) {
    ValueScreens::drawTemperature(deciTemperature, false);
  } else {
    printPlotTemperature(temperature, 1, isReady);
  }
  if (mode == UI::MainDisplayMode::Humidity) {
    ValueScreens::drawHumidity(humidity, false);
  } else {
    const uint8_t row = mode == UI::MainDisplayMode::Temperature ? 1 : 2;
    if (mode == UI::MainDisplayMode::Temperature) {
      printPlotHumidity(humidity, isReady);
    } else {
      printPlotNumber(humidity, row, isReady);
      LCD::printF("%");
    }
  }
#if (CO2_SENSOR == 1)
  if (mode == UI::MainDisplayMode::CO2) {
    if (co2 >= 0) {
      ValueScreens::drawCo2(co2, false, warmupPosition, false);
    } else {
      LCD::setCursor(0, 0);
      printCo2(co2, warmupPosition);
    }
  } else {
    const uint8_t row = mode == UI::MainDisplayMode::Pressure ? 3 : 2;
    printPlotCo2(co2, warmupPosition, row);
  }
#else
  (void)co2;
  (void)warmupPosition;
#endif
  if (mode == UI::MainDisplayMode::Pressure) {
    ValueScreens::drawPressure(pressure, false);
  } else {
    printPlotPressure(pressure, 3, isReady);
  }
  drawDate(date);
  LCD::setCursor(0, 3);
  printRain(rain, isReady);
  clearRainTail(rain, isReady);
}

void drawBig(int16_t deciTemperature, uint8_t humidity, int pressure, int co2, uint8_t warmupPosition,
             UI::MainDisplayMode mode, bool isReady, bool isForceRedraw) {
  const int temperature = roundToWholeDegrees(deciTemperature);
  const bool isReadyChanged = isReady != s_previousState.isReady;
  if (isForceRedraw || isReadyChanged || deciTemperature != s_previousState.temperature) {
    if (mode == UI::MainDisplayMode::Temperature) {
      ValueScreens::drawTemperature(deciTemperature, true);
    } else {
      const uint8_t row = mode == UI::MainDisplayMode::CO2 ? 2 : 0;
      printPlotTemperature(temperature, row, isReady);
    }
  }
  if (isForceRedraw || isReadyChanged || humidity != s_previousState.humidity) {
    if (mode == UI::MainDisplayMode::Humidity) {
      ValueScreens::drawHumidity(humidity, true);
    } else {
      printPlotHumidity(humidity, isReady);
    }
  }
#if (CO2_SENSOR == 1)
  const bool isWarmup = co2 < 0;
  const bool isWarmupFrameChanged = isWarmup && warmupPosition != s_previousState.warmupPosition;
  if (isForceRedraw || co2 != s_previousState.co2 || isWarmupFrameChanged) {
    if (mode == UI::MainDisplayMode::CO2) {
      ValueScreens::drawCo2(co2, isWarmup, warmupPosition, true);
    } else {
      printBigPlotCo2(co2, warmupPosition);
    }
  }
#else
  (void)co2;
  (void)warmupPosition;
#endif
  if (isForceRedraw || isReadyChanged || pressure != s_previousState.pressure) {
    if (mode == UI::MainDisplayMode::Pressure) {
      ValueScreens::drawPressure(pressure, true);
    } else if (mode != UI::MainDisplayMode::CO2) {
      uint8_t row = 3;
      if (mode == UI::MainDisplayMode::Humidity) {
        row = 1;
      } else if (mode == UI::MainDisplayMode::Temperature) {
        row = 0;
      }
      printPlotNumber(pressure, row, isReady);
      LCD::setCursor(LCD_PLOT_COLUMN + LCD_PLOT_FIELD_WIDTH, 3);
      LCD::printF("m");
    }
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
  if (!isBigDigits) {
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
  if (!isBigDigits && mode != UI::MainDisplayMode::Time && !isDateChanged && isWarmupOnly) {
    if (warmupPosition != s_previousState.warmupPosition) {
      if (mode == UI::MainDisplayMode::CO2) {
        LCD::setCursor(0, 0);
        printCo2(co2, warmupPosition);
      } else {
        const uint8_t row = mode == UI::MainDisplayMode::Pressure ? 3 : 2;
        printPlotCo2(co2, warmupPosition, row);
      }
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
    drawBig(temperature, humidity, pressure, co2, warmupPosition, mode, isReady, isForceRedraw);
  } else if (mode == UI::MainDisplayMode::Time) {
    drawSmallTime(roundedTemperature, humidity, pressure, co2, rain, warmupPosition, isReady, isForceRedraw, date,
                  isDateChanged);
  } else {
    drawSmallSensor(temperature, humidity, pressure, co2, rain, warmupPosition, mode, isReady, date);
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
