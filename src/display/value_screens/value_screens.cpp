#include "./value_screens.h"

#include <Arduino.h>

#include "config.h"
#include "display/digits/digits.h"
#include "display/text_utils/text_utils.h"
#include "drivers/lcd/lcd.h"

namespace ValueScreens {

uint8_t co2WarmupPosition() {
  const unsigned long phase = (millis() / MHZ_WARMUP_ANIM_STEP_MS) % CO2_WARMUP_PHASES;
  return static_cast<uint8_t>(phase < CO2_WARMUP_DIGITS ? phase : CO2_WARMUP_PHASES - phase);
}

void printCo2WarmupAnimation(uint8_t spacePosition) {
  for (uint8_t i = 0; i < CO2_WARMUP_DIGITS; i++) {
    if (i == spacePosition) {
      LCD::printF(" ");
    } else {
      LCD::printF("-");
    }
  }
}

void drawTemperature(float temperature, bool isBigDigits) {
  int tens = static_cast<int>(temperature / 10.0F);
  DisplayDigits::draw(tens == 0 ? DisplayDigits::DIGIT_EMPTY : tens, 0, 0, isBigDigits);
  DisplayDigits::draw(static_cast<int>(temperature) % 10, 4, 0, isBigDigits);
  DisplayDigits::draw(static_cast<int>(temperature * 10.0F) % 10, 9, 0, isBigDigits);
  LCD::setCursor(7, static_cast<uint8_t>(isBigDigits ? 3 : 1));
  LCD::write(isBigDigits ? LCD_CHAR_DECIMAL_BIG : LCD_CHAR_DOT);
  LCD::setCursor(13, 0);
  LCD::write(LCD_DEGREE_CHAR);
}

void drawHumidity(int humidity, bool isBigDigits) {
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
    LCD::setCursor(static_cast<uint8_t>(LCD_COLS - CO2_WARMUP_DIGITS), 0);
    printCo2WarmupAnimation(warmupPosition);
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
  DisplayDigits::draw((pressure % 1000) / 100, 0, 0, isBigDigits);
  DisplayDigits::draw((pressure % 100) / 10, 4, 0, isBigDigits);
  DisplayDigits::draw(pressure % 10, 8, 0, isBigDigits);
  LCD::setCursor(11, static_cast<uint8_t>(isBigDigits ? 3 : 1));
  LCD::printF("mm");
}

}  // namespace ValueScreens