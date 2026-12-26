#pragma once

#include <Arduino.h>
#include <stdio.h>

#include "config.h"

namespace LCD {

/// Инициализация дисплея, подсветки и вывод отладочной заставки. Вызывается один раз из setup().
void init();
/// Устанавливает аппаратную подсветку LCD.
/// @param pwm Значение PWM в диапазоне 0-255.
void setBacklight(uint8_t pwm);
/// Очищает экран и возвращает курсор в позицию (0, 0).
void clear();
/// Устанавливает курсор в заданную позицию (вне границ экрана — игнорируется).
/// @param col Столбец, начиная с 0.
/// @param row Строка, начиная с 0.
void setCursor(uint8_t col, uint8_t row);
/// Печатает строку из RAM, начиная с текущей позиции курсора.
/// @param str C-строка с нулевым терминатором.
void print(const char* str);
/// Печатает строку из flash (F-строку), начиная с текущей позиции курсора.
/// @param str Строка, обёрнутая в F().
void printF(const __FlashStringHelper* str);
/// Печатает целое число в десятичном виде.
/// @param value Число для вывода.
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
/// Печатает одиночный байт-символ (код из таблицы дисплея).
/// @param c Код символа.
void write(uint8_t c);
/// Загружает пользовательский символ 5x8 в CGRAM дисплея.
/// @param location Номер слота 0-7.
/// @param charmap Указатель на таблицу 8 байт в PROGMEM.
void createChar(uint8_t location, const uint8_t* charmap);
}  // namespace LCD

#define printF(str) printF(F(str))
