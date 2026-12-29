#include "./custom_chars.h"

#include <Arduino.h>
#include <avr/pgmspace.h>

#include "config.h"
#include "drivers/lcd/lcd.h"

namespace CustomChars {

// Маркер шкалы графика: точка-«звёздочка» внизу ячейки (пик на конце отрезка шкалы).
static const uint8_t s_graphScaleMarker[8] PROGMEM = {0b00000, 0b00000, 0b00000, 0b00000,
                                                      0b10001, 0b01010, 0b00100, 0b00000};
// Ступени заливки столбика графика: снизу вверх закрашено 1..7 строк из 8.
// Каждая ячейка экрана — 2 половинки столбика, дробная высота столбика собирается из ступеней.
static const uint8_t s_graphFill1[8] PROGMEM = {0b00000, 0b00000, 0b00000, 0b00000, 0b00000, 0b00000, 0b00000, 0b11111};
static const uint8_t s_graphFill2[8] PROGMEM = {0b00000, 0b00000, 0b00000, 0b00000, 0b00000, 0b00000, 0b11111, 0b11111};
static const uint8_t s_graphFill3[8] PROGMEM = {0b00000, 0b00000, 0b00000, 0b00000, 0b00000, 0b11111, 0b11111, 0b11111};
static const uint8_t s_graphFill4[8] PROGMEM = {0b00000, 0b00000, 0b00000, 0b00000, 0b11111, 0b11111, 0b11111, 0b11111};
static const uint8_t s_graphFill5[8] PROGMEM = {0b00000, 0b00000, 0b00000, 0b11111, 0b11111, 0b11111, 0b11111, 0b11111};
static const uint8_t s_graphFill6[8] PROGMEM = {0b00000, 0b00000, 0b11111, 0b11111, 0b11111, 0b11111, 0b11111, 0b11111};
static const uint8_t s_graphFill7[8] PROGMEM = {0b00000, 0b11111, 0b11111, 0b11111, 0b11111, 0b11111, 0b11111, 0b11111};

// Половинки сегментов крупного шрифта цифр (верхняя/нижняя половина цифры по 2 строки экрана).
static const uint8_t s_digitTopBar[8] PROGMEM = {0b11111, 0b11111, 0b11111, 0b11111,
                                                 0b11111, 0b00000, 0b00000, 0b00000};
static const uint8_t s_digitUpperBar[8] PROGMEM = {0b11111, 0b11111, 0b11111, 0b00000,
                                                   0b00000, 0b00000, 0b00000, 0b00000};
static const uint8_t s_digitUpperMiddleBar[8] PROGMEM = {0b11111, 0b11111, 0b11111, 0b00000,
                                                         0b00000, 0b00000, 0b11111, 0b11111};
static const uint8_t s_digitLowerMiddleBottomBar[8] PROGMEM = {0b11111, 0b00000, 0b00000, 0b00000,
                                                               0b00000, 0b11111, 0b11111, 0b11111};
static const uint8_t s_digitLowerBar[8] PROGMEM = {0b11111, 0b00000, 0b00000, 0b00000,
                                                   0b00000, 0b00000, 0b00000, 0b00000};
// Диагональ «/» — из левого нижнего угла в правый верхний (одна точка в строке).
static const uint8_t s_digitDiagonalUp[8] PROGMEM = {0b00000, 0b00000, 0b00000, 0b00001,
                                                     0b00010, 0b00100, 0b01000, 0b10000};
// Диагональ «\» — из левого верхнего угла в правый нижний (одна точка в строке).
static const uint8_t s_digitDiagonalDown[8] PROGMEM = {0b00001, 0b00010, 0b00100, 0b01000,
                                                       0b10000, 0b00000, 0b00000, 0b00000};

void loadPlotChars() {
  LCD::createChar(0, s_graphScaleMarker);
  LCD::createChar(1, s_graphFill1);
  LCD::createChar(2, s_graphFill2);
  LCD::createChar(3, s_graphFill3);
  LCD::createChar(4, s_graphFill4);
  LCD::createChar(5, s_graphFill5);
  LCD::createChar(6, s_graphFill6);
  LCD::createChar(7, s_graphFill7);
}

void loadDigitChars(bool isBig) {
  if (isBig) {
    LCD::createChar(0, s_digitTopBar);
    LCD::createChar(1, s_graphFill3);
    LCD::createChar(2, s_digitUpperBar);
    LCD::createChar(3, s_graphFill5);
    LCD::createChar(4, s_digitDiagonalUp);
    LCD::createChar(5, s_digitDiagonalDown);
  } else {
    LCD::createChar(0, s_graphFill2);
    LCD::createChar(1, s_digitUpperBar);
    LCD::createChar(2, s_graphFill3);
    LCD::createChar(3, s_digitUpperMiddleBar);
    LCD::createChar(4, s_digitLowerMiddleBottomBar);
    LCD::createChar(5, s_digitLowerBar);
    LCD::createChar(LCD_CHAR_SMALL_DIAGONAL_UP, s_digitDiagonalUp);
    LCD::createChar(LCD_CHAR_SMALL_DIAGONAL_DOWN, s_digitDiagonalDown);
  }
}

}  // namespace CustomChars