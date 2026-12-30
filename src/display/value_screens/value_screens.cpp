#include "./value_screens.h"

#include <Arduino.h>

#include "config.h"
#include "display/digits/digits.h"
#include "display/text_utils/text_utils.h"
#include "drivers/bme280/bme280.h"
#include "drivers/lcd/lcd.h"

namespace ValueScreens {

namespace {
// Кэш последней отрисовки CO2 в drawCo2: позволяет не перерисовывать неизменную
// разметку разрядов при каждом обновлении значения.
bool s_isCo2FourDigits = false;
bool s_isCo2LayoutDrawn = false;
// Кэш единицы измерения на полноэкранном экране значения.
uint8_t s_unitColumn = UINT8_MAX;  // UINT8_MAX — единицы нет на экране
uint8_t s_unitChar = 0;
}  // namespace

void resetState() {
  s_isCo2LayoutDrawn = false;
  s_unitColumn = UINT8_MAX;
}

uint8_t co2WarmupPosition() {
  const unsigned long phase = (millis() / MHZ_WARMUP_ANIM_STEP_MS) % CO2_WARMUP_PHASES;
  return static_cast<uint8_t>(phase < CO2_WARMUP_DIGITS ? phase : CO2_WARMUP_PHASES - phase);
}

// Колонки разрядов значений на полноэкранных экранах: используются для прочерков при отказе датчика.
constexpr uint8_t TEMPERATURE_DASH_COLUMNS[] = {0, 4, 9};
constexpr uint8_t VALUE_DASH_COLUMNS[] = {0, LCD_DIGIT_STEP_COLUMNS, 2 * LCD_DIGIT_STEP_COLUMNS};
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

// Рисует неотрицательное число разрядами шрифта от левого края поля (шаг разряда — LCD_DIGIT_STEP_COLUMNS),
// незанятые старшие разряды заполняет пустой цифрой. Разряды значения перерисовываются всегда,
// пустые старшие — только при изменении разметки (чтобы не затирать единицу после младшего разряда).
// @param value Неотрицательное значение.
// @param maxDigits Число разрядов поля.
// @param isLayoutChanged true, если разметка разрядов изменилась (число разрядов, шрифт, полная перерисовка).
// @param isBigDigits true, если включены крупные цифры.
// @return Число разрядов значения.
uint8_t drawValueDigits(int value, uint8_t maxDigits, bool isLayoutChanged, bool isBigDigits) {
  uint8_t digits[LCD_VALUE_MAX_DIGITS];
  digits[0] = static_cast<uint8_t>(value % 10);
  uint8_t digitCount = 1;
  int remaining = value / 10;
  while (remaining > 0 && digitCount < LCD_VALUE_MAX_DIGITS) {
    digits[digitCount] = static_cast<uint8_t>(remaining % 10);
    ++digitCount;
    remaining /= 10;
  }
  for (uint8_t i = 0; i < maxDigits; ++i) {
    const uint8_t column = static_cast<uint8_t>(i * LCD_DIGIT_STEP_COLUMNS);
    if (i < digitCount) {
      DisplayDigits::draw(digits[digitCount - 1 - i], column, 0, isBigDigits);
    } else if (isLayoutChanged) {
      DisplayDigits::draw(DisplayDigits::DIGIT_EMPTY, column, 0, isBigDigits);
    }
  }
  return digitCount;
}

// Рисует символ единицы измерения сразу после младшего разряда значения.
// Единица выводится, пока разрядов значения меньше LCD_VALUE_MAX_DIGITS: при
// LCD_VALUE_MAX_DIGITS разрядах цифры занимают всю ширину экрана, и единица
// наложилась бы на текст правой колонки. Символ пишется на LCD только когда его
// нет на экране или он сместился — иначе он перерисовывался бы при каждом
// обновлении значения.
// @param digitCount Число разрядов значения.
// @param unit Код символа единицы.
// @param isBigDigits true, если включены крупные цифры.
void drawValueUnit(uint8_t digitCount, uint8_t unit, bool isBigDigits) {
  if (digitCount >= LCD_VALUE_MAX_DIGITS) {
    s_unitColumn = UINT8_MAX;
    return;
  }
  const uint8_t column = static_cast<uint8_t>(digitCount * LCD_DIGIT_STEP_COLUMNS);
  const bool isUnitAlreadyDrawn = s_unitColumn == column && s_unitChar == unit;
  if (!isUnitAlreadyDrawn) {
    LCD::setCursor(column, isBigDigits ? 3 : 1);
    LCD::write(unit);
    s_unitColumn = column;
    s_unitChar = unit;
  }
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
  if (!BME280::isReady()) {
    if (!isBigDigits) {
      DisplayTextUtils::clearRowRange(0, 13, 0);
      DisplayTextUtils::clearRowRange(0, 13, 1);
      LCD::setCursor(0, 0);
      LCD::printF("--");
    } else {
      // Датчик BME280 не отвечает: статичные прочерки в разрядах, без анимации и знака %.
      printFailureDashes(VALUE_DASH_COLUMNS, sizeof(VALUE_DASH_COLUMNS), isBigDigits);
    }
    return;
  }
  const uint8_t digitCount = drawValueDigits(humidity, LCD_VALUE_FIELD_DIGITS, true, isBigDigits);
  const uint8_t percentColumn = static_cast<uint8_t>(digitCount * LCD_DIGIT_STEP_COLUMNS);
  // Знак %: градус, диагональ, диагональ, снова градус. Крупным шрифтом занимает строки 1-2,
  // малым — строки 0-1.
  const uint8_t percentTopRow = isBigDigits ? 1 : 0;
  const uint8_t diagonalUp = isBigDigits ? LCD_CHAR_DIAGONAL_UP : LCD_CHAR_SMALL_DIAGONAL_UP;
  const uint8_t diagonalDown = isBigDigits ? LCD_CHAR_DIAGONAL_DOWN : LCD_CHAR_SMALL_DIAGONAL_DOWN;
  LCD::setCursor(percentColumn, percentTopRow);
  LCD::write(LCD_DEGREE_CHAR);
  LCD::write(diagonalUp);
  LCD::setCursor(percentColumn, static_cast<uint8_t>(percentTopRow + 1));
  LCD::write(diagonalDown);
  LCD::write(LCD_DEGREE_CHAR);
  if (!isBigDigits) {
    // Удаляем хвост, если число стало короче (у крупного шрифта правее только край экрана).
    DisplayTextUtils::clearRowRange(percentColumn + 2, 13, 0);
    DisplayTextUtils::clearRowRange(percentColumn + 2, 13, 1);
  }
}

void drawCo2(int co2, bool isWarmup, uint8_t warmupPosition, bool isBigDigits) {
  if (isWarmup) {
    // Полностью очищаем область цифр и единиц, чтобы не осталось символов предыдущего режима.
    for (uint8_t i = 0; i < LCD_VALUE_MAX_DIGITS; ++i) {
      DisplayDigits::draw(DisplayDigits::DIGIT_EMPTY, static_cast<uint8_t>(i * LCD_DIGIT_STEP_COLUMNS), 0, isBigDigits);
    }
    // Анимация «прижата» к правому краю экрана — там, где заканчиваются разряды значения.
    // Очищаем правую область (место «ppm»), затем рисуем анимацию у правого края.
    DisplayTextUtils::clearRowRange(LCD_PLOT_COLUMN, LCD_COLS - 1, 0);
    LCD::setCursor(RIGHT_EDGE_DASH_COLUMNS[0], 0);
    printDashes(RIGHT_EDGE_DASH_COLUMNS, sizeof(RIGHT_EDGE_DASH_COLUMNS), true, warmupPosition);
    s_isCo2LayoutDrawn = false;
    s_unitColumn = UINT8_MAX;
  } else {
    const bool isFourDigits = co2 >= 1000;
    const bool isLayoutChanged = !s_isCo2LayoutDrawn || s_isCo2FourDigits != isFourDigits;
    const uint8_t digitCount = drawValueDigits(co2, LCD_VALUE_MAX_DIGITS, isLayoutChanged, isBigDigits);
    drawValueUnit(digitCount, 'p', isBigDigits);
    s_isCo2FourDigits = digitCount >= LCD_VALUE_MAX_DIGITS;
    s_isCo2LayoutDrawn = true;
  }
}

void drawPressure(int pressure, bool isBigDigits) {
  if (!BME280::isReady()) {
    // Датчик BME280 не отвечает: статичные прочерки без единицы измерения.
    printFailureDashes(VALUE_DASH_COLUMNS, sizeof(VALUE_DASH_COLUMNS), isBigDigits);
    return;
  }
  const uint8_t digitCount = drawValueDigits(pressure, LCD_VALUE_FIELD_DIGITS, true, isBigDigits);
  drawValueUnit(digitCount, 'm', isBigDigits);
}

}  // namespace ValueScreens
