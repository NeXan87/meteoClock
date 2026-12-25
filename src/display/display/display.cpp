#include "./display.h"

#include <avr/pgmspace.h>

#include "drivers/lcd/lcd.h"

namespace Display {

static const uint8_t s_rowS[8] PROGMEM = {0b00000, 0b00000, 0b00000, 0b00000, 0b10001, 0b01010, 0b00100, 0b00000};
static const uint8_t s_row7[8] PROGMEM = {0b00000, 0b11111, 0b11111, 0b11111, 0b11111, 0b11111, 0b11111, 0b11111};
static const uint8_t s_row6[8] PROGMEM = {0b00000, 0b00000, 0b11111, 0b11111, 0b11111, 0b11111, 0b11111, 0b11111};
static const uint8_t s_row5[8] PROGMEM = {0b00000, 0b00000, 0b00000, 0b11111, 0b11111, 0b11111, 0b11111, 0b11111};
static const uint8_t s_row4[8] PROGMEM = {0b00000, 0b00000, 0b00000, 0b00000, 0b11111, 0b11111, 0b11111, 0b11111};
static const uint8_t s_row3[8] PROGMEM = {0b00000, 0b00000, 0b00000, 0b00000, 0b00000, 0b11111, 0b11111, 0b11111};
static const uint8_t s_row2[8] PROGMEM = {0b00000, 0b00000, 0b00000, 0b00000, 0b00000, 0b00000, 0b11111, 0b11111};
static const uint8_t s_row1[8] PROGMEM = {0b00000, 0b00000, 0b00000, 0b00000, 0b00000, 0b00000, 0b00000, 0b11111};
void createCustomChars() {
  LCD::createChar(1, s_rowS);
  LCD::createChar(2, s_row7);
  LCD::createChar(3, s_row6);
  LCD::createChar(4, s_row5);
  LCD::createChar(5, s_row4);
  LCD::createChar(6, s_row3);
  LCD::createChar(7, s_row2);
  LCD::createChar(0, s_row1);
}

void loadPlotChars() {
  LCD::createChar(0, s_rowS);
  LCD::createChar(1, s_row1);
  LCD::createChar(2, s_row2);
  LCD::createChar(3, s_row3);
  LCD::createChar(4, s_row4);
  LCD::createChar(5, s_row5);
  LCD::createChar(6, s_row6);
  LCD::createChar(7, s_row7);
}

void clear() {
  LCD::clear();
}

}  // namespace Display
