#pragma once

#include <Arduino.h>
#include <stdio.h>

#include "config.h"

namespace LCD {
void init();
/// Устанавливает яркость аппаратной подсветки LCD.
/// @param brightness Значение PWM в диапазоне 0-255.
void setBacklightBrightness(uint8_t brightness);
void clear();
void setCursor(uint8_t col, uint8_t row);
void print(const char* str);
void printF(const __FlashStringHelper* str);
void printInt(long value);
/// Печатает форматированный текст на LCD, как snprintf.
/// @param format Форматная строка, как в snprintf.
/// @param args Переменное число аргументов формата.
template <typename... Args>
void printf(const char* format, const Args&... args) {
  char buffer[LCD_PRINTF_BUFFER];
  int written = snprintf(buffer, sizeof(buffer), format, args...);
  if (written > 0) {
    print(buffer);
  }
}
void write(uint8_t c);
void createChar(uint8_t location, const uint8_t* charmap);
}  // namespace LCD

#define printF(str) printF(F(str))
