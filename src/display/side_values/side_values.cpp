#include "./side_values.h"

#include "config.h"

#include "display/text_utils/text_utils.h"
#include "display/value_screens/value_screens.h"
#include "drivers/lcd/lcd.h"

namespace SideValues {

namespace {
// Зазор между показателями на малых часах в столбцах.
constexpr uint8_t VALUE_GAP_COLUMNS = LCD_VALUE_GAP_COLUMNS;

// Кэш значений и ширин полей показателей на малых часах: задают автоматические
// позиции соседей и стирание следов при изменении ширины или смещении колонок.
// Типы значений сужены до фактических диапазонов: влажность и осадки — проценты (±100),
// давление — мм рт. ст., CO2 — ppm или -1 при прогреве.
// Температура кэшируется в десятых долях градуса: этого достаточно и для целой части,
// и для десятых, которые рисуются в полноэкранном режиме температуры.
struct DisplayState {
  int16_t temperature = -9999;  // температура, °C × 10
  int8_t humidity = -1;
  int16_t pressure = -1;
  int16_t co2 = -1;
  int8_t rain = -1;
  uint8_t temperatureFieldWidth = 0;
  uint8_t humidityFieldWidth = 0;
  uint8_t co2FieldWidth = 0;
  uint8_t co2WarmupPosition = 255;  // последняя отрисованная позиция пробела анимации прогрева CO2
  uint8_t pressureFieldWidth = 0;
  uint8_t rainFieldWidth = 0;
};

DisplayState s_previousState;

// Геометрия текущего и прошлого кадра: ширины полей и позиции показателей на строках 2–3.
// Все значения не превышают LCD_COLS, поэтому достаточно uint8_t.
struct Geometry {
  uint8_t temperatureFieldWidth = 0;
  uint8_t humidityFieldWidth = 0;
  uint8_t co2FieldWidth = 0;
  uint8_t pressureFieldWidth = 0;
  uint8_t rainFieldWidth = 0;
  uint8_t humidityColumn = 0;
  uint8_t co2Column = 0;
  uint8_t rainColumn = 0;
  uint8_t previousTemperatureWidth = 0;
  uint8_t previousHumidityWidth = 0;
  uint8_t previousCo2Width = 0;
  uint8_t previousPressureWidth = 0;
  uint8_t previousRainWidth = 0;
};

// Вычисляет геометрию текущего кадра и снимает геометрию прошлой отрисовки.
Geometry computeGeometry(int roundedTemperature, int humidity, int pressure, int co2, int rain, bool isCo2Warmup) {
  Geometry geometry;
  geometry.previousTemperatureWidth = s_previousState.temperatureFieldWidth;
  geometry.previousHumidityWidth = s_previousState.humidityFieldWidth;
  geometry.previousCo2Width = s_previousState.co2FieldWidth;
  geometry.previousPressureWidth = s_previousState.pressureFieldWidth;
  geometry.previousRainWidth = s_previousState.rainFieldWidth;
  // Ширины полей значений вместе с единицами («°», «%», «ppm», «mm»): от них зависят позиции соседей.
  geometry.temperatureFieldWidth = static_cast<uint8_t>(DisplayTextUtils::getNumberWidth(roundedTemperature) + 1);
  geometry.humidityFieldWidth = static_cast<uint8_t>(DisplayTextUtils::getNumberWidth(humidity) + 1);
  // Во время прогрева единицы («ppm») не выводятся — поле занимает только анимация.
  geometry.co2FieldWidth = static_cast<uint8_t>(
      isCo2Warmup ? CO2_WARMUP_DIGITS : DisplayTextUtils::getNumberWidth(co2) + 3);
  geometry.pressureFieldWidth = static_cast<uint8_t>(DisplayTextUtils::getNumberWidth(pressure) + 2);
  geometry.rainFieldWidth = static_cast<uint8_t>(DisplayTextUtils::getNumberWidth(rain) + 6);
  geometry.humidityColumn = static_cast<uint8_t>(geometry.temperatureFieldWidth + VALUE_GAP_COLUMNS);
  geometry.co2Column =
      static_cast<uint8_t>(geometry.humidityColumn + geometry.humidityFieldWidth + VALUE_GAP_COLUMNS);
  uint8_t rainColumn = static_cast<uint8_t>(geometry.pressureFieldWidth + VALUE_GAP_COLUMNS);
  if (rainColumn + geometry.rainFieldWidth > LCD_PLOT_COLUMN) {
    rainColumn = static_cast<uint8_t>(LCD_PLOT_COLUMN - geometry.rainFieldWidth);
  }
  geometry.rainColumn = rainColumn;
  return geometry;
}

// Рисует температуру: полноэкранный режим или значение у левого края строки 2 / области графика.
void drawTemperatureValue(float temperature, int roundedTemperature, UI::MainDisplayMode mode, bool isBigDigits,
                          const Geometry& geometry) {
  if (mode == UI::MainDisplayMode::Temperature) {
    ValueScreens::drawTemperature(temperature, isBigDigits);
    return;
  }
  const bool isTemperatureTopRow = isBigDigits && mode != UI::MainDisplayMode::CO2;
  LCD::setCursor(static_cast<uint8_t>(isBigDigits ? LCD_PLOT_COLUMN : 0),
                 static_cast<uint8_t>(isTemperatureTopRow ? 0 : 2));
  if (isBigDigits) {
    DisplayTextUtils::printPaddedNumber(roundedTemperature, LCD_PLOT_FIELD_WIDTH);
    LCD::write(LCD_DEGREE_CHAR);
  } else {
    LCD::printInt(roundedTemperature);
    LCD::write(LCD_DEGREE_CHAR);
    DisplayTextUtils::clearRowRange(geometry.temperatureFieldWidth, geometry.previousTemperatureWidth - 1, 2);
  }
}

// Рисует влажность: полноэкранный режим или значение во втором столбце строки 2 / области графика.
void drawHumidityValue(int humidity, UI::MainDisplayMode mode, bool isBigDigits, bool isForceRedraw,
                       const Geometry& geometry) {
  if (mode == UI::MainDisplayMode::Humidity) {
    ValueScreens::drawHumidity(humidity, isBigDigits);
    return;
  }
  if (isBigDigits) {
    LCD::setCursor(LCD_PLOT_COLUMN, 1);
    DisplayTextUtils::printPaddedNumber(humidity, LCD_PLOT_FIELD_WIDTH);
    LCD::printF("%");
    return;
  }
  const int previousHumidityColumn = geometry.previousTemperatureWidth + VALUE_GAP_COLUMNS;
  if (!isForceRedraw && geometry.humidityColumn > previousHumidityColumn) {
    DisplayTextUtils::clearRowRange(previousHumidityColumn, geometry.humidityColumn - 1, 2);
  }
  LCD::setCursor(geometry.humidityColumn, 2);
  LCD::printInt(humidity);
  LCD::printF("%");
  DisplayTextUtils::clearRowRange(geometry.humidityColumn + geometry.humidityFieldWidth,
                                  previousHumidityColumn + geometry.previousHumidityWidth - 1, 2);
}
}  // namespace

void resetState() {
  s_previousState = DisplayState();
}

// Рисует CO2: полноэкранный режим, значение в области графика крупными цифрами
// или значение в третьем столбце строки 2; пока датчик прогревается — анимация.
namespace {
#if (CO2_SENSOR == 1)
void drawCo2Value(int co2, bool isCo2Warmup, uint8_t co2WarmupPosition, UI::MainDisplayMode mode, bool isBigDigits,
                  bool isForceRedraw, const Geometry& geometry) {
  if (mode == UI::MainDisplayMode::CO2) {
    ValueScreens::drawCo2(co2, isCo2Warmup, co2WarmupPosition, isBigDigits);
    return;
  }
  if (isBigDigits) {
    LCD::setCursor(LCD_PLOT_COLUMN, 2);
    if (isCo2Warmup) {
      LCD::printF(" ");  // отступ: анимация смещена на разряд вправо и прижата к правому краю экрана
      ValueScreens::printCo2WarmupAnimation(co2WarmupPosition);
    } else {
      DisplayTextUtils::printPaddedNumber(co2, LCD_PLOT_FIELD_WIDTH);
      LCD::printF("p");
    }
    return;
  }
  const int previousCo2Column =
      geometry.previousTemperatureWidth + VALUE_GAP_COLUMNS + geometry.previousHumidityWidth + VALUE_GAP_COLUMNS;
  if (!isForceRedraw && geometry.co2Column > previousCo2Column) {
    DisplayTextUtils::clearRowRange(previousCo2Column, geometry.co2Column - 1, 2);
  }
  LCD::setCursor(geometry.co2Column, 2);
  if (isCo2Warmup) {
    ValueScreens::printCo2WarmupAnimation(co2WarmupPosition);
  } else {
    LCD::printInt(co2);
    LCD::printF("ppm");
  }
  DisplayTextUtils::clearRowRange(geometry.co2Column + geometry.co2FieldWidth,
                                  previousCo2Column + geometry.previousCo2Width - 1, 2);
}
#endif

// Возвращает строку для давления в зависимости от режима и разметки крупного экрана.
uint8_t getPressureRow(UI::MainDisplayMode mode, bool isBigDigits) {
  if (isBigDigits && mode == UI::MainDisplayMode::Humidity) {
    return 1;
  }
  const bool isTemperatureOrCo2Mode = mode == UI::MainDisplayMode::Temperature || mode == UI::MainDisplayMode::CO2;
  if (isBigDigits && isTemperatureOrCo2Mode) {
    return 0;
  }
  return 3;
}

// Рисует давление: полноэкранный режим или значение в левой части строки 3 / области графика.
void drawPressureValue(int pressure, UI::MainDisplayMode mode, bool isBigDigits, const Geometry& geometry) {
  if (mode == UI::MainDisplayMode::Pressure) {
    ValueScreens::drawPressure(pressure, isBigDigits);
    return;
  }
  if (isBigDigits && mode == UI::MainDisplayMode::CO2) {
    return;  // в режиме CO2 крупными цифрами давление не выводится
  }
  const uint8_t row = getPressureRow(mode, isBigDigits);
  LCD::setCursor(isBigDigits ? LCD_PLOT_COLUMN : 0, row);
  if (isBigDigits) {
    DisplayTextUtils::printPaddedNumber(pressure, LCD_PLOT_FIELD_WIDTH);
    LCD::printF("m");
  } else {
    LCD::printInt(pressure);
    LCD::printF("mm");
    DisplayTextUtils::clearRowRange(geometry.pressureFieldWidth, geometry.previousPressureWidth - 1, 3);
  }
}

// Рисует прогноз осадков в правой части строки 3 (только на малых цифрах).
void drawRainValue(int rain, bool isForceRedraw, const Geometry& geometry) {
  const int previousRainColumn = geometry.previousPressureWidth + VALUE_GAP_COLUMNS;
  if (!isForceRedraw && geometry.rainColumn > previousRainColumn) {
    DisplayTextUtils::clearRowRange(previousRainColumn, geometry.rainColumn - 1, 3);
  }
  LCD::setCursor(geometry.rainColumn, 3);
  LCD::printF("rain ");
  LCD::printInt(rain);
  LCD::printF("%");
  DisplayTextUtils::clearRowRange(geometry.rainColumn + geometry.rainFieldWidth,
                                  previousRainColumn + geometry.previousRainWidth - 1, 3);
}
}  // namespace

void draw(float temperature, int humidity, int pressure, int co2, int rain, UI::MainDisplayMode mode,
          bool isBigDigits, bool isForceRedraw) {
  const int roundedTemperature = static_cast<int>(temperature >= 0.0F ? temperature + 0.5F : temperature - 0.5F);
  const int16_t deciTemperature = static_cast<int16_t>(temperature * 10.0F);
  const bool isCo2Warmup = co2 < 0;
  const uint8_t co2WarmupPosition = ValueScreens::co2WarmupPosition();
  const Geometry geometry = computeGeometry(roundedTemperature, humidity, pressure, co2, rain, isCo2Warmup);
  const bool isTemperatureWidthChanged = geometry.temperatureFieldWidth != geometry.previousTemperatureWidth;
  const bool isHumidityWidthChanged = geometry.humidityFieldWidth != geometry.previousHumidityWidth;
  const bool isPressureWidthChanged = geometry.pressureFieldWidth != geometry.previousPressureWidth;
  const bool isHumidityPositionShifted = !isBigDigits && isTemperatureWidthChanged;
  const bool isCo2PositionShifted = !isBigDigits && (isTemperatureWidthChanged || isHumidityWidthChanged);
  const bool isRainPositionShifted = !isBigDigits && isPressureWidthChanged;
  const bool isHumidityRedrawRequired =
      isForceRedraw || humidity != s_previousState.humidity || isHumidityPositionShifted;
  const bool isCo2WarmupFrameChanged = isCo2Warmup && co2WarmupPosition != s_previousState.co2WarmupPosition;
  const bool isCo2RedrawRequired =
      isForceRedraw || co2 != s_previousState.co2 || isCo2PositionShifted || isCo2WarmupFrameChanged;
  const bool isRainRedrawRequired = isForceRedraw || rain != s_previousState.rain || isRainPositionShifted;

  if (isForceRedraw || deciTemperature != s_previousState.temperature) {
    drawTemperatureValue(temperature, roundedTemperature, mode, isBigDigits, geometry);
    s_previousState.temperature = deciTemperature;
    if (!isBigDigits) {
      s_previousState.temperatureFieldWidth = geometry.temperatureFieldWidth;
    }
  }

  if (isHumidityRedrawRequired) {
    drawHumidityValue(humidity, mode, isBigDigits, isForceRedraw, geometry);
    s_previousState.humidity = static_cast<int8_t>(humidity);
    if (!isBigDigits) {
      s_previousState.humidityFieldWidth = geometry.humidityFieldWidth;
    }
  }

#if (CO2_SENSOR == 1)
  if (isCo2RedrawRequired) {
    drawCo2Value(co2, isCo2Warmup, co2WarmupPosition, mode, isBigDigits, isForceRedraw, geometry);
    s_previousState.co2 = static_cast<int16_t>(co2);
    s_previousState.co2WarmupPosition = co2WarmupPosition;
    if (!isBigDigits) {
      s_previousState.co2FieldWidth = geometry.co2FieldWidth;
    }
  }
#endif

  if (isForceRedraw || pressure != s_previousState.pressure) {
    drawPressureValue(pressure, mode, isBigDigits, geometry);
    s_previousState.pressure = static_cast<int16_t>(pressure);
    if (!isBigDigits) {
      s_previousState.pressureFieldWidth = geometry.pressureFieldWidth;
    }
  }

  if (isRainRedrawRequired) {
    if (!isBigDigits) {
      drawRainValue(rain, isForceRedraw, geometry);
      s_previousState.rainFieldWidth = geometry.rainFieldWidth;
    }
    s_previousState.rain = static_cast<int8_t>(rain);
  }
}

}  // namespace SideValues