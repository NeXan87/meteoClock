#include "./value_screens.h"

#include <Arduino.h>

#include "config.h"
#include "display/digits/digits.h"
#include "display/text_utils/text_utils.h"
#include "drivers/bme280/bme280.h"
#include "drivers/lcd/lcd.h"

namespace ValueScreens {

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

void drawTemperature(int16_t deciTemperature, bool isBigDigits) {
  if (!BME280::isReady()) {
    // Датчик BME280 не отвечает: статичные прочерки в разрядах, без анимации и точки.
    printFailureDashes(TEMPERATURE_DASH_COLUMNS, sizeof(TEMPERATURE_DASH_COLUMNS), isBigDigits);
    return;
  }
  const int temperature = deciTemperature / 10;  // целая часть, усечение к нулю — как раньше с float
  const int tens = temperature / 10;
  DisplayDigits::draw(tens == 0 ? DisplayDigits::DIGIT_EMPTY : tens, 0, 0, isBigDigits);
  DisplayDigits::draw(temperature % 10, 4, 0, isBigDigits);
  DisplayDigits::draw(deciTemperature % 10, 9, 0, isBigDigits);
  LCD::setCursor(7, static_cast<uint8_t>(isBigDigits ? 3 : 1));
  LCD::write(isBigDigits ? LCD_CHAR_DECIMAL_BIG : LCD_CHAR_DOT);
  LCD::setCursor(13, 0);
  LCD::write(LCD_DEGREE_CHAR);
}

void drawHumidity(int humidity, bool isBigDigits) {
  if (!BME280::isReady()) {
    // Датчик BME280 не отвечает: статичные прочерки в разрядах, без анимации и знака %.
    printFailureDashes(VALUE_DASH_COLUMNS, sizeof(VALUE_DASH_COLUMNS), isBigDigits);
    return;
  }
  DisplayDigits::draw(humidity / 100 == 0 ? DisplayDigits::DIGIT_EMPTY : humidity / 100, 0, 0, isBigDigits);
  DisplayDigits::draw((humidity % 100) / 10 == 0 ? 0 : humidity / 10, 4, 0, isBigDigits);
  DisplayDigits::draw(humidity % 10, 8, 0, isBigDigits);
  if (isBigDigits) {
    // Знак % крупным шрифтом: градус, диагонали, снова градус.
    LCD::setCursor(12, 1);
    LCD::write(LCD_DEGREE_CHAR);
    LCD::write(LCD_CHAR_DIAGONAL_UP);
    LCD::setCursor(12, 2);
    LCD::write(LCD_CHAR_DIAGONAL_DOWN);
    LCD::write(LCD_DEGREE_CHAR);
  } else {
    LCD::setCursor(12, 1);
    LCD::printF("%");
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
    const uint8_t warmupColumns[CO2_WARMUP_DIGITS] = {
        static_cast<uint8_t>(LCD_COLS - CO2_WARMUP_DIGITS), static_cast<uint8_t>(LCD_COLS - 3),
        static_cast<uint8_t>(LCD_COLS - 2), static_cast<uint8_t>(LCD_COLS - 1)};
    LCD::setCursor(static_cast<uint8_t>(LCD_COLS - CO2_WARMUP_DIGITS), 0);
    printDashes(warmupColumns, CO2_WARMUP_DIGITS, true, warmupPosition);
  } else {
    DisplayDigits::draw(co2 / 1000 == 0 ? 10 : co2 / 1000, 0, 0, isBigDigits);
    DisplayDigits::draw((co2 % 1000) / 100, 4, 0, isBigDigits);
    DisplayDigits::draw((co2 % 100) / 10, 8, 0, isBigDigits);
    DisplayDigits::draw(co2 % 10, 12, 0, isBigDigits);
    LCD::setCursor(LCD_PLOT_COLUMN, 0);
    LCD::printF("ppm");
  }
}

void drawPressure(int pressure, bool isBigDigits) {
  if (!BME280::isReady()) {
    // Датчик BME280 не отвечает: статичные прочерки в разрядах, без анимации и единиц.
    printFailureDashes(VALUE_DASH_COLUMNS, sizeof(VALUE_DASH_COLUMNS), isBigDigits);
    return;
  }
  DisplayDigits::draw((pressure % 1000) / 100, 0, 0, isBigDigits);
  DisplayDigits::draw((pressure % 100) / 10, 4, 0, isBigDigits);
  DisplayDigits::draw(pressure % 10, 8, 0, isBigDigits);
  LCD::setCursor(11, static_cast<uint8_t>(isBigDigits ? 3 : 1));
  LCD::printF("mm");
}

}  // namespace ValueScreens