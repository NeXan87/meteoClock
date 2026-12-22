#include "display/display_digits/display_digits.h"

#include <Arduino.h>

#include "drivers/lcd/lcd.h"

namespace DisplayDigits {

static uint8_t s_row3[8] = {0b00000, 0b00000, 0b00000, 0b00000, 0b00000, 0b11111, 0b11111, 0b11111};
static uint8_t s_row5[8] = {0b00000, 0b00000, 0b00000, 0b11111, 0b11111, 0b11111, 0b11111, 0b11111};
static uint8_t s_row2[8] = {0b00000, 0b00000, 0b00000, 0b00000, 0b00000, 0b00000, 0b11111, 0b11111};
static uint8_t s_ub[8] = {0b11111, 0b11111, 0b11111, 0b00000, 0b00000, 0b00000, 0b00000, 0b00000};
static uint8_t s_umb[8] = {0b11111, 0b11111, 0b11111, 0b00000, 0b00000, 0b00000, 0b11111, 0b11111};
static uint8_t s_lmb[8] = {0b11111, 0b00000, 0b00000, 0b00000, 0b00000, 0b11111, 0b11111, 0b11111};
static uint8_t s_lm2[8] = {0b11111, 0b00000, 0b00000, 0b00000, 0b00000, 0b00000, 0b00000, 0b00000};
static uint8_t s_ut[8] = {0b11111, 0b11111, 0b11111, 0b11111, 0b11111, 0b00000, 0b00000, 0b00000};
static uint8_t s_ku[8] = {0b00000, 0b00000, 0b00000, 0b00001, 0b00010, 0b00100, 0b01000, 0b10000};
static uint8_t s_kd[8] = {0b00001, 0b00010, 0b00100, 0b01000, 0b10000, 0b00000, 0b00000, 0b00000};

static void digSeg(int x, int y, uint8_t a, uint8_t b, uint8_t c, uint8_t d, uint8_t e, uint8_t f) {
  LCD::setCursor(static_cast<uint8_t>(x), static_cast<uint8_t>(y));
  LCD::write(a);
  LCD::write(b);
  LCD::write(c);
  if (x <= 11) {
    LCD::print(" ");
  }
  LCD::setCursor(static_cast<uint8_t>(x), static_cast<uint8_t>(y + 1));
  LCD::write(d);
  LCD::write(e);
  LCD::write(f);
  if (x <= 11) {
    LCD::print(" ");
  }
}

void loadChars(bool isBig) {
  if (isBig) {
    LCD::createChar(0, s_ut);
    LCD::createChar(1, s_row3);
    LCD::createChar(2, s_ub);
    LCD::createChar(3, s_row5);
    LCD::createChar(4, s_ku);
    LCD::createChar(5, s_kd);
  } else {
    LCD::createChar(0, s_row2);
    LCD::createChar(1, s_ub);
    LCD::createChar(2, s_row3);
    LCD::createChar(3, s_umb);
    LCD::createChar(4, s_lmb);
    LCD::createChar(5, s_lm2);
  }
}

void drawDigit(int digit, int x, int y, bool isBig) {
  static const uint8_t small[11][6] = {
      {255, 1, 255, 255, 2, 255}, {32, 255, 32, 32, 255, 32}, {3, 3, 255, 255, 4, 4},   {3, 3, 255, 4, 4, 255},
      {255, 0, 255, 5, 5, 255},   {255, 3, 3, 4, 4, 255},     {255, 3, 3, 255, 4, 255}, {1, 1, 255, 32, 255, 32},
      {255, 3, 255, 255, 4, 255}, {255, 3, 255, 4, 4, 255},   {32, 32, 32, 32, 32, 32}};
  static const uint8_t big[11][12] = {
      {255, 0, 255, 255, 32, 255, 255, 32, 255, 255, 3, 255}, {32, 255, 32, 32, 255, 32, 32, 255, 32, 32, 255, 32},
      {0, 0, 255, 1, 1, 255, 255, 2, 2, 255, 3, 3},           {0, 0, 255, 1, 1, 255, 2, 2, 255, 3, 3, 255},
      {255, 32, 255, 255, 1, 255, 2, 2, 255, 32, 32, 255},    {255, 0, 0, 255, 1, 1, 2, 2, 255, 3, 3, 255},
      {255, 0, 0, 255, 1, 1, 255, 2, 255, 255, 3, 255},       {0, 0, 255, 32, 32, 255, 32, 255, 32, 32, 255, 32},
      {255, 0, 255, 255, 1, 255, 255, 2, 255, 255, 3, 255},   {255, 0, 255, 255, 1, 255, 2, 2, 255, 3, 3, 255},
      {32, 32, 32, 32, 32, 32, 32, 32, 32, 32, 32, 32}};
  if (digit < 0 || digit > 10) {
    return;
  }
  if (isBig) {
    digSeg(x, y, big[digit][0], big[digit][1], big[digit][2], big[digit][3], big[digit][4], big[digit][5]);
    digSeg(x, y + 2, big[digit][6], big[digit][7], big[digit][8], big[digit][9], big[digit][10], big[digit][11]);
  } else {
    digSeg(x, y, small[digit][0], small[digit][1], small[digit][2], small[digit][3], small[digit][4], small[digit][5]);
  }
}

}  // namespace DisplayDigits
