#pragma once

#include <stdint.h>

namespace ValueScreens {

/// Возвращает позицию пробела в анимации прогрева CO2 (0..3): пробел «ходит» туда-обратно по разрядам.
/// @return Позиция пробела для текущего момента времени.
uint8_t co2WarmupPosition();

/// Печатает анимацию прогрева CO2: дефисы во всех разрядах, кроме позиции пробела.
/// @param spacePosition Позиция пробела в разрядах анимации.
void printCo2WarmupAnimation(uint8_t spacePosition);

/// Рисует температуру крупными или обычными цифрами на весь экран.
/// @param temperature Температура.
/// @param isBigDigits true, если включены крупные цифры.
void drawTemperature(float temperature, bool isBigDigits);

/// Рисует влажность крупными или обычными цифрами на весь экран.
/// @param humidity Влажность.
/// @param isBigDigits true, если включены крупные цифры.
void drawHumidity(int humidity, bool isBigDigits);

/// Рисует CO2 цифрами на весь экран или, пока датчик прогревается,
/// анимацию «бегущего пробела» у правого края разрядов.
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