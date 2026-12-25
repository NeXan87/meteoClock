#include "./digits.h"

#include <Arduino.h>
#include <avr/pgmspace.h>

#include "drivers/lcd/lcd.h"

namespace DisplayDigits {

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

void draw(int digit, int x, int y, bool isBig) {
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
