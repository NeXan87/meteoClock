#include "drivers/lcd/lcd.h"

#include <LiquidCrystal_I2C.h>

#undef printF

namespace LCD {

static LiquidCrystal_I2C lcd(DISPLAY_ADDR, LCD_COLS, LCD_ROWS);

void init() {
  lcd.init();
  lcd.backlight();
  lcd.clear();
  pinMode(BACKLIGHT, OUTPUT);
  setBacklightBrightness(BRIGHT_PWM_MAX);
  if (DEBUG) {
    Serial.println("Display::init called");
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print(F("Display init"));
  }
}

void setBacklightBrightness(uint8_t brightness) {
  analogWrite(BACKLIGHT, brightness);
}

void clear() {
  lcd.clear();
}

void setCursor(uint8_t col, uint8_t row) {
  if (col < LCD_COLS && row < LCD_ROWS) {
    lcd.setCursor(col, row);
  }
}

void print(const char* str) {
  lcd.print(str);
}

void printF(const __FlashStringHelper* str) {
  lcd.print(str);
}

void printInt(long value) {
  lcd.print(value);
}

void write(uint8_t c) {
  lcd.write(c);
}

void createChar(uint8_t location, const uint8_t* charmap) {
  lcd.createChar(location, reinterpret_cast<const char*>(charmap));
}

}  // namespace LCD
