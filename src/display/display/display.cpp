#include "display/display/display.h"

#include <avr/pgmspace.h>

#include "config.h"
#include "drivers/lcd/lcd.h"
#include "utils/light_sensor/light_sensor.h"

namespace Display {

static const uint8_t s_rowS[8] PROGMEM = {0b00000, 0b00000, 0b00000, 0b00000, 0b10001, 0b01010, 0b00100, 0b00000};
static const uint8_t s_row7[8] PROGMEM = {0b00000, 0b11111, 0b11111, 0b11111, 0b11111, 0b11111, 0b11111, 0b11111};
static const uint8_t s_row6[8] PROGMEM = {0b00000, 0b00000, 0b11111, 0b11111, 0b11111, 0b11111, 0b11111, 0b11111};
static const uint8_t s_row5[8] PROGMEM = {0b00000, 0b00000, 0b00000, 0b11111, 0b11111, 0b11111, 0b11111, 0b11111};
static const uint8_t s_row4[8] PROGMEM = {0b00000, 0b00000, 0b00000, 0b00000, 0b11111, 0b11111, 0b11111, 0b11111};
static const uint8_t s_row3[8] PROGMEM = {0b00000, 0b00000, 0b00000, 0b00000, 0b00000, 0b11111, 0b11111, 0b11111};
static const uint8_t s_row2[8] PROGMEM = {0b00000, 0b00000, 0b00000, 0b00000, 0b00000, 0b00000, 0b11111, 0b11111};
static const uint8_t s_row1[8] PROGMEM = {0b00000, 0b00000, 0b00000, 0b00000, 0b00000, 0b00000, 0b00000, 0b11111};
static uint8_t s_lcdDayBright = BRIGHT_DAY_DEFAULT;
static uint8_t s_lcdNightBright = LCD_BRIGHT_NIGHT_DEFAULT;

static void applyBrightness() {
  const uint8_t percent = LightSensor::isDark() ? s_lcdNightBright : s_lcdDayBright;
  static uint8_t s_previousPercent = 0;
  static bool s_isBrightnessApplied = false;
  if (!s_isBrightnessApplied || percent != s_previousPercent) {
    const uint8_t brightness =
        static_cast<uint8_t>((static_cast<uint16_t>(percent) * BRIGHT_PWM_MAX) / BRIGHT_PERCENT_MAX);
    LCD::setBacklightBrightness(brightness);
    s_previousPercent = percent;
    s_isBrightnessApplied = true;
  }
}

void tick() {
  applyBrightness();
}

void setBrightness(uint8_t brightness, bool isNight) {
  brightness = constrain(brightness, LCD_BRIGHT_PERCENT_MIN, BRIGHT_PERCENT_MAX);
  brightness = static_cast<uint8_t>((brightness / BRIGHT_PERCENT_STEP) * BRIGHT_PERCENT_STEP);
  if (isNight) {
    s_lcdNightBright = brightness;
  } else {
    s_lcdDayBright = brightness;
  }
}

uint8_t getBrightness(bool isNight) {
  return isNight ? s_lcdNightBright : s_lcdDayBright;
}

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