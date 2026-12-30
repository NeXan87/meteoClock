#pragma once

#include <stdint.h>

namespace ValueScreens {

/// Сбрасывает кэш отрисовки CO2 для полной перерисовки после очистки дисплея.
void resetState();

/// Возвращает позицию пробела в анимации прогрева CO2 (0..3): пробел «ходит» туда-обратно по разрядам.
/// @return Позиция пробела для текущего момента времени.
uint8_t co2WarmupPosition();

/// Печатает прочерки в разрядах значения: статично в заданных колонках
/// или анимацией «бегущего пробела» по 4 разрядам подряд.
/// @param columns Колонки разрядов (по возрастанию; используются при статичной печати).
/// @param columnCount Число разрядов.
/// @param isAnimated true — анимация «бегущего пробела» (прогрев CO2).
/// @param spacePosition Позиция пробела анимации (используется только при isAnimated).
void printDashes(const uint8_t* columns, uint8_t columnCount, bool isAnimated, uint8_t spacePosition);

/// Печатает значение CO2 или анимацию прогрева с текущей позиции курсора.
/// @param co2 Концентрация CO2, отрицательное значение означает прогрев.
/// @param warmupPosition Позиция пробела в анимации прогрева.
/// @param isUnitSpaced true, если перед ppm нужен пробел.
void printCo2(int co2, uint8_t warmupPosition, bool isUnitSpaced);

/// Рисует температуру крупными или обычными цифрами на весь экран.
/// @param deciTemperature Температура, в десятых долях °C.
/// @param isBigDigits true, если включены крупные цифры.
void drawTemperature(int16_t deciTemperature, bool isBigDigits);

/// Рисует влажность крупными или обычными цифрами на весь экран.
/// @param humidity Влажность.
/// @param isBigDigits true, если включены крупные цифры.
void drawHumidity(int humidity, bool isBigDigits);

/// Рисует CO2 цифрами на весь экран или, пока датчик прогревается,
/// анимацию «бегущего пробела» у правого края разрядов.
/// Единица «p» выводится только при трёх разрядах значения: при четырёх
/// разряды занимают всю ширину экрана.
/// @param co2 Концентрация CO2.
/// @param isWarmup true, пока датчик CO2 прогревается.
/// @param warmupPosition Позиция пробела в анимации прогрева.
/// @param isBigDigits true, если включены крупные цифры.
void drawCo2(int co2, bool isWarmup, uint8_t warmupPosition, bool isBigDigits);

/// Рисует давление крупными или обычными цифрами на весь экран.
/// @param pressure Давление.
/// @param isBigDigits true, если включены крупные цифры.
void drawPressure(int pressure, bool isBigDigits);

}  // namespace ValueScreens