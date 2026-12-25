#include "display/display_digits/display_digits.h"

#include <Arduino.h>
#include <avr/pgmspace.h>

#include "drivers/lcd/lcd.h"

namespace DisplayDigits {

static const uint8_t s_row3[8] PROGMEM = {0b00000, 0b00000, 0b00000, 0b00000, 0b00000, 0b11111, 0b11111, 0b11111};
static const uint8_t s_row5[8] PROGMEM = {0b00000, 0b00000, 0b00000, 0b11111, 0b11111, 0b11111, 0b11111, 0b11111};
static const uint8_t s_row2[8] PROGMEM = {0b00000, 0b00000, 0b00000, 0b00000, 0b00000, 0b00000, 0b11111, 0b11111};
static const uint8_t s_ub[8] PROGMEM = {0b11111, 0b11111, 0b11111, 0b00000, 0b00000, 0b00000, 0b00000, 0b00000};
static const uint8_t s_umb[8] PROGMEM = {0b11111, 0b11111, 0b11111, 0b00000, 0b00000, 0b00000, 0b11111, 0b11111};
static const uint8_t s_lmb[8] PROGMEM = {0b11111, 0b00000, 0b00000, 0b00000, 0b00000, 0b11111, 0b11111, 0b11111};
static const uint8_t s_lm2[8] PROGMEM = {0b11111, 0b00000, 0b00000, 0b00000, 0b00000, 0b00000, 0b00000, 0b00000};
static const uint8_t s_ut[8] PROGMEM = {0b11111, 0b11111, 0b11111, 0b11111, 0b11111, 0b00000, 0b00000, 0b00000};
static const uint8_t s_ku[8] PROGMEM = {0b00000, 0b00000, 0b00000, 0b00001, 0b00010, 0b00100, 0b01000, 0b10000};
static const uint8_t s_kd[8] PROGMEM = {0b00001, 0b00010, 0b00100, 0b01000, 0b10000, 0b00000, 0b00000, 0b00000};

static void digSeg(int x, int y, const uint8_t* segments) {
  LCD::setCursor(static_cast<uint8_t>(x), static_cast<uint8_t>(y));
  for (uint8_t i = 0; i < 3; ++i) {
    LCD::write(pgm_read_byte(&segments[i]));
  }
  if (x <= 11) {
    LCD::printF(" ");
  }
  LCD::setCursor(static_cast<uint8_t>(x), static_cast<uint8_t>(y + 1));
  for (uint8_t i = 3; i < 6; ++i) {
    LCD::write(pgm_read_byte(&segments[i]));
  }
  if (x <= 11) {
    LCD::printF(" ");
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
  static const uint8_t small[11][6] PROGMEM = {
      {255, 1, 255, 255, 2, 255}, {32, 255, 32, 32, 255, 32}, {3, 3, 255, 255, 4, 4},   {3, 3, 255, 4, 4, 255},
      {255, 0, 255, 5, 5, 255},   {255, 3, 3, 4, 4, 255},     {255, 3, 3, 255, 4, 255}, {1, 1, 255, 32, 255, 32},
      {255, 3, 255, 255, 4, 255}, {255, 3, 255, 4, 4, 255},   {32, 32, 32, 32, 32, 32}};
  static const uint8_t big[11][12] PROGMEM = {
      {255, 0, 255, 255, 32, 255, 255, 32, 255, 255, 3, 255}, {32, 255, 32, 32, 255, 32, 32, 255, 32, 32, 255, 32},
      {0, 0, 255, 1, 1, 255, 255, 2, 2, 255, 3, 3},           {0, 0, 255, 1, 1, 255, 2, 2, 255, 3, 3, 255},
      {255, 32, 255, 255, 1, 255, 2, 2, 255, 32, 32, 255},    {255, 0, 0, 255, 1, 1, 2, 2, 255, 3, 3, 255},
      {255, 0, 0, 255, 1, 1, 255, 2, 255, 255, 3, 255},       {0, 0, 255, 32, 32, 255, 32, 255, 32, 32, 255, 32},
      {255, 0, 255, 255, 1, 255, 255, 2, 255, 255, 3, 255},   {255, 0, 255, 255, 1, 255, 2, 2, 255, 3, 3, 255},
      {32, 32, 32, 32, 32, 32, 32, 32, 32, 32, 32, 32}};
  static_assert(sizeof(small) == 11 * 6, "small digit table dimensions changed");
  static_assert(sizeof(big) == 11 * 12, "big digit table dimensions changed");

  if (digit < 0 || digit > 10) {
    return;
  }

  if (isBig) {
    digSeg(x, y, &big[digit][0]);
    digSeg(x, y + 2, &big[digit][6]);
  } else {
    digSeg(x, y, &small[digit][0]);
  }
}

}  // namespace DisplayDigits
