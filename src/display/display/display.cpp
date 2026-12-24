#include "display/display/display.h"

#include "config.h"
#include "drivers/lcd/lcd.h"
#include "utils/light_sensor/light_sensor.h"

namespace Display {

static uint8_t s_rowS[8] = {0b00000, 0b00000, 0b00000, 0b00000, 0b10001, 0b01010, 0b00100, 0b00000};
static uint8_t s_row7[8] = {0b00000, 0b11111, 0b11111, 0b11111, 0b11111, 0b11111, 0b11111, 0b11111};
static uint8_t s_row6[8] = {0b00000, 0b00000, 0b11111, 0b11111, 0b11111, 0b11111, 0b11111, 0b11111};
static uint8_t s_row5[8] = {0b00000, 0b00000, 0b00000, 0b11111, 0b11111, 0b11111, 0b11111, 0b11111};
static uint8_t s_row4[8] = {0b00000, 0b00000, 0b00000, 0b00000, 0b11111, 0b11111, 0b11111, 0b11111};
static uint8_t s_row3[8] = {0b00000, 0b00000, 0b00000, 0b00000, 0b00000, 0b11111, 0b11111, 0b11111};
static uint8_t s_row2[8] = {0b00000, 0b00000, 0b00000, 0b00000, 0b00000, 0b00000, 0b11111, 0b11111};
static uint8_t s_row1[8] = {0b00000, 0b00000, 0b00000, 0b00000, 0b00000, 0b00000, 0b00000, 0b11111};
static uint8_t s_lcdBright = LCD_BRIGHT_AUTO;

static void applyBrightness() {
  int brightness = LCD_BRIGHT_MIN;
  if (s_lcdBright == LCD_BRIGHT_AUTO) {
    brightness = LightSensor::isDark() ? LCD_BRIGHT_MIN : LCD_BRIGHT_MAX;
  } else {
    const uint8_t brightnessRange = static_cast<uint8_t>(LCD_BRIGHT_LEVEL_MAX - LCD_BRIGHT_LEVEL_MIN);
    const uint8_t levelOffset = static_cast<uint8_t>(s_lcdBright - LCD_BRIGHT_LEVEL_MIN);
    const int hardwareRange = LCD_BRIGHT_MAX - LCD_BRIGHT_MIN;
    brightness = LCD_BRIGHT_MIN + ((static_cast<int>(levelOffset) * hardwareRange) / brightnessRange);
  }
  static int s_previousBrightness = 0;
  static bool s_isBrightnessApplied = false;
  if (!s_isBrightnessApplied || brightness != s_previousBrightness) {
    LCD::setBacklightBrightness(static_cast<uint8_t>(brightness));
    s_previousBrightness = brightness;
    s_isBrightnessApplied = true;
  }
}

void tick() {
  applyBrightness();
}

void setBrightness(uint8_t brightness) {
  if (brightness < LCD_BRIGHT_LEVEL_MIN) {
    s_lcdBright = LCD_BRIGHT_LEVEL_MIN;
    return;
  }
  if (brightness > LCD_BRIGHT_LEVEL_MAX && brightness != LCD_BRIGHT_AUTO) {
    s_lcdBright = LCD_BRIGHT_AUTO;
    return;
  }
  s_lcdBright = brightness;
}

uint8_t getBrightness() {
  return s_lcdBright;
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