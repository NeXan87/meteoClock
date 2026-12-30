#include "./value_screens.h"

#include <Arduino.h>

#include "config.h"
#include "display/digits/digits.h"
#include "display/text_utils/text_utils.h"
#include "drivers/bme280/bme280.h"
#include "drivers/lcd/lcd.h"

namespace ValueScreens {
constexpr uint8_t VALUE_MAX_DIGITS = 4;  // максимум разрядов значения на полноэкранном экране

namespace {
// Кэш последней отрисовки CO2 в drawCo2: позволяет не перерисовывать неизменную
// разметку разрядов и не затирать букву «p» при каждом обновлении значения.
bool s_isCo2FourDigits = false;
bool s_isCo2LayoutDrawn = false;
}  // namespace

void resetState() {
  s_isCo2LayoutDrawn = false;
}

uint8_t co2WarmupPosition() {
  const unsigned long phase = (millis() / MHZ_WARMUP_ANIM_STEP_MS) % CO2_WARMUP_PHASES;
  return static_cast<uint8_t>(phase < CO2_WARMUP_DIGITS ? phase : CO2_WARMUP_PHASES - phase);
}

// Колонки разрядов значений на полноэкранных экранах: используются для прочерков при отказе датчика.
constexpr uint8_t TEMPERATURE_DASH_COLUMNS[] = {0, 4, 9};
constexpr uint8_t VALUE_DASH_COLUMNS[] = {0, 4, 8};
// Крупными цифрами прочерки прижаты к правому краю — как анимация прогрева CO2.
constexpr uint8_t RIGHT_EDGE_DASH_COLUMNS[] = {static_cast<uint8_t>(LCD_COLS - 4), static_cast<uint8_t>(LCD_COLS - 3),
                                               static_cast<uint8_t>(LCD_COLS - 2), static_cast<uint8_t>(LCD_COLS - 1)};

// Печатает прочерки при отказе датчика: крупными цифрами — у правого края экрана,
// обычными — в штатных разрядах значения.
void printFailureDashes(const uint8_t* smallColumns, uint8_t columnCount, bool isBigDigits) {
  if (isBigDigits) {
    printDashes(RIGHT_EDGE_DASH_COLUMNS, sizeof(RIGHT_EDGE_DASH_COLUMNS), false, 0);
  } else {
    printDashes(smallColumns, columnCount, false, 0);
  }
}

// Печатает прочерки в разрядах значения: статично в заданных колонках
// или анимацией «бегущего пробела» по 4 разрядам подряд.
void printDashes(const uint8_t* columns, uint8_t columnCount, bool isAnimated, uint8_t spacePosition) {
  if (!isAnimated) {
    for (uint8_t i = 0; i < columnCount; i++) {
      LCD::setCursor(columns[i], 0);
      LCD::printF("-");
    }
    return;
  }
  // Анимация: курсор уже установлен вызывающим кодом в левый разряд группы.
  for (uint8_t i = 0; i < columnCount; i++) {
    const bool isSpaceColumn = isAnimated && i == spacePosition;
    if (isSpaceColumn) {
      LCD::printF(" ");
    } else {
      LCD::printF("-");
    }
  }
}

// Рисует неотрицательное число разрядами шрифта от левого края поля (шаг разряда — 4 колонки),
// незанятые старшие разряды заполняет пустой цифрой. Разряды значения перерисовываются всегда,
// пустые старшие — только при изменении разметки (чтобы не затирать единицу после младшего разряда).
// @param value Неотрицательное значение.
// @param maxDigits Число разрядов поля.
// @param isLayoutChanged true, если разметка разрядов изменилась (число разрядов, шрифт, полная перерисовка).
// @param isBigDigits true, если включены крупные цифры.
// @return Число разрядов значения.
uint8_t drawValueDigits(int value, uint8_t maxDigits, bool isLayoutChanged, bool isBigDigits) {
  uint8_t digits[VALUE_MAX_DIGITS];
  digits[0] = static_cast<uint8_t>(value % 10);
  uint8_t digitCount = 1;
  int remaining = value / 10;
  while (remaining > 0 && digitCount < VALUE_MAX_DIGITS) {
    digits[digitCount] = static_cast<uint8_t>(remaining % 10);
    ++digitCount;
    remaining /= 10;
  }
  for (uint8_t i = 0; i < maxDigits; ++i) {
    const uint8_t column = static_cast<uint8_t>(i * 4);
    if (i < digitCount) {
      DisplayDigits::draw(digits[digitCount - 1 - i], column, 0, isBigDigits);
    } else if (isLayoutChanged) {
      DisplayDigits::draw(DisplayDigits::DIGIT_EMPTY, column, 0, isBigDigits);
    }
  }
  return digitCount;
}

void printCo2(int co2, uint8_t warmupPosition, bool isUnitSpaced) {
  if (co2 < 0) {
    printDashes(nullptr, CO2_WARMUP_DIGITS, true, warmupPosition);
    return;
  }
  LCD::printInt(co2);
  if (isUnitSpaced) {
    LCD::printF(" ");
  }
  LCD::printF("ppm");
}

void drawTemperature(int16_t deciTemperature, bool isBigDigits) {
  if (!BME280::isReady()) {
    // Датчик BME280 не отвечает: статичные прочерки в разрядах, без анимации и точки.
    printFailureDashes(TEMPERATURE_DASH_COLUMNS, sizeof(TEMPERATURE_DASH_COLUMNS), isBigDigits);
    return;
  }
  const int temperature = deciTemperature / 10;  // целая часть, усечение к нулю — как раньше с float
  const int tens = temperature / 10;
  const bool hasTens = temperature >= 10 || temperature <= -10;
  uint8_t unitsColumn = 0;
  uint8_t decimalColumn = 3;
  uint8_t tenthsColumn = 5;
  uint8_t degreeColumn = 9;
  if (hasTens) {
    unitsColumn = 4;
    decimalColumn = 7;
    tenthsColumn = 9;
    degreeColumn = 13;
  }
  DisplayDigits::draw(hasTens ? tens : DisplayDigits::DIGIT_EMPTY, 0, 0, isBigDigits);
  DisplayDigits::draw(temperature % 10, unitsColumn, 0, isBigDigits);
  DisplayDigits::draw(deciTemperature % 10, tenthsColumn, 0, isBigDigits);
  uint8_t decimalRow = 1;
  if (isBigDigits) {
    decimalRow = 3;
  }
  LCD::setCursor(decimalColumn, decimalRow);
  LCD::write(isBigDigits ? LCD_CHAR_DECIMAL_BIG : LCD_CHAR_DOT);
  uint8_t degreeColumnToDraw = degreeColumn;
  if (isBigDigits) {
    degreeColumnToDraw = 13;
  }
  LCD::setCursor(degreeColumnToDraw, 0);
  LCD::write(LCD_DEGREE_CHAR);
  if (!isBigDigits) {
    DisplayTextUtils::clearRowRange(degreeColumn + 1, 13, 0);
  }
}

void drawHumidity(int humidity, bool isBigDigits) {
  if (!isBigDigits) {
    if (!BME280::isReady()) {
      DisplayTextUtils::clearRowRange(0, 13, 0);
      DisplayTextUtils::clearRowRange(0, 13, 1);
      LCD::setCursor(0, 0);
      LCD::printF("--");
      return;
    }
    uint8_t column = 0;
    if (humidity >= 100) {
      DisplayDigits::draw(humidity / 100, column, 0, false);
      column += 4;
    }
    if (humidity >= 10) {
      DisplayDigits::draw((humidity / 10) % 10, column, 0, false);
      column += 4;
    }
    DisplayDigits::draw(humidity % 10, column, 0, false);
    column += 4;
    LCD::setCursor(column, 0);
    LCD::write(LCD_DEGREE_CHAR);
    LCD::write(LCD_CHAR_SMALL_DIAGONAL_UP);
    LCD::setCursor(column, 1);
    LCD::write(LCD_CHAR_SMALL_DIAGONAL_DOWN);
    LCD::write(LCD_DEGREE_CHAR);
    // Удаляем хвост, если число стало короче.
    DisplayTextUtils::clearRowRange(column + 2, 13, 0);
    DisplayTextUtils::clearRowRange(column + 2, 13, 1);
    return;
  }
  if (!BME280::isReady()) {
    // Датчик BME280 не отвечает: статичные прочерки в разрядах, без анимации и знака %.
    printFailureDashes(VALUE_DASH_COLUMNS, sizeof(VALUE_DASH_COLUMNS), isBigDigits);
    return;
  }
  if (isBigDigits) {
    const uint8_t digitCount = drawValueDigits(humidity, 3, true, isBigDigits);
    const uint8_t percentColumn = static_cast<uint8_t>(digitCount * 4);
    // Знак % крупным шрифтом: градус, диагонали, снова градус.
    LCD::setCursor(percentColumn, 1);
    LCD::write(LCD_DEGREE_CHAR);
    LCD::write(LCD_CHAR_DIAGONAL_UP);
    LCD::setCursor(percentColumn, 2);
    LCD::write(LCD_CHAR_DIAGONAL_DOWN);
    LCD::write(LCD_DEGREE_CHAR);
  } else {
    DisplayDigits::draw(humidity / 100 == 0 ? DisplayDigits::DIGIT_EMPTY : humidity / 100, 0, 0, false);
    DisplayDigits::draw((humidity % 100) / 10 == 0 ? 0 : humidity / 10, 4, 0, false);
    DisplayDigits::draw(humidity % 10, 8, 0, false);
    // Тот же знак %, сжатый до двух строк малых цифр.
    uint8_t percentColumn = 4;
    if (humidity >= 10) {
      percentColumn = 8;
    }
    if (humidity >= 100) {
      percentColumn = 12;
    }
    LCD::setCursor(percentColumn, 0);
    LCD::write(LCD_DEGREE_CHAR);
    LCD::write(LCD_CHAR_SMALL_DIAGONAL_UP);
    LCD::setCursor(percentColumn, 1);
    LCD::write(LCD_CHAR_SMALL_DIAGONAL_DOWN);
    LCD::write(LCD_DEGREE_CHAR);
    DisplayTextUtils::clearRowRange(percentColumn + 2, 13, 0);
    DisplayTextUtils::clearRowRange(percentColumn + 2, 13, 1);
  }
}

void drawCo2(int co2, bool isWarmup, uint8_t warmupPosition, bool isBigDigits) {
  if (isWarmup) {
    // Полностью очищаем область цифр и единиц, чтобы не осталось символов предыдущего режима.
    DisplayDigits::draw(DisplayDigits::DIGIT_EMPTY, 0, 0, isBigDigits);
    DisplayDigits::draw(DisplayDigits::DIGIT_EMPTY, 4, 0, isBigDigits);
    DisplayDigits::draw(DisplayDigits::DIGIT_EMPTY, 8, 0, isBigDigits);
    DisplayDigits::draw(DisplayDigits::DIGIT_EMPTY, 12, 0, isBigDigits);
    // Анимация «прижата» к правому краю экрана — там, где заканчиваются разряды значения.
    // Очищаем правую область (место «ppm»), затем рисуем анимацию у правого края.
    DisplayTextUtils::clearRowRange(LCD_PLOT_COLUMN, LCD_COLS - 1, 0);
    LCD::setCursor(RIGHT_EDGE_DASH_COLUMNS[0], 0);
    printDashes(RIGHT_EDGE_DASH_COLUMNS, sizeof(RIGHT_EDGE_DASH_COLUMNS), true, warmupPosition);
    s_isCo2LayoutDrawn = false;
  } else {
    const bool isFourDigits = co2 >= 1000;
    const bool isLayoutChanged = !s_isCo2LayoutDrawn || s_isCo2FourDigits != isFourDigits;
    const uint8_t digitCount = drawValueDigits(co2, 4, isLayoutChanged, isBigDigits);
    // Единица «p» умещается только при трёх разрядах: при четырёх цифры занимают
    // весь экран, и «p» накладывается на текст правой колонки.
    // Пишем «p» только если её нет на экране — иначе она перерисовывается при каждом обновлении.
    if (digitCount < 4) {
      LCD::setCursor(static_cast<uint8_t>(digitCount * 4), isBigDigits ? 3 : 1);
      LCD::printF("p");
    }
    s_isCo2FourDigits = digitCount >= 4;
    s_isCo2LayoutDrawn = true;
  }
}

void drawPressure(int pressure, bool isBigDigits) {
  if (!BME280::isReady()) {
    // Датчик BME280 не отвечает: статичные прочерки без единицы измерения.
    printFailureDashes(VALUE_DASH_COLUMNS, sizeof(VALUE_DASH_COLUMNS), isBigDigits);
    return;
  }
  const uint8_t digitCount = drawValueDigits(pressure, 3, true, isBigDigits);
  LCD::setCursor(static_cast<uint8_t>(digitCount * 4), isBigDigits ? 3 : 1);
  LCD::printF("m");
}

}  // namespace ValueScreens
