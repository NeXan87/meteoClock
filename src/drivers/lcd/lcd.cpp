#include "./lcd.h"

#include <LiquidCrystal_I2C.h>

#include "config.h"

// lcd.h определяет макрос printF(str); снимаем его, чтобы объявить функцию LCD::printF
#undef printF

namespace LCD {

static LiquidCrystal_I2C lcd(DISPLAY_ADDR, LCD_COLS, LCD_ROWS);

void init() {
  lcd.init();
  lcd.backlight();
  lcd.clear();
  pinMode(BACKLIGHT, OUTPUT);
  setBacklight(BRIGHT_PWM_MAX);
#if DEBUG
  Serial.println(F("Display::init called"));
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(F("Display init"));
#endif
}

void setBacklight(uint8_t pwm) {
  analogWrite(BACKLIGHT, pwm);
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
